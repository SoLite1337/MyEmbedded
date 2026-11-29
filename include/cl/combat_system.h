#ifndef COMBAT_SYSTEM_H
#define COMBAT_SYSTEM_H
#include <stdint.h>

// НАЗНАЧЕНИЕ:
//   Боевой режим (зелёный LED).
//     - LONG BTN_COMBAT:  захват цели, LED светит постоянно;
//     - SHORT BTN_COMBAT: пуск ракеты, 3 вспышки 250/250 мс, затем LED гаснет.
//   Выйти из LOCKED можно только пуском.

#define CS_BLINK_MS     250u   // время свечения и паузы
#define CS_BLINK_COUNT  3u     // число вспышек пуска

typedef enum
{
    CS_ST_IDLE,        // ждём LONG
    CS_ST_LOCKED,      // цель захвачена, ждём SHORT
    CS_ST_LAUNCHING,   // идёт серия вспышек
} cs_state_t;

void combat_system_init(void);
void combat_system_tick(void);                  // шаг автомата, раз в 1 мс
uint8_t combat_system_is_active(void);          // 1, если не IDLE
cs_state_t combat_system_get_state(void);

#endif