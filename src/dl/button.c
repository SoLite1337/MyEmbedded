#include "button.h"
#include "config.h"

// НАЗНАЧЕНИЕ:
//   Кнопка с антидребезгом, коротким и длинным нажатием.
//   Любой новый фронт в состояниях DEBOUNCE перезапускает таймер,
//   а решение принимается по реальному уровню пина после стабилизации.

void button_init(button_t *b, GPIO_TypeDef *port, uint16_t pin)
{
    b->port          = port;
    b->pin           = pin;
    b->state         = BTN_ST_IDLE;
    b->timer         = 0;
    b->saved_timer   = 0;
    b->long_detected = 0;
    b->edge_irq      = 0;
    b->pending       = BTN_EVT_NONE;
}

// Вызывается из HAL_GPIO_EXTI_Callback. Только флаг, без логики.
void button_irq(button_t *b)
{
    b->edge_irq = 1;
}

// Шаг автомата. Вызывается раз в 1 мс из app_tick().
void button_tick(button_t *b)
{
    switch (b->state)
    {
        case BTN_ST_IDLE:
            // Первый фронт: начинаем ждать стабилизации.
            if (b->edge_irq)
            {
                b->edge_irq = 0;
                b->state    = BTN_ST_DEBOUNCE_PRESS;
                b->timer    = BTN_DEBOUNCE_MS;
            }
            break;

        case BTN_ST_DEBOUNCE_PRESS:
            // Новый фронт = дребезг, таймер заново.
            if (b->edge_irq)
            {
                b->edge_irq = 0;
                b->timer    = BTN_DEBOUNCE_MS;
            }
            if (b->timer > 0 && --b->timer == 0)
            {
                if (config_button_pressed(b->port, b->pin))
                {
                    // Контакт стабилен, нажатие настоящее. Дальше ждём LONG.
                    b->state         = BTN_ST_HELD;
                    b->long_detected = 0;
                    b->timer         = BTN_LONG_PRESS_MS - BTN_DEBOUNCE_MS;
                }
                else
                {
                    // Ложное срабатывание (помеха).
                    b->state = BTN_ST_IDLE;
                }
            }
            break;

        case BTN_ST_HELD:
            if (b->edge_irq)
            {
                // Возможное отпускание: запоминаем остаток таймера и проверяем дребезг.
                b->edge_irq    = 0;
                b->saved_timer = b->timer;
                b->state       = BTN_ST_DEBOUNCE_RELEASE;
                b->timer       = BTN_DEBOUNCE_MS;
            }
            else if (b->timer > 0 && --b->timer == 0)
            {
                // Порог достигнут: LONG выдаём сразу, не дожидаясь отпускания.
                b->long_detected = 1;
                b->state         = BTN_ST_HELD_LONG;
                b->pending       = BTN_EVT_LONG_PRESS;
            }
            break;

        case BTN_ST_HELD_LONG:
            // Ждём отпускания, новых событий нет.
            if (b->edge_irq)
            {
                b->edge_irq = 0;
                b->state    = BTN_ST_DEBOUNCE_RELEASE;
                b->timer    = BTN_DEBOUNCE_MS;
            }
            break;

        case BTN_ST_DEBOUNCE_RELEASE:
            // Дребезг при отпускании: таймер заново.
            if (b->edge_irq)
            {
                b->edge_irq = 0;
                b->timer    = BTN_DEBOUNCE_MS;
            }
            if (b->timer > 0 && --b->timer == 0)
            {
                if (!config_button_pressed(b->port, b->pin))
                {
                    // Кнопка реально отпущена. SHORT только если LONG не было.
                    if (!b->long_detected)
                    {
                        b->pending = BTN_EVT_SHORT_PRESS;
                    }
                    b->state         = BTN_ST_IDLE;
                    b->long_detected = 0;
                }
                else
                {
                    // Ложное отпускание: возвращаемся и восстанавливаем таймер.
                    if (b->long_detected)
                    {
                        b->state = BTN_ST_HELD_LONG;
                    }
                    else
                    {
                        b->state = BTN_ST_HELD;
                        b->timer = b->saved_timer;
                    }
                }
            }
            break;
    }
}

// Забрать событие. После чтения оно сбрасывается.
btn_event_t button_get_event(button_t *b)
{
    btn_event_t e = b->pending;
    b->pending = BTN_EVT_NONE;
    return e;
}

// Состояние без сброса событий.
btn_state_t button_get_state(const button_t *b)
{
    return b->state;
}