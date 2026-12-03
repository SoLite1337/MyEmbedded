#include "led.h"
#include "config.h"

// НАЗНАЧЕНИЕ:
//   Светодиод как FSM. Вспышка начинается сразу со свечения.
//   Последняя вспышка заканчивается без паузы: из BLINK_ON автомат уходит прямо в OFF
//   и сообщает об этом событием EVT_LED_BLINK_DONE.

void led_init(led_t *l, uint8_t id, GPIO_TypeDef *port, uint16_t pin, uint8_t active_low)
{
    (void)active_low;   // наши светодиоды active-high, параметр оставлен на будущее
    l->id          = id;
    l->port        = port;
    l->pin         = pin;
    l->state       = LED_ST_OFF;
    l->on_ms       = 0;
    l->off_ms      = 0;
    l->blinks_left = 0;
    l->infinite    = 0;
    timer_register(&l->timer);
    config_led_write(port, pin, 0);
}

// Включить, остановить мигание.
void led_on(led_t *l)
{
    timer_stop(&l->timer);
    l->state       = LED_ST_ON;
    l->blinks_left = 0;
    l->infinite    = 0;
    config_led_write(l->port, l->pin, 1);
}

// Выключить, остановить мигание.
void led_off(led_t *l)
{
    timer_stop(&l->timer);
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
    l->state       = LED_ST_BLINK_ON;
    config_led_write(l->port, l->pin, 1);
    timer_start(&l->timer, on_ms, EVT_LED_TIMEOUT, l->id);
}

// Шаг автомата: реагирует только на таймаут своей фазы.
void led_handle(led_t *l, const event_t *e)
{
    if (e->type != EVT_LED_TIMEOUT || e->src != l->id) return;

    switch (l->state)
    {
        case LED_ST_BLINK_ON:
            // Свечение кончилось: гасим.
            config_led_write(l->port, l->pin, 0);
            if (!l->infinite)
            {
                if (l->blinks_left > 0) l->blinks_left--;
                if (l->blinks_left == 0)
                {
                    // Последняя вспышка: паузу не ждём.
                    l->state = LED_ST_OFF;
                    event_post(EVT_LED_BLINK_DONE, l->id, 0);
                    break;
                }
            }
            l->state = LED_ST_BLINK_OFF;
            timer_start(&l->timer, l->off_ms, EVT_LED_TIMEOUT, l->id);
            break;

        case LED_ST_BLINK_OFF:
            // Пауза кончилась: новая вспышка.
            config_led_write(l->port, l->pin, 1);
            l->state = LED_ST_BLINK_ON;
            timer_start(&l->timer, l->on_ms, EVT_LED_TIMEOUT, l->id);
            break;

        case LED_ST_OFF:
        case LED_ST_ON:
            break;   // запоздавший таймаут после led_on / led_off: игнорируем
    }
}

uint8_t led_is_blinking(const led_t *l)
{
    return (l->state == LED_ST_BLINK_ON || l->state == LED_ST_BLINK_OFF) ? 1u : 0u;
}

led_state_t led_get_state(const led_t *l)
{
    return l->state;
}
