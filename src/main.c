#include "stm32f4xx_hal.h"
#include "app.h"
#include "config.h"
#include "button.h"

extern TIM_HandleTypeDef htim3;
extern button_t g_btn_thermal;
extern button_t g_btn_combat;
extern button_t g_btn_enc;

// ---------- Обработчики прерываний ----------
void SysTick_Handler(void)    { HAL_IncTick(); }
void TIM3_IRQHandler(void)    { HAL_TIM_IRQHandler(&htim3); }           // тик 1 мс
void EXTI3_IRQHandler(void)   { HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_3); } // PA3, thermal
void EXTI4_IRQHandler(void)   { HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_4); } // PA4, combat
void EXTI9_5_IRQHandler(void) { HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_6); } // PA6, SW энкодера
void HardFault_Handler(void)  { while (1) {} }                          
// ---------- Колбэки HAL ----------
void HAL_GPIO_EXTI_Callback(uint16_t pin)
{
switch (pin)
{
    case BTN_THERMAL_PIN:
    {
        button_irq(&g_btn_thermal);
        break;
    }

    case BTN_COMBAT_PIN:
    {
        button_irq(&g_btn_combat);
        break;
    }

    case ENC_SW_PIN:
    {
        button_irq(&g_btn_enc);
        break;
    }

    default:
    {
        break;
    }
}
}

// Тик 1 мс
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
    if (htim->Instance == TIM3) 
    {
        app_tick();
    }
}

int main(void)
{
    HAL_Init();
    app_init();

    while (1)
    {
        __WFI();
    }
}