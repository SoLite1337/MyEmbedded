#include "weapon_system.h"
#include "encoder.h"
#include "servo.h"
#include "motor.h"
#include "analog.h"
#include "button.h"
#include "combat_system.h"

extern button_t g_btn_enc;   // кнопка SW энкодера

void weapon_system_init(void)
{
    encoder_init();
    servo_init();
    motor_init();
    servo_set_angle((uint32_t)encoder_get_angle());   // в центр при старте
}

void weapon_system_tick(void)
{
    // Режим определяется состоянием боевой системы:
    // locked = 1 при захвате цели и во время пуска (AIM_HOLD), иначе AIM_FREE.
    uint8_t     locked = (combat_system_get_state() != CS_ST_IDLE);
    btn_event_t sw     = button_get_event(&g_btn_enc);   // забираем всегда, чтобы событие не залежалось

    // 1. Наведение
    if (locked)
    {
        // AIM_HOLD: повороты отбрасываем, SW игнорируем, ШИМ держит последний угол.
        encoder_flush();
    }
    else
    {
        // AIM_FREE: энкодер двигает серво, короткое SW возвращает в центр.
        uint8_t moved = encoder_update();
        if (sw == BTN_EVT_SHORT_PRESS)
        {
            encoder_reset_to_center();
            moved = 1;
        }
        if (moved)
        {
            servo_set_angle((uint32_t)encoder_get_angle());
        }
    }

    // 2. Мотор: потенциометр 0..4095 переводим в скважность 0..1000.
    uint32_t duty = ((uint32_t)analog_get_pot() * 1000U) / 4095U;
    motor_set_speed((uint16_t)duty);
}