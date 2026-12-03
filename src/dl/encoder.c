#include "encoder.h"
#include "config.h"
#include "event.h"

extern TIM_HandleTypeDef htim4;   // настроен в config.c

static int32_t s_pos;   // позиция в щелчках, 0..ENC_MAX_STEPS

void encoder_init(void)
{
    s_pos = ENC_MAX_STEPS / 2;   // старт в центре
}

// Вызывается из HAL_TIM_PeriodElapsedCallback (TIM4). Событие обновления
// таймера означает один щелчок; направление берём из бита DIR.
void encoder_irq(void)
{
    int32_t dir = __HAL_TIM_IS_TIM_COUNTING_DOWN(&htim4) ? -1 : 1;
    event_post(EVT_ENC_STEP, 0, (uint32_t)dir);
}

void encoder_step(int32_t dir)
{
    s_pos += dir;
    if (s_pos < 0)              s_pos = 0;
    if (s_pos > ENC_MAX_STEPS)  s_pos = ENC_MAX_STEPS;
}

void encoder_reset_to_center(void)
{
    s_pos = ENC_MAX_STEPS / 2;
}

int32_t encoder_get_angle(void)
{
    return s_pos * ENC_DEG_PER_DETENT;
}
