#ifndef BUTTON_H
#define BUTTON_H
#include <stdint.h>
#include "stm32f4xx_hal.h"

// НАЗНАЧЕНИЕ:
//   Драйвер кнопки, реализован как FSM.
//   Вход: EXTI по обоим фронтам (button_irq только ставит флаг).
//   Шаг автомата: button_tick() раз в 1 мс.
//   Выход: события SHORT / LONG через button_get_event().

#define BTN_DEBOUNCE_MS    20u     // время стабилизации контакта
#define BTN_LONG_PRESS_MS  2000u   // порог длинного нажатия

// События наружу
typedef enum
{
    BTN_EVT_NONE = 0,       // события нет
    BTN_EVT_SHORT_PRESS,    // короткое нажатие (при отпускании)
    BTN_EVT_LONG_PRESS,     // удержание дольше BTN_LONG_PRESS_MS
} btn_event_t;

// Состояния автомата
typedef enum
{
    BTN_ST_IDLE,              // не нажата, ждём фронт
    BTN_ST_DEBOUNCE_PRESS,    // фронт был, ждём стабилизации нажатия
    BTN_ST_HELD,              // нажата, идёт отсчёт до LONG
    BTN_ST_HELD_LONG,         // нажата, LONG уже выдан
    BTN_ST_DEBOUNCE_RELEASE,  // фронт при отпускании, ждём стабилизации
} btn_state_t;

// Структура одной кнопки. Экземпляры в app.c.
typedef struct
{
    GPIO_TypeDef     *port;           // порт кнопки
    uint16_t          pin;            // пин кнопки
    btn_state_t       state;          // текущее состояние
    uint32_t          timer;          // таймер текущей фазы, мс
    uint32_t          saved_timer;    // остаток до LONG, на случай ложного отпускания
    uint8_t           long_detected;  // 1 - LONG уже выдан, SHORT при отпускании не нужен
    volatile uint8_t  edge_irq;       // флаг фронта, ставится в EXTI
    btn_event_t       pending;        // событие, ожидающее выдачи
} button_t;

void button_init(button_t *b, GPIO_TypeDef *port, uint16_t pin);  // привязать к пину, сбросить автомат
void button_irq(button_t *b);                                     // вызвать из EXTI-колбэка
void button_tick(button_t *b);                                    // шаг автомата, раз в 1 мс
btn_event_t button_get_event(button_t *b);                        // забрать событие (и сбросить его)
btn_state_t button_get_state(const button_t *b);                  // текущее состояние

#endif