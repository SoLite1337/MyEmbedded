#include "thermal_traps.h"
#include "led.h"
#include "button.h"

extern button_t g_btn_thermal;   // кнопка запуска
extern led_t    g_led_red;       // красный LED

static tt_state_t       s_state;       // текущее состояние
static uint32_t         s_timer;       // остаток времени текущей фазы, мс
static uint8_t          s_count;       // сколько вспышек уже отработано
static volatile uint8_t s_burst_done;  // флаг «серия закончена» для других модулей

void thermal_traps_init(void)
{
    s_state      = TT_ST_IDLE;
    s_timer      = 0;
    s_count      = 0;
    s_burst_done = 0;
}

void thermal_traps_tick(void)
{
    btn_event_t evt = button_get_event(&g_btn_thermal);

    // Запуск только из IDLE и только по LONG.
    if (evt == BTN_EVT_LONG_PRESS && s_state == TT_ST_IDLE)
    {
        s_state = TT_ST_BURST_ON;
        s_timer = TT_ON_MS;
        s_count = 0;
        led_on(&g_led_red);
        return;
    }

    switch (s_state)
    {
        case TT_ST_IDLE:
            break;

        case TT_ST_BURST_ON:   // вспышка светит
            if (s_timer > 0) s_timer--;
            if (s_timer == 0)
            {
                led_off(&g_led_red);
                s_count++;
                if (s_count >= TT_COUNT)
                {
                    // Серия закончена, сообщаем наружу.
                    s_state      = TT_ST_IDLE;
                    s_burst_done = 1;
                }
                else
                {
                    s_state = TT_ST_BURST_OFF;
                    s_timer = TT_OFF_MS;
                }
            }
            break;

        case TT_ST_BURST_OFF:  // пауза между вспышками
            if (s_timer > 0) s_timer--;
            if (s_timer == 0)
            {
                led_on(&g_led_red);
                s_state = TT_ST_BURST_ON;
                s_timer = TT_ON_MS;
            }
            break;
    }
}

// Вернуть 1 и сбросить флаг, если серия закончилась.
uint8_t thermal_traps_consume_burst_done(void)
{
    if (s_burst_done)
    {
        s_burst_done = 0;
        return 1;
    }
    return 0;
}

uint8_t thermal_traps_is_active(void)
{
    return (s_state != TT_ST_IDLE) ? 1u : 0u;
}

tt_state_t thermal_traps_get_state(void)
{
    return s_state;
}