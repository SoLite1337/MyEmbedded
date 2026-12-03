#ifndef PHOTO_SENSOR_H
#define PHOTO_SENSOR_H
#include <stdint.h>
#include "event.h"

// НАЗНАЧЕНИЕ:
//   Датчик облучения на фоторезисторе. Превращает уровень освещённости в события:
//     - выше PHOTO_WARN_THR дольше PHOTO_WARN_HOLD_MS  -> EVT_PHOTO_WARN;
//     - выше PHOTO_ALARM_THR дольше PHOTO_ALARM_HOLD_MS -> EVT_PHOTO_ALARM.
//   Выдержка времени это одноразовый таймер, а не счётчик тиков.
//   Возврат вниз идёт с гистерезисом, чтобы шум у порога не дёргал события.
//   Каждое событие выдаётся один раз за превышение.

// Пороги фоторезистора (шкала АЦП 0..4095)
#define PHOTO_WARN_THR         1000u
#define PHOTO_ALARM_THR        2500u
#define PHOTO_HYST             300u

// Сколько мс уровень должен продержаться, чтобы выдать событие
#define PHOTO_WARN_HOLD_MS     200u
#define PHOTO_ALARM_HOLD_MS    500u

typedef enum
{
    PS_ST_NORMAL,       // освещённость в норме
    PS_ST_WARN_WAIT,    // выше порога предупреждения, ждём выдержку
    PS_ST_WARN,         // предупреждение выдано
    PS_ST_ALARM_WAIT,   // выше порога тревоги, ждём выдержку
    PS_ST_ALARM,        // тревога выдана
} ps_state_t;

void photo_sensor_init(void);
void photo_sensor_handle(const event_t *e);
ps_state_t photo_sensor_get_state(void);

#endif
