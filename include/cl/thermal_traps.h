#ifndef THERMAL_TRAPS_H
#define THERMAL_TRAPS_H
#include <stdint.h>
#include "event.h"

// НАЗНАЧЕНИЕ:
//   Тепловые ловушки (красный LED). Старт по EVT_BTN_LONG кнопки BTN_THERMAL.
//   Серия из 3 вспышек: 100 мс горит, 250 мс пауза.
//   По окончании серии кладёт EVT_TT_BURST_DONE, его слушает alarm_system.

#define TT_ON_MS     100u   // длительность вспышки
#define TT_OFF_MS    250u   // пауза между вспышками
#define TT_COUNT     3u     // вспышек в серии

typedef enum
{
    TT_ST_IDLE,       // ждём LONG
    TT_ST_BURST_ON,   // вспышка горит
    TT_ST_BURST_OFF,  // пауза между вспышками
} tt_state_t;

void thermal_traps_init(void);
void thermal_traps_handle(const event_t *e);
uint8_t thermal_traps_is_active(void);       // 1, если не IDLE
tt_state_t thermal_traps_get_state(void);

#endif
