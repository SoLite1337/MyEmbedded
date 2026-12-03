#include "weapon_system.h"
#include "encoder.h"
#include "servo.h"
#include "motor.h"
#include "analog.h"
#include "button.h"

static ws_state_t s_state;
static uint16_t   s_duty;   // последняя скважность мотора, чтобы не писать то же самое

void weapon_system_init(void)
{
    encoder_init();
    servo_init();
    motor_init();
    s_state = WS_ST_AIM_FREE;
    s_duty  = 0;
    servo_set_angle((uint32_t)encoder_get_angle());   // в центр при старте
}

void weapon_system_handle(const event_t *e)
{
    switch (e->type)
    {
        case EVT_CS_LOCKED:
            s_state = WS_ST_AIM_HOLD;   // цель захвачена: наведение замораживаем
            break;

        case EVT_CS_IDLE:
            s_state = WS_ST_AIM_FREE;   // пуск закончен: наведение свободно
            break;

        case EVT_ENC_STEP:
            // В AIM_HOLD щелчки просто игнорируем, они не копятся.
            if (s_state == WS_ST_AIM_FREE)
            {
                encoder_step((int32_t)e->data);
                servo_set_angle((uint32_t)encoder_get_angle());
            }
            break;

        case EVT_BTN_SHORT:
            if (e->src == BTN_ID_ENC && s_state == WS_ST_AIM_FREE)
            {
                encoder_reset_to_center();
                servo_set_angle((uint32_t)encoder_get_angle());
            }
            break;

        case EVT_ANALOG_READY:
        {
            // Мотор: потенциометр 0..4095 переводим в скважность 0..1000.
            uint16_t duty = (uint16_t)(((uint32_t)analog_get_pot() * 1000U) / 4095U);
            if (duty != s_duty)
            {
                s_duty = duty;
                motor_set_speed(duty);
            }
            break;
        }

        default:
            break;
    }
}

ws_state_t weapon_system_get_state(void)
{
    return s_state;
}
