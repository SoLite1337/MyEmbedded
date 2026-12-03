#ifndef LED_H
#define LED_H
#include <stdint.h>
#include "stm32f4xx_hal.h"
#include "event.h"
#include "timer.h"

// НАЗНАЧЕНИЕ:
//   Драйвер светодиода, реализован как FSM, управляемый событиями:
//     - led_on / led_off: постоянное свечение / погасание;
//     - led_blink: серия вспышек с заданным числом и временами ON / OFF.
//   Фазы мигания отмеряет сервис таймеров, по таймауту приходит EVT_LED_TIMEOUT.
//   Когда конечная серия закончилась, драйвер кладёт EVT_LED_BLINK_DONE.

#define LED_BLINK_FOREVER   0u   // count = 0 в led_blink означает мигать бесконечно

// Идентификаторы светодиодов (поле src в событиях)
typedef enum
{
    LED_ID_RED = 0,
    LED_ID_GREEN,
    LED_ID_YELLOW,
} led_id_t;

// Состояния автомата
typedef enum
{
    LED_ST_OFF,         // выключен
    LED_ST_ON,          // горит постоянно
    LED_ST_BLINK_ON,    // фаза свечения во время мигания
    LED_ST_BLINK_OFF,   // фаза паузы во время мигания
} led_state_t;

// Контекст одного светодиода. Экземпляры создаются в app.c.
typedef struct
{
    uint8_t       id;           // led_id_t
    GPIO_TypeDef *port;         // порт
    uint16_t      pin;          // пин
    led_state_t   state;        // текущее состояние
    uint32_t      on_ms;        // длительность фазы свечения
    uint32_t      off_ms;       // длительность фазы паузы
    uint32_t      blinks_left;  // сколько вспышек осталось
    uint8_t       infinite;     // 1 - мигать бесконечно
    sw_timer_t    timer;        // таймер текущей фазы
} led_t;

void led_init(led_t *l, uint8_t id, GPIO_TypeDef *port, uint16_t pin, uint8_t active_low);  // active_low пока не используется
void led_on(led_t *l);                                                                       // включить
void led_off(led_t *l);                                                                      // выключить
void led_blink(led_t *l, uint32_t count, uint32_t on_ms, uint32_t off_ms);                   // начать мигание
void led_handle(led_t *l, const event_t *e);                                                 // шаг автомата по событию
uint8_t led_is_blinking(const led_t *l);                                                     // 1, если идёт серия
led_state_t led_get_state(const led_t *l);                                                   // текущее состояние

#endif
