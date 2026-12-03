#include "config.h"
#include "encoder.h"

// Хэндлы периферии. Определены здесь, в остальных файлах используются через extern.
TIM_HandleTypeDef htim1;      // ШИМ мотора
TIM_HandleTypeDef htim2;      // ШИМ сервопривода
TIM_HandleTypeDef htim3;      // Запуск АЦП (TRGO)
TIM_HandleTypeDef htim4;      // Энкодер
TIM_HandleTypeDef htim5;      // Время для сервиса таймеров (core/timer.c)
ADC_HandleTypeDef hadc1;      // Фоторезистор и потенциометр
DMA_HandleTypeDef hdma_adc1;  // DMA для АЦП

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

    // Аналоговые входы: PA5 (фото) и PA7 (потенциометр).
    g.Pin  = PHOTO_PIN | POT_PIN;
    g.Mode = GPIO_MODE_ANALOG;
    g.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(GPIOA, &g);
}

// Прерывания. Все с одним приоритетом: обработчики только кладут событие в очередь,
// вложенность не нужна.
static void config_exti_nvic_init(void)
{
    HAL_NVIC_SetPriority(EXTI3_IRQn, 1, 0);     // PA3
    HAL_NVIC_EnableIRQ(EXTI3_IRQn);
    HAL_NVIC_SetPriority(EXTI4_IRQn, 1, 0);     // PA4
    HAL_NVIC_EnableIRQ(EXTI4_IRQn);
    HAL_NVIC_SetPriority(EXTI9_5_IRQn, 1, 0);   // PA6
    HAL_NVIC_EnableIRQ(EXTI9_5_IRQn);
}

