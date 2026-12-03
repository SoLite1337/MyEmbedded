#ifndef BUTTON_H
#define BUTTON_H
#include <stdint.h>
#include "stm32f4xx_hal.h"
#include "event.h"
#include "timer.h"

// НАЗНАЧЕНИЕ:
//   Драйвер кнопки, реализован как FSM, управляемый событиями.
//   Входы: EVT_BTN_EDGE (фронт из EXTI), EVT_BTN_DEBOUNCE и EVT_BTN_LONG_TO (таймауты).
//   Выходы: EVT_BTN_SHORT и EVT_BTN_LONG с src = id кнопки.
//   Опроса нет: каждый переход вызывается событием.

#define BTN_DEBOUNCE_MS    20u     // время стабилизации контакта
#define BTN_LONG_PRESS_MS  2000u   // порог длинного нажатия

// Идентификаторы кнопок (поле src в событиях)
typedef enum
{
    BTN_ID_THERMAL = 0,
    BTN_ID_COMBAT,
    BTN_ID_ENC,
} btn_id_t;

// Состояния автомата
typedef enum
{
    BTN_ST_IDLE,              // не нажата, ждём фронт
    BTN_ST_DEBOUNCE_PRESS,    // фронт был, ждём стабилизации нажатия
    BTN_ST_HELD,              // нажата, идёт отсчёт до LONG
    BTN_ST_HELD_LONG,         // нажата, LONG уже выдан
    BTN_ST_DEBOUNCE_RELEASE,  // фронт при отпускании, ждём стабилизации
} btn_state_t;

// Контекст одной кнопки. Экземпляры создаются в app.c.
typedef struct
{
    uint8_t       id;             // btn_id_t
    GPIO_TypeDef *port;           // порт кнопки
    uint16_t      pin;            // пин кнопки
    btn_state_t   state;          // текущее состояние
    uint8_t       long_detected;  // 1 - LONG уже выдан, SHORT при отпускании не нужен
    sw_timer_t    t_debounce;     // таймер антидребезга
    sw_timer_t    t_long;         // таймер порога длинного нажатия
} button_t;

void button_init(button_t *b, uint8_t id, GPIO_TypeDef *port, uint16_t pin);  // привязать к пину, сбросить автомат
void button_irq(uint8_t id);                                                   // из EXTI-колбэка: только кладёт событие
void button_handle(button_t *b, const event_t *e);                             // шаг автомата по событию
btn_state_t button_get_state(const button_t *b);                               // текущее состояние, для отладки

#endif
