#include "combat_system.h"
#include "led.h"
#include "button.h"

extern led_t g_led_green;   // зелёный LED

static cs_state_t s_state;

void combat_system_init(void)
{
    s_state = CS_ST_IDLE;
}

// Смена состояния с уведомлением system_state.
static void set_state(cs_state_t st)
{
    if (st != s_state)
    {
        s_state = st;
        event_post(EVT_SUBSYS_CHANGED, 0, 0);
    }
}

// Одно событие = один переход. LED управляется только через драйвер led.
void combat_system_handle(const event_t *e)
{
    switch (s_state)
    {
        case CS_ST_IDLE:      // ждём LONG
            if (e->type == EVT_BTN_LONG && e->src == BTN_ID_COMBAT)
            {
                led_on(&g_led_green);   // цель захвачена
                set_state(CS_ST_LOCKED);
                event_post(EVT_CS_LOCKED, 0, 0);
            }
            break;

        case CS_ST_LOCKED:    // ждём SHORT
            if (e->type == EVT_BTN_SHORT && e->src == BTN_ID_COMBAT)
            {
                led_blink(&g_led_green, CS_BLINK_COUNT, CS_BLINK_MS, CS_BLINK_MS);
                set_state(CS_ST_LAUNCHING);
            }
            break;

        case CS_ST_LAUNCHING: // ждём, пока драйвер led сообщит об окончании серии
            if (e->type == EVT_LED_BLINK_DONE && e->src == LED_ID_GREEN)
            {
                led_off(&g_led_green);
                set_state(CS_ST_IDLE);
                event_post(EVT_CS_IDLE, 0, 0);
            }
            break;
    }
}

uint8_t combat_system_is_active(void)
{
    return (s_state != CS_ST_IDLE) ? 1u : 0u;
}

cs_state_t combat_system_get_state(void)
{
    return s_state;
}
