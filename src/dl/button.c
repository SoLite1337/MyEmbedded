#include "button.h"
#include "config.h"

// НАЗНАЧЕНИЕ:
//   Кнопка с антидребезгом, коротким и длинным нажатием.
//   Любой новый фронт в состояниях DEBOUNCE перезапускает таймер,
//   а решение принимается по реальному уровню пина после стабилизации.
//   Таймер длинного нажатия идёт и во время проверки отпускания: ложный
//   дребезг при удержании его не сбивает.

void button_init(button_t *b, uint8_t id, GPIO_TypeDef *port, uint16_t pin)
{
    b->id            = id;
    b->port          = port;
    b->pin           = pin;
    b->state         = BTN_ST_IDLE;
    b->long_detected = 0;
    timer_register(&b->t_debounce);
    timer_register(&b->t_long);
}

// Вызывается из HAL_GPIO_EXTI_Callback. Только событие, без логики.
void button_irq(uint8_t id)
{
    event_post(EVT_BTN_EDGE, id, 0);
}

static void debounce_start(button_t *b)
{
    timer_start(&b->t_debounce, BTN_DEBOUNCE_MS, EVT_BTN_DEBOUNCE, b->id);
}

// Шаг автомата. Реагирует только на свои события (по типу и id кнопки).
void button_handle(button_t *b, const event_t *e)
{
    if (e->src != b->id) return;
    if (e->type != EVT_BTN_EDGE && e->type != EVT_BTN_DEBOUNCE && e->type != EVT_BTN_LONG_TO) return;

    switch (b->state)
    {
        case BTN_ST_IDLE:
            // Первый фронт: начинаем ждать стабилизации.
            if (e->type == EVT_BTN_EDGE)
            {
                b->state = BTN_ST_DEBOUNCE_PRESS;
                debounce_start(b);
            }
            break;

        case BTN_ST_DEBOUNCE_PRESS:
            if (e->type == EVT_BTN_EDGE)
            {
                debounce_start(b);   // дребезг: таймер заново
            }
            else if (e->type == EVT_BTN_DEBOUNCE)
            {
                if (config_button_pressed(b->port, b->pin))
                {
                    // Контакт стабилен, нажатие настоящее. Дальше ждём LONG.
                    b->state         = BTN_ST_HELD;
                    b->long_detected = 0;
                    timer_start(&b->t_long, BTN_LONG_PRESS_MS - BTN_DEBOUNCE_MS, EVT_BTN_LONG_TO, b->id);
                }
                else
                {
                    b->state = BTN_ST_IDLE;   // ложное срабатывание (помеха)
                }
            }
            break;

        case BTN_ST_HELD:
            if (e->type == EVT_BTN_EDGE)
            {
                // Возможное отпускание: проверяем дребезг. Таймер LONG не трогаем.
                b->state = BTN_ST_DEBOUNCE_RELEASE;
                debounce_start(b);
            }
            else if (e->type == EVT_BTN_LONG_TO)
            {
                // Порог достигнут: LONG выдаём сразу, не дожидаясь отпускания.
                b->long_detected = 1;
                b->state         = BTN_ST_HELD_LONG;
                event_post(EVT_BTN_LONG, b->id, 0);
            }
            break;

        case BTN_ST_HELD_LONG:
            // Ждём отпускания, новых событий нет.
            if (e->type == EVT_BTN_EDGE)
            {
                b->state = BTN_ST_DEBOUNCE_RELEASE;
                debounce_start(b);
            }
            break;

        case BTN_ST_DEBOUNCE_RELEASE:
            if (e->type == EVT_BTN_EDGE)
            {
                debounce_start(b);   // дребезг при отпускании: таймер заново
            }
            else if (e->type == EVT_BTN_LONG_TO)
            {
                // Порог истёк, пока проверяли отпускание: нажатие уже длинное.
                if (!b->long_detected)
                {
                    b->long_detected = 1;
                    event_post(EVT_BTN_LONG, b->id, 0);
                }
            }
            else if (e->type == EVT_BTN_DEBOUNCE)
            {
                if (!config_button_pressed(b->port, b->pin))
                {
                    // Кнопка реально отпущена. SHORT только если LONG не было.
                    timer_stop(&b->t_long);
                    if (!b->long_detected)
                    {
                        event_post(EVT_BTN_SHORT, b->id, 0);
                    }
                    b->state         = BTN_ST_IDLE;
                    b->long_detected = 0;
                }
                else
                {
                    // Ложное отпускание: возвращаемся, таймер LONG всё это время шёл.
                    b->state = b->long_detected ? BTN_ST_HELD_LONG : BTN_ST_HELD;
                }
            }
            break;
    }
}

btn_state_t button_get_state(const button_t *b)
{
    return b->state;
}
