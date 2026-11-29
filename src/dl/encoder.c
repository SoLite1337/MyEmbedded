#include "encoder.h"
#include "config.h"

extern TIM_HandleTypeDef htim4;   // настроен в config.c

static uint16_t s_last = 0;   // значение счётчика при прошлом чтении
static int32_t  s_pos  = 0;   // позиция в импульсах, 0..ENC_MAX_COUNTS

void encoder_init(void)
{
    s_last = (uint16_t)__HAL_TIM_GET_COUNTER(&htim4);
    s_pos  = ENC_MAX_COUNTS / 2;   // старт в центре
}

// Читаем разницу счётчика с прошлым вызовом. Знаковое вычитание uint16
// корректно работает и при переполнении счётчика.
uint8_t encoder_update(void)
{
    uint16_t cnt   = (uint16_t)__HAL_TIM_GET_COUNTER(&htim4);
    int16_t  delta = (int16_t)(cnt - s_last);

    if (delta == 0) return 0;
    s_last = cnt;

    s_pos += delta;
    if (s_pos < 0)                       s_pos = 0;
    if (s_pos > (int32_t)ENC_MAX_COUNTS) s_pos = ENC_MAX_COUNTS;
    return 1;
}

// Пока цель захвачена, повороты не считаем.
void encoder_flush(void)
{
    s_last = (uint16_t)__HAL_TIM_GET_COUNTER(&htim4);
}

void encoder_reset_to_center(void)
{
    s_pos = ENC_MAX_COUNTS / 2;
}

int32_t encoder_get_angle(void)
{
    return (s_pos * ENC_DEG_PER_DETENT) / ENC_COUNTS_PER_DETENT;
}