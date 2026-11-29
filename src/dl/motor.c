#include "motor.h"
#include "config.h"

extern TIM_HandleTypeDef htim1;   // настроен в config.c

void motor_init(void)
{
    motor_set_speed(0);
}

void motor_set_speed(uint16_t duty)
{
    if (duty > 1000) 
    {
        duty = 1000;   // период таймера 1000 отсчётов
    }
    __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_1, duty);
}