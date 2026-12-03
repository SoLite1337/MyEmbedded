#ifndef WEAPON_SYSTEM_H
#define WEAPON_SYSTEM_H
#include <stdint.h>
#include "event.h"

// НАЗНАЧЕНИЕ:
//   Орудие: сервопривод наводится энкодером, мотор управляется потенциометром.
//     - AIM_FREE (по умолчанию): EVT_ENC_STEP двигает серво, короткое SW возвращает в центр;
//     - AIM_HOLD: после EVT_CS_LOCKED наведение заморожено, повороты и SW игнорируются,
//       пока не придёт EVT_CS_IDLE;
//     - мотор обновляется по EVT_ANALOG_READY в любом режиме.

typedef enum
{
    WS_ST_AIM_FREE,   // наведение свободно
    WS_ST_AIM_HOLD,   // цель захвачена, наведение заморожено
} ws_state_t;

void weapon_system_init(void);   // инициализация энкодера, серво, мотора; серво в центр
void weapon_system_handle(const event_t *e);
ws_state_t weapon_system_get_state(void);

#endif
