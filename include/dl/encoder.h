#ifndef ENCODER_H
#define ENCODER_H
#include <stdint.h>

// НАЗНАЧЕНИЕ:
//   Энкодер на TIM4 в аппаратном режиме. Период таймера равен одному щелчку,
//   поэтому прерывание обновления приходит ровно раз на щелчок и сразу кладёт
//   событие EVT_ENC_STEP с направлением (+1 / -1). Опроса счётчика нет.
//   Модуль хранит позицию в щелчках и переводит её в угол 0..180 градусов.

#define ENC_COUNTS_PER_DETENT 4     // отсчётов таймера на один щелчок
#define ENC_DEG_PER_DETENT    5     // градусов на один щелчок
#define ENC_MAX_ANGLE         180   // максимальный угол
#define ENC_MAX_STEPS         (ENC_MAX_ANGLE / ENC_DEG_PER_DETENT)   // 36 щелчков

void    encoder_init(void);              // позиция = центр
void    encoder_irq(void);               // из прерывания TIM4: кладёт EVT_ENC_STEP
void    encoder_step(int32_t dir);       // сдвинуть позицию на dir щелчков (с ограничением)
void    encoder_reset_to_center(void);   // позиция = центр (90 градусов)
int32_t encoder_get_angle(void);         // текущий угол 0..180

#endif
