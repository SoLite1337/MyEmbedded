#include "timer.h"
#include "stm32f4xx_hal.h"
#include <stddef.h>

// Все таймеры лежат в списке. Их мало (около десяти), поэтому поиск ближайшего
// срока обычным проходом по списку дешевле любой хитрой структуры.
// Время считается в микросекундах по 32-битному счётчику TIM5, сравнение
// знаковой разностью работает и при переполнении счётчика (раз в ~71 минуту).

static sw_timer_t *s_head = NULL;

// Ставит канал сравнения TIM5 на ближайший срок или выключает прерывание,
// если ждать нечего. Вызывать при отключенных прерываниях.
static void reschedule(void)
{
    sw_timer_t *best = NULL;
    for (sw_timer_t *t = s_head; t != NULL; t = t->next)
    {
        if (t->active && (best == NULL || (int32_t)(t->deadline - best->deadline) < 0))
        {
            best = t;
        }
    }

    if (best == NULL)
    {
        TIM5->DIER &= ~TIM_DIER_CC1IE;
        return;
    }

    TIM5->CCR1  = best->deadline;
    TIM5->SR    = ~TIM_SR_CC1IF;        // сбросить старый флаг (запись нуля)
    TIM5->DIER |= TIM_DIER_CC1IE;

    // Если срок уже прошёл или наступит через пару микросекунд, совпадение
    // могло проскочить мимо. Запускаем прерывание принудительно. Лишний вызов
    // безвреден: обработчик смотрит на реальные сроки.
    if ((int32_t)(best->deadline - TIM5->CNT) <= 2)
    {
        TIM5->EGR = TIM_EGR_CC1G;
    }
}

void timer_service_init(void)
{
    s_head = NULL;
    TIM5->DIER &= ~TIM_DIER_CC1IE;
}

void timer_register(sw_timer_t *t)
{
    uint32_t pm = __get_PRIMASK();
    __disable_irq();

    t->active = 0;
    t->next   = s_head;
    s_head    = t;

    __set_PRIMASK(pm);
}

void timer_start(sw_timer_t *t, uint32_t ms, evt_type_t type, uint8_t src)
{
    uint32_t pm = __get_PRIMASK();
    __disable_irq();

    t->type     = (uint8_t)type;
    t->src      = src;
    t->deadline = TIM5->CNT + ms * 1000u;
    t->active   = 1;
    reschedule();

    __set_PRIMASK(pm);
}

void timer_stop(sw_timer_t *t)
{
    uint32_t pm = __get_PRIMASK();
    __disable_irq();

    t->active = 0;
    reschedule();

    __set_PRIMASK(pm);
}

// Прерывание канала сравнения TIM5: кладём события истёкших таймеров
// и переставляем канал на следующий срок.
void timer_service_isr(void)
{
    if ((TIM5->SR & TIM_SR_CC1IF) == 0u)
    {
        return;
    }
    TIM5->SR = ~TIM_SR_CC1IF;

    uint32_t now = TIM5->CNT;
    for (sw_timer_t *t = s_head; t != NULL; t = t->next)
    {
        if (t->active && (int32_t)(t->deadline - now) <= 0)
        {
            t->active = 0;
            event_post((evt_type_t)t->type, t->src, 0);
        }
    }
    reschedule();
}
