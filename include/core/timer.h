#ifndef TIMER_H
#define TIMER_H
#include <stdint.h>
#include "event.h"

// НАЗНАЧЕНИЕ:
//   Сервис программных таймеров без периодического тика.
//   Каждый таймер одноразовый: через заданное время он кладёт в очередь своё событие.
//   Под всеми таймерами один аппаратный TIM5 (32 бита, 1 МГц). Сервис ставит его
//   канал сравнения на ближайший срок, поэтому прерывание приходит только когда
//   какой-то таймер действительно истёк. Нет активных таймеров, нет и прерываний.

typedef struct sw_timer
{
    uint32_t         deadline;   // момент срабатывания, мкс по счётчику TIM5
    uint8_t          type;       // какое событие положить
    uint8_t          src;        // и с каким src
    uint8_t          active;     // 1 - таймер ждёт срабатывания
    struct sw_timer *next;       // список всех таймеров
} sw_timer_t;

void timer_service_init(void);                       // вызвать до timer_register()
void timer_register(sw_timer_t *t);                  // владелец вызывает один раз в своём init
void timer_start(sw_timer_t *t, uint32_t ms, evt_type_t type, uint8_t src);  // (пере)запуск на ms миллисекунд
void timer_stop(sw_timer_t *t);                      // отмена
void timer_service_isr(void);                        // вызвать из TIM5_IRQHandler

#endif
