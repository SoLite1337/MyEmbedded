#include "led.h"
#include "config.h"

// НАЗНАЧЕНИЕ:
//   Светодиод как FSM. Вспышка начинается сразу со свечения.
//   Последняя вспышка заканчивается без паузы: из BLINK_ON автомат уходит прямо в OFF.

void led_init(led_t *l, GPIO_TypeDef *port, uint16_t pin, uint8_t active_low)
{
    (void)active_low;
    l->port        = port;
    l->pin         = pin;
    l->state       = LED_ST_OFF;
    l->timer       = 0;
    l->on_ms       = 0;
    l->off_ms      = 0;
    l->blinks_left = 0;
    l->infinite    = 0;
    config_led_write(port, pin, 0);
}

// Вкл + параметры мигания.
void led_on(led_t *l)
{
    l->state       = LED_ST_ON;
    l->blinks_left = 0;
    l->infinite    = 0;
    config_led_write(l->port, l->pin, 1);
}

// Выключить + сбросить параметры мигания.
void led_off(led_t *l)
{
    l->state       = LED_ST_OFF;
    l->blinks_left = 0;
    l->infinite    = 0;
    config_led_write(l->port, l->pin, 0);
}

// Запустить серию. count = LED_BLINK_FOREVER (0) - мигать бесконечно.
void led_blink(led_t *l, uint32_t count, uint32_t on_ms, uint32_t off_ms)
{
    l->on_ms       = on_ms;
    l->off_ms      = off_ms;
    l->infinite    = (count == LED_BLINK_FOREVER) ? 1u : 0u;
    l->blinks_left = count;
    l->timer       = on_ms;
    l->state       = LED_ST_BLINK_ON;
    config_led_write(l->port, l->pin, 1);
}

// Шаг автомата, раз в 1 мс.
void led_tick(led_t *l)
{
    switch (l->state)
    {
        case LED_ST_OFF:
        case LED_ST_ON:
            break;   // статика

        case LED_ST_BLINK_ON:
            // Идёт свечение, ждём конца фазы.
            if (l->timer > 0) 
            {
                l->timer--;
            }
            if (l->timer == 0)
            {
                config_led_write(l->port, l->pin, 0);
                l->state = LED_ST_BLINK_OFF;
                l->timer = l->off_ms;
                if (!l->infinite)
                {
                    if (l->blinks_left > 0) l->blinks_left--;
                    // Последняя вспышка: паузу не ждём, сразу OFF.
                    if (l->blinks_left == 0) l->state = LED_ST_OFF;
                }
            }
            break;

        case LED_ST_BLINK_OFF:
            // Идёт пауза, ждём конца, затем новая вспышка.
            if (l->timer > 0) l->timer--;
            if (l->timer == 0)
            {
                config_led_write(l->port, l->pin, 1);
                l->state = LED_ST_BLINK_ON;
                l->timer = l->on_ms;
            }
            break;
    }
}

uint8_t led_is_blinking(led_t *l)
{
    return (l->state == LED_ST_BLINK_ON || l->state == LED_ST_BLINK_OFF) ? 1u : 0u;
}

led_state_t led_get_state(const led_t *l)
{
    return l->state;
}