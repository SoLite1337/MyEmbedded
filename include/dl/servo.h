#ifndef SERVO_H
#define SERVO_H
#include <stdint.h>

// НАЗНАЧЕНИЕ:
//   Сервопривод на TIM2_CH2 (PA1).

#define SERVO_MAX_ANGLE 180U    // максимальный угол
#define SERVO_MIN_US    500U    // импульс для 0 градусов, мкс
#define SERVO_MAX_US    2400U   // импульс для 180 градусов, мкс
#define SERVO_CENTER    90U     // центральное положение

void servo_init(void);
void servo_set_angle(uint32_t angle);     // установить угол 0..180

#endif