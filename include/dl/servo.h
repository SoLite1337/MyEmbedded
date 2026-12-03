#ifndef SERVO_H
#define SERVO_H
#include <stdint.h>

// НАЗНАЧЕНИЕ:
//   Сервопривод на TIM2_CH2 (PA1). Угол 0..180 переводится в импульс 500..2400 мкс.

#define SERVO_MAX_ANGLE 180U    // максимальный угол
#define SERVO_MIN_US    500U    // импульс для 0 градусов, мкс
#define SERVO_MAX_US    2400U   // импульс для 180 градусов, мкс
#define SERVO_CENTER    90U     // центральное положение

void servo_init(void);                    // аппаратная часть уже настроена в config.c
void servo_set_angle(uint32_t angle);     // установить угол 0..180

#endif
