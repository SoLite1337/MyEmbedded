#include "thermal_traps.h"
#include "led.h"
#include "button.h"
#include "timer.h"

extern led_t g_led_red;   // красный LED

static tt_state_t s_state;    // текущее состояние
static uint8_t    s_count;    // сколько вспышек уже отработано
static sw_timer_t s_timer;    // таймер текущей фазы

void thermal_traps_init(void)
{
    s_state = TT_ST_IDLE;
    s_count = 0;
    timer_register(&s_timer);
}

// Смена состояния с уведомлением system_state.
static void set_state(tt_state_t st)
{
    if (st != s_state)
    {
        s_state = st;
        event_post(EVT_SUBSYS_CHANGED, 0, 0);
    }
}

void thermal_traps_handle(const event_t *e)
{
    switch (s_state)
    {
        case TT_ST_IDLE:
            // Запуск только из IDLE и только по LONG своей кнопки.
            if (e->type == EVT_BTN_LONG && e->src == BTN_ID_THERMAL)
            {
                s_count = 0;
                led_on(&g_led_red);
                timer_start(&s_timer, TT_ON_MS, EVT_TT_TIMEOUT, 0);
                set_state(TT_ST_BURST_ON);
            }
            break;

        case TT_ST_BURST_ON:   // вспышка горит
            if (e->type == EVT_TT_TIMEOUT)
            {
                led_off(&g_led_red);
                s_count++;
                if (s_count >= TT_COUNT)
                {
                    // Серия закончена, сообщаем наружу.
                    set_state(TT_ST_IDLE);
                    event_post(EVT_TT_BURST_DONE, 0, 0);
                }
                else
                {
                    timer_start(&s_timer, TT_OFF_MS, EVT_TT_TIMEOUT, 0);
                    set_state(TT_ST_BURST_OFF);
                }
            }
            break;

        case TT_ST_BURST_OFF:  // пауза между вспышками
            if (e->type == EVT_TT_TIMEOUT)
            {
                led_on(&g_led_red);
                timer_start(&s_timer, TT_ON_MS, EVT_TT_TIMEOUT, 0);
                set_state(TT_ST_BURST_ON);
            }
            break;
    }
}

uint8_t thermal_traps_is_active(void)
{
    return (s_state != TT_ST_IDLE) ? 1u : 0u;
}

tt_state_t thermal_traps_get_state(void)
{
    return s_state;
}
