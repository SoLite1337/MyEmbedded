#include "photo_sensor.h"
#include "analog.h"
#include "timer.h"

// Автомат по уровню фото после фильтра. Вход: EVT_ANALOG_READY (новое значение)
// и EVT_PS_HOLD_TO (выдержка кончилась). Выход: EVT_PHOTO_WARN / EVT_PHOTO_ALARM.

static ps_state_t s_state;
static sw_timer_t s_hold;   // выдержка перед выдачей события

void photo_sensor_init(void)
{
    s_state = PS_ST_NORMAL;
    timer_register(&s_hold);
}

static void enter_warn_wait(void)
{
    s_state = PS_ST_WARN_WAIT;
    timer_start(&s_hold, PHOTO_WARN_HOLD_MS, EVT_PS_HOLD_TO, 0);
}

static void enter_alarm_wait(void)
{
    s_state = PS_ST_ALARM_WAIT;
    timer_start(&s_hold, PHOTO_ALARM_HOLD_MS, EVT_PS_HOLD_TO, 0);   // заменяет таймер предупреждения
}

void photo_sensor_handle(const event_t *e)
{
    if (e->type == EVT_ANALOG_READY)
    {
        uint16_t v = analog_get_photo();

        switch (s_state)
        {
            case PS_ST_NORMAL:
                if (v > PHOTO_ALARM_THR)      enter_alarm_wait();
                else if (v > PHOTO_WARN_THR)  enter_warn_wait();
                break;

            case PS_ST_WARN_WAIT:
            case PS_ST_WARN:
                if (v > PHOTO_ALARM_THR)
                {
                    enter_alarm_wait();
                }
                else if (v <= PHOTO_WARN_THR - PHOTO_HYST)
                {
                    timer_stop(&s_hold);
                    s_state = PS_ST_NORMAL;
                }
                break;

            case PS_ST_ALARM_WAIT:
            case PS_ST_ALARM:
                // Ниже порога тревоги минус гистерезис: тревога снята, событий не выдаём.
                if (v < PHOTO_ALARM_THR - PHOTO_HYST)
                {
                    timer_stop(&s_hold);
                    s_state = (v > PHOTO_WARN_THR) ? PS_ST_WARN : PS_ST_NORMAL;
                }
                break;
        }
    }
    else if (e->type == EVT_PS_HOLD_TO)
    {
        if (s_state == PS_ST_WARN_WAIT)
        {
            s_state = PS_ST_WARN;
            event_post(EVT_PHOTO_WARN, 0, 0);
        }
        else if (s_state == PS_ST_ALARM_WAIT)
        {
            s_state = PS_ST_ALARM;
            event_post(EVT_PHOTO_ALARM, 0, 0);
        }
    }
}

ps_state_t photo_sensor_get_state(void)
{
    return s_state;
}
