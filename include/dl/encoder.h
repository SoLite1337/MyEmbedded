#ifndef ENCODER_H
#define ENCODER_H
#include <stdint.h>

// НАЗНАЧЕНИЕ:
//   Энкодер на TIM4 в аппаратном режиме. Модуль переводит счёт таймера
//   в угол 0..180 градусов с ограничением по краям.

#define ENC_COUNTS_PER_DETENT 4     // импульсов таймера на одну позицию энкодера
#define ENC_DEG_PER_DETENT    5     // градусов на одну позицию
#define ENC_MAX_ANGLE         180   // максимальный угол
#define ENC_MAX_COUNTS        ((ENC_MAX_ANGLE / ENC_DEG_PER_DETENT) * ENC_COUNTS_PER_DETENT)  // 144

void    encoder_init(void);            // запомнить счёт таймера, позиция = центр
uint8_t encoder_update(void);          // обновить позицию; 1, если она изменилась
void    encoder_flush(void);           // выбросить накопленные повороты (позиция не меняется)
void    encoder_reset_to_center(void); // позиция = центр (90 градусов)
int32_t encoder_get_angle(void);       // текущий угол 0..180

#endif