#include "analog.h"
#include "config.h"

// НАЗНАЧЕНИЕ:
//   Автомат опроса АЦП: преобразование и на след. тике забрали результат.
//   Если EOC не пришёл за AN_CONV_TIMEOUT_MS, автомат идёт дальше и не зависает.

extern ADC_HandleTypeDef hadc1;

#define AN_CONV_TIMEOUT_MS  5u   // сколько тиков ждать конца преобразования

// Состояния автомата
typedef enum
{
    AN_ST_START_PHOTO,   // запуск преобразования фоторезистора
    AN_ST_WAIT_PHOTO,    // ожидание EOC фоторезистора
    AN_ST_START_POT,     // запуск преобразования потенциометра
    AN_ST_WAIT_POT,      // ожидание EOC потенциометра
} an_state_t;

// Фильтр IIR: acc хранит среднее, умноженное на 16.
typedef struct
{
    uint32_t acc;      // накопитель (значение * 16)
    uint8_t  seeded;   // 1, когда фильтр получил первый отсчёт
} an_filter_t;

static an_state_t  s_state;   // текущее состояние автомата
static uint32_t    s_wait;    // сколько тиков уже ждем EOC
static an_filter_t s_photo;   // фильтр фоторезистора
static an_filter_t s_pot;     // фильтр потенциометра

// Добавить отсчёт в фильтр: acc = acc - acc/16 + raw.
static void filter_push(an_filter_t *f, uint16_t raw)
{
    if (!f->seeded)
    {
        f->acc    = (uint32_t)raw << 4;
        f->seeded = 1;
        return;
    }
    f->acc = f->acc - (f->acc >> 4) + raw;
}

// Выбрать канал и запустить одно преобразование.
static void adc_start(uint32_t channel)
{
    ADC_ChannelConfTypeDef c = {0};
    c.Channel      = channel;
    c.Rank         = 1;
    c.SamplingTime = ADC_SAMPLETIME_144CYCLES;
    HAL_ADC_ConfigChannel(&hadc1, &c);
    HAL_ADC_Start(&hadc1);
}

void analog_init(void)
{
    s_photo.acc = 0; s_photo.seeded = 0;
    s_pot.acc   = 0; s_pot.seeded   = 0;
    s_wait  = 0;
    s_state = AN_ST_START_PHOTO;
    __HAL_ADC_ENABLE(&hadc1);   // АЦП включаем один раз
}

// Шаг автомата. Вызывается раз в 1 мс из app_tick().
void analog_tick(void)
{
    switch (s_state)
    {
        case AN_ST_START_PHOTO:
            adc_start(ADC_CHANNEL_5);
            s_wait  = 0;
            s_state = AN_ST_WAIT_PHOTO;
            break;

        case AN_ST_WAIT_PHOTO:
            if (__HAL_ADC_GET_FLAG(&hadc1, ADC_FLAG_EOC))
            {
                filter_push(&s_photo, (uint16_t)HAL_ADC_GetValue(&hadc1));
                s_state = AN_ST_START_POT;
            }
            else if (++s_wait >= AN_CONV_TIMEOUT_MS)
            {
                s_state = AN_ST_START_POT;   // таймаут: идём дальше
            }
            break;

        case AN_ST_START_POT:
            adc_start(ADC_CHANNEL_7);
            s_wait  = 0;
            s_state = AN_ST_WAIT_POT;
            break;

        case AN_ST_WAIT_POT:
            if (__HAL_ADC_GET_FLAG(&hadc1, ADC_FLAG_EOC))
            {
                filter_push(&s_pot, (uint16_t)HAL_ADC_GetValue(&hadc1));
                s_state = AN_ST_START_PHOTO;
            }
            else if (++s_wait >= AN_CONV_TIMEOUT_MS)
            {
                s_state = AN_ST_START_PHOTO; // таймаут: идём дальше
            }
            break;
    }
}

// Отфильтрованные значения: acc / 16.
uint16_t analog_get_photo(void) 
{ 
    return (uint16_t)(s_photo.acc >> 4); 
}
uint16_t analog_get_pot(void)   
{ 
    return (uint16_t)(s_pot.acc >> 4); 
}