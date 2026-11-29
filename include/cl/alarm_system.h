#ifndef ALARM_SYSTEM_H
#define ALARM_SYSTEM_H
#include <stdint.h>

// НАЗНАЧЕНИЕ:
//   Датчик облучения (фоторезистор) и тревога (жёлтый LED).
//     - освещённость в диапазоне WARN..ALARM дольше PHOTO_WARN_HOLD_MS = «короткое нажатие» -> WARNING (LED горит);
//     - освещённость выше ALARM дольше PHOTO_ALARM_HOLD_MS = «длинное нажатие» -> ALARM (LED мигает);
//     - короткое событие в WARNING возвращает в IDLE;
//     - из ALARM выйти можно только по burst_done от тепловых ловушек.

#define AS_BLINK_MS            250u   // мигание жёлтого в тревоге

// Пороги фоторезистора (шкала АЦП 0..4095)
#define PHOTO_WARN_THR         1000u  // выше - предупреждение
#define PHOTO_ALARM_THR        2500u  // выше - тревога
#define PHOTO_HYST             300u   // гистерезис возврата, чтобы шум у порога не дёргал события

// Сколько тиков (мс) значение должно удерживаться, чтобы выдать событие
#define PHOTO_WARN_HOLD_MS     200u
#define PHOTO_ALARM_HOLD_MS    500u

typedef enum
{
    AS_ST_IDLE,      // всё спокойно
    AS_ST_WARNING,   // по нам пытаются целиться, LED горит
    AS_ST_ALARM      // нас зафиксировали, LED мигает
} as_state_t;

void alarm_system_init(void);
void alarm_system_tick(void);                  // шаг автомата, раз в 1 мс
uint8_t alarm_system_is_active(void);          // 1, если не IDLE
as_state_t alarm_system_get_state(void);

#endif