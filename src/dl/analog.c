#include "analog.h"
#include "config.h"

extern ADC_HandleTypeDef hadc1;   // настроен в config.c

// Буфер для DMA: [0] фото (rank 1, канал 5), [1] потенциометр (rank 2, канал 7).
static volatile uint16_t s_adc_buf[2];

// Фильтр IIR: acc хранит среднее, умноженное на 16.
static uint32_t   s_photo_acc;
static uint32_t   s_pot_acc;
static an_state_t s_state;

// Один шаг фильтра: acc = acc - acc/16 + raw.
static uint32_t filter_step(uint32_t acc, uint16_t raw)
{
    return acc - (acc >> 4) + raw;
}

void analog_init(void)
{
    s_photo_acc = 0;
    s_pot_acc   = 0;
    s_state     = AN_ST_WAIT_FIRST;
    // АЦП включается и ждёт триггер от TIM3. Сам триггер стартует в config_start().
    HAL_ADC_Start_DMA(&hadc1, (uint32_t *)s_adc_buf, 2);
}

// Вызывается из HAL_ADC_ConvCpltCallback: DMA положил оба значения.
// Копируем их в событие, чтобы автомат не зависел от следующей записи DMA.
void analog_irq(void)
{
    uint32_t photo = s_adc_buf[0];
    uint32_t pot   = s_adc_buf[1];
    event_post(EVT_ADC_RAW, 0, photo | (pot << 16));
}

void analog_handle(const event_t *e)
{
    if (e->type != EVT_ADC_RAW) return;

    uint16_t photo = (uint16_t)(e->data & 0xFFFFu);
    uint16_t pot   = (uint16_t)(e->data >> 16);

    switch (s_state)
    {
        case AN_ST_WAIT_FIRST:
            // Первое измерение сразу кладём в фильтр, чтобы он не разгонялся с нуля.
            s_photo_acc = (uint32_t)photo << 4;
            s_pot_acc   = (uint32_t)pot << 4;
            s_state     = AN_ST_RUN;
            break;

        case AN_ST_RUN:
            s_photo_acc = filter_step(s_photo_acc, photo);
            s_pot_acc   = filter_step(s_pot_acc, pot);
            break;
    }

    event_post(EVT_ANALOG_READY, 0, 0);
}

// Отфильтрованные значения: acc / 16.
uint16_t analog_get_photo(void) { return (uint16_t)(s_photo_acc >> 4); }
uint16_t analog_get_pot(void)   { return (uint16_t)(s_pot_acc >> 4); }

an_state_t analog_get_state(void) { return s_state; }
