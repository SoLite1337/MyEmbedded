#ifndef WEAPON_SYSTEM_H
#define WEAPON_SYSTEM_H
#include <stdint.h>

// НАЗНАЧЕНИЕ:
//   Оружие: сервопривод наводится энкодером, мотор управляется потенциометром.
//     - пока combat_system в IDLE (AIM_FREE), энкодер двигает серво, SW возвращает в центр;
//     - при захвате цели и во время пуска (AIM_HOLD) наведение заморожено до конца пуска;
//     - мотор работает всегда, но может менять скорость.

void weapon_system_init(void);   // инициализация энкодера, серво, мотора; серво в центр
void weapon_system_tick(void);   // раз в 1 мс, вызывать после combat_system_tick()

#endif