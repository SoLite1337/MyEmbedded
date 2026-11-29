#ifndef SYSTEM_STATE_H
#define SYSTEM_STATE_H

// НАЗНАЧЕНИЕ:
//   Верхний автомат. Ничем не управляет, только каждый тик считает,
//   сколько подсистем активно, и по этому выбирает общий режим.
//   Нужен для отладки и как точка расширения. weapon_system в счёт не входит.

typedef enum
{
    SYS_ST_BOOT = 0,        // инициализация
    SYS_ST_READY,           // все подсистемы в IDLE
    SYS_ST_THERMAL_ACTIVE,  // идёт серия тепловых ловушек
    SYS_ST_COMBAT_LOCKED,   // цель захвачена, ждём пуска
    SYS_ST_COMBAT_LAUNCH,   // идёт пуск (мигает зелёный)
    SYS_ST_SENSOR_WARNING,  // предупреждение датчика
    SYS_ST_SENSOR_ALARM,    // тревога
    SYS_ST_COMBINED,        // одновременно активны две и больше подсистем
} system_state_t;

void system_state_init(void);              // состояние BOOT
void system_state_tick(void);              // пересчитать режим, раз в 1 мс
system_state_t system_state_get(void);     // текущий режим

#endif