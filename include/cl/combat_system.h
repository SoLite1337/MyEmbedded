#ifndef COMBAT_SYSTEM_H
#define COMBAT_SYSTEM_H
#include <stdint.h>
#include "event.h"

// НАЗНАЧЕНИЕ:
//   Боевой режим (зелёный LED).
//     - EVT_BTN_LONG кнопки BTN_COMBAT:  захват цели, LED горит постоянно;
//     - EVT_BTN_SHORT кнопки BTN_COMBAT: пуск, 3 вспышки 250/250 мс, затем LED гаснет.
//   О захвате и возврате в IDLE сообщает событиями EVT_CS_LOCKED и EVT_CS_IDLE.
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
void combat_system_handle(const event_t *e);
uint8_t combat_system_is_active(void);          // 1, если не IDLE
cs_state_t combat_system_get_state(void);

#endif
