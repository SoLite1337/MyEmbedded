#include "servo.h"
#include "config.h"

extern TIM_HandleTypeDef htim2;   // настроен в config.c

void servo_init(void)
{
    // ШИМ запущен в config.c.
}

void servo_set_angle(uint32_t angle)
{
    if (angle > SERVO_MAX_ANGLE) 
    {
        angle = SERVO_MAX_ANGLE;
    }
    // Линейный перевод угла в длительность импульса. Таймер считает в микросекундах.
    uint32_t pulse = SERVO_MIN_US + ((SERVO_MAX_US - SERVO_MIN_US) * angle) / SERVO_MAX_ANGLE;
    __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_2, pulse);
}