#include "alarm_system.h"
#include "led.h"
#include "button.h"
#include "thermal_traps.h"
#include "analog.h"

extern led_t g_led_yellow;   // жёлтый LED

static as_state_t s_state;

// Два детектора по фоторезистору, каждый это флаг «условие выполняется» и счётчик тиков.
// Работа идентична кнопка: типа короткого и длинного нажатия.
static uint32_t alarm_timer     = 0;   // сколько тиков держится для тревого
static uint32_t warn_timer      = 0;   // сколько тиков держится для предупреждения
static uint8_t  alarm_btn_state = 0;   // 1, пока фото выше порога тревоги
static uint8_t  warn_btn_state  = 0;   // 1, пока фото в диапазоне предупреждения

void alarm_system_init(void)
{
    s_state         = AS_ST_IDLE;
    alarm_timer     = 0;
    warn_timer      = 0;
    alarm_btn_state = 0;
    warn_btn_state  = 0;
}

void alarm_system_tick(void)
{
    btn_event_t evt   = BTN_EVT_NONE;
    uint16_t    photo = analog_get_photo();

    // Детектор LONG (тревога)
    // Вход: фото выше порога. Выход: только когда упало ниже порога минус гистерезис.
    if (photo > PHOTO_ALARM_THR && !alarm_btn_state)
    {
        alarm_btn_state = 1;
        alarm_timer     = 0;
    }
    else if (photo < (PHOTO_ALARM_THR - PHOTO_HYST) && alarm_btn_state)
    {
        alarm_btn_state = 0;
        alarm_timer     = 0;
    }

    if (alarm_btn_state)
    {
        alarm_timer++;
        if (alarm_timer == PHOTO_ALARM_HOLD_MS)   // событие выдаётся один раз
        {
            evt = BTN_EVT_LONG_PRESS;
        }
    }

    // Детектор SHORT (предупреждение)
    if (photo > PHOTO_WARN_THR && photo < PHOTO_ALARM_THR && !warn_btn_state)
    {
        warn_btn_state = 1;
        warn_timer     = 0;
    }
    else if (photo <= (PHOTO_WARN_THR - PHOTO_HYST) && warn_btn_state)
    {
        warn_btn_state = 0;
        warn_timer     = 0;
    }

    // Если в этом тике уже есть LONG, SHORT не выдаём (LONG приоритетнее).
    if (warn_btn_state && evt == BTN_EVT_NONE)
    {
        warn_timer++;
        if (warn_timer == PHOTO_WARN_HOLD_MS)
        {
            evt = BTN_EVT_SHORT_PRESS;
        }
    }

    // Автомат тревоги
    uint8_t burst_done = thermal_traps_consume_burst_done();

    switch (s_state)
    {
        case AS_ST_IDLE:
            if (evt == BTN_EVT_SHORT_PRESS)
            {
                led_on(&g_led_yellow);
                s_state = AS_ST_WARNING;
            }
            else if (evt == BTN_EVT_LONG_PRESS)
            {
                led_blink(&g_led_yellow, LED_BLINK_FOREVER, AS_BLINK_MS, AS_BLINK_MS);
                s_state = AS_ST_ALARM;
            }
            break;

        case AS_ST_WARNING:
            if (evt == BTN_EVT_LONG_PRESS)
            {
                led_blink(&g_led_yellow, LED_BLINK_FOREVER, AS_BLINK_MS, AS_BLINK_MS);
                s_state = AS_ST_ALARM;
            }
            else if (evt == BTN_EVT_SHORT_PRESS || burst_done)
            {
                // Повторное предупреждение или сработавшие ловушки снимают WARNING.
                led_off(&g_led_yellow);
                s_state = AS_ST_IDLE;
            }
            break;

        case AS_ST_ALARM:
            // Только ловушки могут снять тревогу.
            if (burst_done)
            {
                led_off(&g_led_yellow);
                s_state = AS_ST_IDLE;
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