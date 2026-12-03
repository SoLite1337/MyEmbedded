#include "stm32f4xx_hal.h"
#include "app.h"
#include "config.h"
#include "button.h"
#include "analog.h"
#include "encoder.h"
#include "timer.h"

extern TIM_HandleTypeDef htim4;
extern DMA_HandleTypeDef hdma_adc1;

// ---------- Обработчики прерываний ----------
// Все они только передают управление HAL или кладут событие в очередь.
// SysTick не используется: постоянного тика в системе нет.
void EXTI3_IRQHandler(void)         { HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_3); }   // PA3, thermal
void EXTI4_IRQHandler(void)         { HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_4); }   // PA4, combat
void EXTI9_5_IRQHandler(void)       { HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_6); }   // PA6, SW энкодера
void TIM4_IRQHandler(void)          { HAL_TIM_IRQHandler(&htim4); }             // щелчок энкодера
void TIM5_IRQHandler(void)          { timer_service_isr(); }                    // истёк программный таймер
void DMA2_Stream0_IRQHandler(void)  { HAL_DMA_IRQHandler(&hdma_adc1); }         // АЦП измерил оба канала
void HardFault_Handler(void)        { while (1) {} }                            // при аварии стоим на месте

// ---------- Колбэки HAL ----------
// Фронт на кнопке: кладём событие, всю логику делает button_handle().
void HAL_GPIO_EXTI_Callback(uint16_t pin)
{
    switch (pin)
    {
        case BTN_THERMAL_PIN: button_irq(BTN_ID_THERMAL); break;
        case BTN_COMBAT_PIN:  button_irq(BTN_ID_COMBAT);  break;
        case ENC_SW_PIN:      button_irq(BTN_ID_ENC);     break;
        default: break;
    }
}

// Событие обновления TIM4 = один щелчок энкодера.
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
    if (htim->Instance == TIM4) encoder_irq();
}

// DMA положил результаты обоих каналов АЦП.
void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef *hadc)
{
    if (hadc->Instance == ADC1) analog_irq();
}

int main(void)
{
    HAL_Init();
    app_init();
    app_run();   // главный цикл событий, не возвращается
}
