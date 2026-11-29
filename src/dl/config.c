#include "config.h"

// Хэндлы периферии. Определил здесь, в остальных файлах решил использовать через extern.
TIM_HandleTypeDef htim1;   // ШИМ мотора
TIM_HandleTypeDef htim2;   // ШИМ сервопривода
TIM_HandleTypeDef htim3;   // Системный тик 1 мс
TIM_HandleTypeDef htim4;   // Энкодер
ADC_HandleTypeDef hadc1;   // Фоторезистор и потенциометр

// Настройка всех пинов.
static void config_gpio_init(void)
{
    GPIO_InitTypeDef g = {0};
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();

    // Кнопки: EXTI по обоим фронтам, подтяжка к питанию.
    g.Mode  = GPIO_MODE_IT_RISING_FALLING;
    g.Pull  = GPIO_PULLUP;
    g.Speed = GPIO_SPEED_FREQ_LOW;
    g.Pin   = BTN_THERMAL_PIN | BTN_COMBAT_PIN;
    HAL_GPIO_Init(GPIOA, &g);

    // Кнопка энкодера: тоже по обоим фронтам, антидребезг делает button_t.
    g.Pin = ENC_SW_PIN;
    HAL_GPIO_Init(ENC_SW_PORT, &g);

    // Светодиоды: push-pull выходы.
    g.Mode  = GPIO_MODE_OUTPUT_PP;
    g.Pull  = GPIO_NOPULL;
    g.Speed = GPIO_SPEED_FREQ_LOW;
    g.Pin   = LED_RED_PIN | LED_YELLOW_PIN;
    HAL_GPIO_Init(GPIOA, &g);
    g.Pin = LED_GREEN_PIN;
    HAL_GPIO_Init(GPIOB, &g);

    // Серво: PA1 -> TIM2_CH2.
    g.Mode      = GPIO_MODE_AF_PP;
    g.Speed     = GPIO_SPEED_FREQ_HIGH;
    g.Pin       = SERVO_PIN;
    g.Alternate = GPIO_AF1_TIM2;
    HAL_GPIO_Init(SERVO_PORT, &g);

    // Мотор: PA8 -> TIM1_CH1.
    g.Pin       = MOTOR_PIN;
    g.Alternate = GPIO_AF1_TIM1;
    HAL_GPIO_Init(MOTOR_PORT, &g);

    // Энкодер: PB6/PB7 -> TIM4_CH1/CH2, с подтяжкой.
    g.Pin       = ENC_A_PIN | ENC_B_PIN;
    g.Pull      = GPIO_PULLUP;
    g.Alternate = GPIO_AF2_TIM4;
    HAL_GPIO_Init(ENC_A_PORT, &g);

    // Аналоговые входы: PA5 (фоторезистор) и PA7 (потенциометр).
    g.Pin  = PHOTO_PIN | POT_PIN;
    g.Mode = GPIO_MODE_ANALOG;
    g.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(GPIOA, &g);
}

// Прерывания кнопок. Обработчики ставят флаг, приоритет 0 (выше TIM3).
static void config_exti_nvic_init(void)
{
    HAL_NVIC_SetPriority(EXTI3_IRQn, 0, 0);     // PA3
    HAL_NVIC_EnableIRQ(EXTI3_IRQn);
    HAL_NVIC_SetPriority(EXTI4_IRQn, 0, 0);     // PA4
    HAL_NVIC_EnableIRQ(EXTI4_IRQn);
    HAL_NVIC_SetPriority(EXTI9_5_IRQn, 0, 0);   // PA6
    HAL_NVIC_EnableIRQ(EXTI9_5_IRQn);
}

