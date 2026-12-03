#ifndef MOTOR_H
#define MOTOR_H
#include <stdint.h>

// НАЗНАЧЕНИЕ:
//   Мотор на TIM1_CH1 (PA8), ШИМ 1 кГц.

void motor_init(void);                  // скорость = 0
void motor_set_speed(uint16_t duty);    // скважность 0..1000 (0..100 %)

#endif
