#include "alarm_system.h"
#include "led.h"

extern led_t g_led_yellow;   // жёлтый LED

static as_state_t s_state;

void alarm_system_init(void)
{
    s_state = AS_ST_IDLE;
}

// Смена состояния с уведомлением system_state.
static void set_state(as_state_t st)
{
    if (st != s_state)
    {
        s_state = st;
        event_post(EVT_SUBSYS_CHANGED, 0, 0);
    }
}

static void enter_alarm(void)
{
    led_blink(&g_led_yellow, LED_BLINK_FOREVER, AS_BLINK_MS, AS_BLINK_MS);
    set_state(AS_ST_ALARM);
}

void alarm_system_handle(const event_t *e)
{
    switch (s_state)
    {
        case AS_ST_IDLE:
            if (e->type == EVT_PHOTO_WARN)
            {
                led_on(&g_led_yellow);
                set_state(AS_ST_WARNING);
            }
            else if (e->type == EVT_PHOTO_ALARM)
            {
                enter_alarm();
            }
            break;

        case AS_ST_WARNING:
            if (e->type == EVT_PHOTO_ALARM)
            {
                enter_alarm();
            }
            else if (e->type == EVT_PHOTO_WARN || e->type == EVT_TT_BURST_DONE)
            {
                // Повторное предупреждение или сработавшие ловушки снимают WARNING.
                led_off(&g_led_yellow);
                set_state(AS_ST_IDLE);
            }
            break;

        case AS_ST_ALARM:
            // Только ловушки могут снять тревогу.
            if (e->type == EVT_TT_BURST_DONE)
            {
                led_off(&g_led_yellow);
                set_state(AS_ST_IDLE);
            }
            break;
    }
}

uint8_t alarm_system_is_active(void)
{
    return (s_state != AS_ST_IDLE) ? 1u : 0u;
}

as_state_t alarm_system_get_state(void)
{
    return s_state;
}