// Таймеры. Такт 16 МГц (HSI), делитель 16 -> 1 МГц, то есть 1 тик = 1 мкс.
static void config_timers_init(void)
{
    // TIM3: системный тик 1 мс. Сам запуск делает config_start_tick().
    __HAL_RCC_TIM3_CLK_ENABLE();
    htim3.Instance               = TIM3;
    htim3.Init.Prescaler         = 16 - 1;
    htim3.Init.Period            = 1000 - 1;
    htim3.Init.CounterMode       = TIM_COUNTERMODE_UP;
    htim3.Init.ClockDivision     = TIM_CLOCKDIVISION_DIV1;
    htim3.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
    HAL_TIM_Base_Init(&htim3);
    HAL_NVIC_SetPriority(TIM3_IRQn, 1, 0);
    HAL_NVIC_EnableIRQ(TIM3_IRQn);

    // TIM4: энкодер, считает оба канала, цифровой фильтр на входах.
    __HAL_RCC_TIM4_CLK_ENABLE();
    htim4.Instance       = TIM4;
    htim4.Init.Prescaler = 0;
    htim4.Init.Period    = 0xFFFF;
    TIM_Encoder_InitTypeDef e = {0};
    e.EncoderMode  = TIM_ENCODERMODE_TI12;
    e.IC1Polarity  = TIM_ICPOLARITY_RISING;
    e.IC1Selection = TIM_ICSELECTION_DIRECTTI;
    e.IC1Filter    = 15;
    e.IC2Polarity  = TIM_ICPOLARITY_RISING;
    e.IC2Selection = TIM_ICSELECTION_DIRECTTI;
    e.IC2Filter    = 15;
    HAL_TIM_Encoder_Init(&htim4, &e);
    HAL_TIM_Encoder_Start(&htim4, TIM_CHANNEL_ALL);

    // TIM2: серво, период 20 мс (50 Гц), стартовый импульс 1500 мкс (центр).
    __HAL_RCC_TIM2_CLK_ENABLE();
    htim2.Instance       = TIM2;
    htim2.Init.Prescaler = 16 - 1;
    htim2.Init.Period    = (1000000 / 50) - 1;
    HAL_TIM_PWM_Init(&htim2);
    TIM_OC_InitTypeDef oc = {0};
    oc.OCMode     = TIM_OCMODE_PWM1;
    oc.Pulse      = 1500;
    oc.OCPolarity = TIM_OCPOLARITY_HIGH;
    HAL_TIM_PWM_ConfigChannel(&htim2, &oc, TIM_CHANNEL_2);
    HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_2);

    // TIM1: мотор, ШИМ 1 кГц, скважность 0..1000, стартует с нуля.
    __HAL_RCC_TIM1_CLK_ENABLE();
    htim1.Instance       = TIM1;
    htim1.Init.Prescaler = 16 - 1;
    htim1.Init.Period    = 1000 - 1;
    HAL_TIM_PWM_Init(&htim1);
    oc.Pulse = 0;
    HAL_TIM_PWM_ConfigChannel(&htim1, &oc, TIM_CHANNEL_1);
    HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_1);
}

// АЦП: одиночные преобразования 12 бит, запуск программный, каналы переключает analog.c.
static void config_adc_init(void)
{
    __HAL_RCC_ADC1_CLK_ENABLE();
    hadc1.Instance                   = ADC1;
    hadc1.Init.ClockPrescaler        = ADC_CLOCK_SYNC_PCLK_DIV4;
    hadc1.Init.Resolution            = ADC_RESOLUTION_12B;
    hadc1.Init.ScanConvMode          = DISABLE;
    hadc1.Init.ContinuousConvMode    = DISABLE;
    hadc1.Init.DiscontinuousConvMode = DISABLE;
    hadc1.Init.ExternalTrigConvEdge  = ADC_EXTERNALTRIGCONVEDGE_NONE;
    hadc1.Init.DataAlign             = ADC_DATAALIGN_RIGHT;
    hadc1.Init.NbrOfConversion       = 1;
    hadc1.Init.EOCSelection          = ADC_EOC_SINGLE_CONV;
    HAL_ADC_Init(&hadc1);
}

// Инициализация всей периферии. Тик 1 мс здесь ещё не стартует.
void config_init(void)
{
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();
    __HAL_RCC_SYSCFG_CLK_ENABLE();   // для EXTI

    config_gpio_init();
    config_exti_nvic_init();
    config_adc_init();
    config_timers_init();
}

// Запуск тика 1 мс. Вызывается из app_init() последним.
void config_start_tick(void)
{
    HAL_TIM_Base_Start_IT(&htim3);
}

// Кнопка замыкает на GND.
uint8_t config_button_pressed(GPIO_TypeDef *port, uint16_t pin)
{
    return (HAL_GPIO_ReadPin(port, pin) == GPIO_PIN_RESET) ? 1u : 0u;
}

// Светодиод active-high
void config_led_write(GPIO_TypeDef *port, uint16_t pin, uint8_t on)
{
    HAL_GPIO_WritePin(port, pin, on ? GPIO_PIN_SET : GPIO_PIN_RESET);
}