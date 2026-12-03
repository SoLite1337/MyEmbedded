#include "event.h"
#include "stm32f4xx_hal.h"

// Кольцевой буфер. Размер степень двойки, поэтому индекс считается маской.
// Доступ из прерываний и из main защищён отключением прерываний на пару команд.
#define EV_QUEUE_SIZE  64u

static event_t           s_q[EV_QUEUE_SIZE];
static volatile uint8_t  s_head;      // куда писать
static volatile uint8_t  s_tail;      // откуда читать
static volatile uint32_t s_dropped;   // потеряно при переполнении

void event_init(void)
{
    s_head    = 0;
    s_tail    = 0;
    s_dropped = 0;
}

uint8_t event_post(evt_type_t type, uint8_t src, uint32_t data)
{
    uint8_t  ok = 0;
    uint32_t pm = __get_PRIMASK();
    __disable_irq();

    uint8_t next = (uint8_t)((s_head + 1u) & (EV_QUEUE_SIZE - 1u));
    if (next != s_tail)
    {
        s_q[s_head].type = (uint8_t)type;
        s_q[s_head].src  = src;
        s_q[s_head].data = data;
        s_head = next;
        ok = 1;
    }
    else
    {
        s_dropped++;   // очередь полна, событие теряем
    }

    __set_PRIMASK(pm);
    return ok;
}

uint8_t event_get(event_t *e)
{
    uint8_t  ok = 0;
    uint32_t pm = __get_PRIMASK();
    __disable_irq();

    if (s_tail != s_head)
    {
        *e     = s_q[s_tail];
        s_tail = (uint8_t)((s_tail + 1u) & (EV_QUEUE_SIZE - 1u));
        ok     = 1;
    }

    __set_PRIMASK(pm);
    return ok;
}

// Уснуть до прерывания. Очередь проверяем при отключенных прерываниях:
// если событие пришло между event_get() и этим вызовом, мы не заснём.
// WFI просыпается по ожидающему прерыванию даже при PRIMASK = 1.
void event_wait(void)
{
    __disable_irq();
    if (s_tail == s_head)
    {
        __WFI();
    }
    __enable_irq();
}

uint32_t event_dropped(void)
{
    return s_dropped;
}
