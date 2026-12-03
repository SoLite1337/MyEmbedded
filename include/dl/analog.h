#ifndef ANALOG_H
#define ANALOG_H
#include <stdint.h>
#include "event.h"

// НАЗНАЧЕНИЕ:
//   Фоторезистор (PA5) и потенциометр (PA7) через ADC1.
//   Измерения запускает TIM3, результат кладёт DMA. Когда оба значения готовы,
//   прерывание кладёт EVT_ADC_RAW. Автомат фильтрует значения скользящим средним (IIR)
//   и сообщает EVT_ANALOG_READY. Опроса АЦП и ожиданий в коде нет.

typedef enum
{
    AN_ST_WAIT_FIRST,   // ждём первое измерение, фильтры пусты
    AN_ST_RUN,          // фильтры засеяны, обновляем по каждому измерению
} an_state_t;

void analog_init(void);                    // сброс фильтров, подготовка АЦП и DMA к работе
void analog_irq(void);                     // из прерывания DMA: берёт готовые данные, кладёт событие
void analog_handle(const event_t *e);      // шаг автомата по событию
uint16_t analog_get_photo(void);           // фоторезистор после фильтра, 0..4095
uint16_t analog_get_pot(void);             // потенциометр после фильтра, 0..4095
an_state_t analog_get_state(void);

#endif