// Таймеры. Тактирование 16 МГц (HSI), делитель 16 -> 1 МГц, то есть 1 отсчёт = 1 мкс.
static void config_timers_init(void)
{
    // TIM5: 32-битный счётчик микросекунд для сервиса таймеров. Свободно считает,
    // прерывание по каналу сравнения включает сам сервис, только когда есть что ждать.
    __HAL_RCC_TIM5_CLK_ENABLE();
    htim5.Instance               = TIM5;
    htim5.Init.Prescaler         = 16 - 1;
    htim5.Init.CounterMode       = TIM_COUNTERMODE_UP;
    htim5.Init.Period            = 0xFFFFFFFFu;
    htim5.Init.ClockDivision     = TIM_CLOCKDIVISION_DIV1;
    htim5.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
    HAL_TIM_OC_Init(&htim5);
    TIM_OC_InitTypeDef oc5 = {0};
    oc5.OCMode     = TIM_OCMODE_TIMING;      // выход не трогаем, нужен только флаг сравнения
    oc5.Pulse      = 0;
    oc5.OCPolarity = TIM_OCPOLARITY_HIGH;
    HAL_TIM_OC_ConfigChannel(&htim5, &oc5, TIM_CHANNEL_1);
    HAL_TIM_OC_Start(&htim5, TIM_CHANNEL_1);
    HAL_NVIC_SetPriority(TIM5_IRQn, 1, 0);
    HAL_NVIC_EnableIRQ(TIM5_IRQn);

    // TIM3: запускает АЦП. По обновлению выдаёт TRGO, прерываний нет.
    __HAL_RCC_TIM3_CLK_ENABLE();
    htim3.Instance               = TIM3;
    htim3.Init.Prescaler         = 16 - 1;
    htim3.Init.Period            = (ADC_SAMPLE_PERIOD_MS * 1000u) - 1;
    htim3.Init.CounterMode       = TIM_COUNTERMODE_UP;
    htim3.Init.ClockDivision     = TIM_CLOCKDIVISION_DIV1;
    htim3.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
    HAL_TIM_Base_Init(&htim3);
    TIM_MasterConfigTypeDef m = {0};
    m.MasterOutputTrigger = TIM_TRGO_UPDATE;
    m.MasterSlaveMode     = TIM_MASTERSLAVEMODE_DISABLE;
    HAL_TIMEx_MasterConfigSynchronization(&htim3, &m);

    // TIM4: энкодер. Период = один щелчок (4 отсчёта), поэтому событие обновления
    // таймера приходит ровно раз на щелчок. Направление берётся из бита DIR.
    __HAL_RCC_TIM4_CLK_ENABLE();
    htim4.Instance       = TIM4;
    htim4.Init.Prescaler = 0;
    htim4.Init.Period    = ENC_COUNTS_PER_DETENT - 1;
    TIM_Encoder_InitTypeDef e = {0};
    e.EncoderMode  = TIM_ENCODERMODE_TI12;
    e.IC1Polarity  = TIM_ICPOLARITY_RISING;
    e.IC1Selection = TIM_ICSELECTION_DIRECTTI;
    e.IC1Filter    = 15;
    e.IC2Polarity  = TIM_ICPOLARITY_RISING;
    e.IC2Selection = TIM_ICSELECTION_DIRECTTI;
    e.IC2Filter    = 15;
    HAL_TIM_Encoder_Init(&htim4, &e);
    __HAL_TIM_CLEAR_FLAG(&htim4, TIM_FLAG_UPDATE);   // инициализация выставила флаг
    __HAL_TIM_ENABLE_IT(&htim4, TIM_IT_UPDATE);
    HAL_TIM_Encoder_Start(&htim4, TIM_CHANNEL_ALL);
    HAL_NVIC_SetPriority(TIM4_IRQn, 1, 0);
    HAL_NVIC_EnableIRQ(TIM4_IRQn);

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

// АЦП: сканирует два канала (фото, потенциометр) по триггеру TIM3, результат
// кладёт в память через DMA. Когда оба значения готовы, DMA вызывает прерывание.
static void config_adc_init(void)
{
    __HAL_RCC_ADC1_CLK_ENABLE();
    __HAL_RCC_DMA2_CLK_ENABLE();

    // DMA2 Stream0 Channel0 обслуживает ADC1. Кольцевой режим: после двух значений
    // снова пишем с начала буфера.
    hdma_adc1.Instance                 = DMA2_Stream0;
    hdma_adc1.Init.Channel             = DMA_CHANNEL_0;
    hdma_adc1.Init.Direction           = DMA_PERIPH_TO_MEMORY;
    hdma_adc1.Init.PeriphInc           = DMA_PINC_DISABLE;
    hdma_adc1.Init.MemInc              = DMA_MINC_ENABLE;
    hdma_adc1.Init.PeriphDataAlignment = DMA_PDATAALIGN_HALFWORD;
    hdma_adc1.Init.MemDataAlignment    = DMA_MDATAALIGN_HALFWORD;
    hdma_adc1.Init.Mode                = DMA_CIRCULAR;
    hdma_adc1.Init.Priority            = DMA_PRIORITY_LOW;
    hdma_adc1.Init.FIFOMode            = DMA_FIFOMODE_DISABLE;
    HAL_DMA_Init(&hdma_adc1);
    __HAL_LINKDMA(&hadc1, DMA_Handle, hdma_adc1);
    HAL_NVIC_SetPriority(DMA2_Stream0_IRQn, 1, 0);
    HAL_NVIC_EnableIRQ(DMA2_Stream0_IRQn);

    hadc1.Instance                   = ADC1;
    hadc1.Init.ClockPrescaler        = ADC_CLOCK_SYNC_PCLK_DIV4;
    hadc1.Init.Resolution            = ADC_RESOLUTION_12B;
    hadc1.Init.ScanConvMode          = ENABLE;
    hadc1.Init.ContinuousConvMode    = DISABLE;
    hadc1.Init.DiscontinuousConvMode = DISABLE;
    hadc1.Init.ExternalTrigConvEdge  = ADC_EXTERNALTRIGCONVEDGE_RISING;
    hadc1.Init.ExternalTrigConv      = ADC_EXTERNALTRIGCONV_T3_TRGO;
    hadc1.Init.DataAlign             = ADC_DATAALIGN_RIGHT;
    hadc1.Init.NbrOfConversion       = 2;
    hadc1.Init.DMAContinuousRequests = ENABLE;
    hadc1.Init.EOCSelection          = ADC_EOC_SINGLE_CONV;
    HAL_ADC_Init(&hadc1);

    // Порядок в последовательности: сначала фото (rank 1), потом потенциометр (rank 2).
    ADC_ChannelConfTypeDef c = {0};
    c.SamplingTime = ADC_SAMPLETIME_144CYCLES;
    c.Channel = ADC_CHANNEL_5;  c.Rank = 1;  HAL_ADC_ConfigChannel(&hadc1, &c);
    c.Channel = ADC_CHANNEL_7;  c.Rank = 2;  HAL_ADC_ConfigChannel(&hadc1, &c);
}

// Инициализация всей периферии.
void config_init(void)
{
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();
    __HAL_RCC_SYSCFG_CLK_ENABLE();   // нужен для EXTI

    config_gpio_init();
    config_exti_nvic_init();
    config_adc_init();
    config_timers_init();
}

// Запуск измерений: с этого момента TIM3 раз в ADC_SAMPLE_PERIOD_MS запускает АЦП.
void config_start(void)
{
    HAL_TIM_Base_Start(&htim3);
}

// Кнопка замыкает пин на GND, поэтому нажата = RESET.
uint8_t config_button_pressed(GPIO_TypeDef *port, uint16_t pin)
{
    return (HAL_GPIO_ReadPin(port, pin) == GPIO_PIN_RESET) ? 1u : 0u;
}

// Светодиод active-high: 1 = горит.
void config_led_write(GPIO_TypeDef *port, uint16_t pin, uint8_t on)
{
    HAL_GPIO_WritePin(port, pin, on ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

// --- Время для HAL без SysTick ---
// По умолчанию HAL запускает SysTick на 1 мс, и он будил бы процессор каждую миллисекунду.
// Здесь SysTick не запускается, а время для внутренних таймаутов HAL берётся у TIM5.
HAL_StatusTypeDef HAL_InitTick(uint32_t TickPriority)
{
    (void)TickPriority;
    return HAL_OK;
}

uint32_t HAL_GetTick(void)
{
    return TIM5->CNT / 1000u;
}
