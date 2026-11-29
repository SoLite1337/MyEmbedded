#include "combat_system.h"
#include "led.h"
#include "button.h"

extern button_t g_btn_combat;   // кнопка боевого режима
extern led_t    g_led_green;    // зелёный LED

static cs_state_t s_state;

void combat_system_init(void)
{
    s_state = CS_ST_IDLE;
}

// Одно событие кнопки = один переход. LED управляется только через драйвер led.
void combat_system_tick(void)
{
    btn_event_t evt = button_get_event(&g_btn_combat);

    switch (s_state)
    {
        case CS_ST_IDLE:      // ждём LONG
            if (evt == BTN_EVT_LONG_PRESS)
            {
                led_on(&g_led_green);   // цель захвачена
                s_state = CS_ST_LOCKED;
            }
            break;

        case CS_ST_LOCKED:    // ждём SHORT
            if (evt == BTN_EVT_SHORT_PRESS)
            {
                led_blink(&g_led_green, CS_BLINK_COUNT, CS_BLINK_MS, CS_BLINK_MS);
                s_state = CS_ST_LAUNCHING;
            }
            break;

        case CS_ST_LAUNCHING: // ждём, пока драйвер led закончит серию
            if (!led_is_blinking(&g_led_green))
            {
                led_off(&g_led_green);
                s_state = CS_ST_IDLE;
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