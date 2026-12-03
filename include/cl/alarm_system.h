#ifndef ALARM_SYSTEM_H
#define ALARM_SYSTEM_H
#include <stdint.h>
#include "event.h"

// НАЗНАЧЕНИЕ:
//   Тревога по датчику облучения (жёлтый LED). Слушает события photo_sensor.
//     - EVT_PHOTO_WARN из IDLE   -> WARNING (LED горит);
//     - EVT_PHOTO_ALARM          -> ALARM (LED мигает);
//     - повторное предупреждение в WARNING возвращает в IDLE;
//     - из ALARM выйти можно только по EVT_TT_BURST_DONE от тепловых ловушек.

#define AS_BLINK_MS  250u   // мигание жёлтого в тревоге

typedef enum
{
    AS_ST_IDLE,      // всё спокойно
    AS_ST_WARNING,   // по нам пытаются целиться, LED горит
    AS_ST_ALARM      // нас зафиксировали, LED мигает
} as_state_t;

void alarm_system_init(void);
void alarm_system_handle(const event_t *e);
uint8_t alarm_system_is_active(void);          // 1, если не IDLE
as_state_t alarm_system_get_state(void);

#endif
