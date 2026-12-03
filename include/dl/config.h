#ifndef CONFIG_H
#define CONFIG_H
#include "stm32f4xx_hal.h"

// НАЗНАЧЕНИЕ:
//   1. Все пины и порты платы в одном месте.
//   2. Инициализация периферии: GPIO, EXTI, NVIC, ADC1 + DMA, TIM1..TIM5.
//   3. Тонкие обёртки над HAL, чтобы верхние слои не работали с HAL напрямую.

// --- Светодиоды (active-high) ---
#define LED_RED_PORT     GPIOA       // Красный: тепловые ловушки
#define LED_RED_PIN      GPIO_PIN_0
#define LED_GREEN_PORT   GPIOB       // Зелёный: боевой режим
#define LED_GREEN_PIN    GPIO_PIN_10
#define LED_YELLOW_PORT  GPIOA       // Жёлтый: датчик облучения / тревога
#define LED_YELLOW_PIN   GPIO_PIN_2

// --- Кнопки (active-low: кнопка замыкает пин на GND, внутренний pull-up, EXTI по обоим фронтам) ---
#define BTN_THERMAL_PORT GPIOA       // Пуск тепловых ловушек
#define BTN_THERMAL_PIN  GPIO_PIN_3
#define BTN_COMBAT_PORT  GPIOA       // Боевой режим
#define BTN_COMBAT_PIN   GPIO_PIN_4
#define ENC_SW_PORT      GPIOA       // Кнопка энкодера (SW)
#define ENC_SW_PIN       GPIO_PIN_6

// --- Исполнительные устройства ---
#define SERVO_PORT       GPIOA       // ШИМ сервопривода (TIM2_CH2)
#define SERVO_PIN        GPIO_PIN_1
#define MOTOR_PORT       GPIOA       // ШИМ мотора (TIM1_CH1)
#define MOTOR_PIN        GPIO_PIN_8

// --- Энкодер (TIM4 в аппаратном режиме энкодера) ---
#define ENC_A_PORT       GPIOB       // A / CLK
#define ENC_A_PIN        GPIO_PIN_6
#define ENC_B_PORT       GPIOB       // B / DT
#define ENC_B_PIN        GPIO_PIN_7

// --- Аналоговые датчики (ADC1) ---
#define PHOTO_PORT       GPIOA       // Фоторезистор (ADC1_IN5)
#define PHOTO_PIN        GPIO_PIN_5
#define POT_PORT         GPIOA       // Потенциометр (ADC1_IN7)
#define POT_PIN          GPIO_PIN_7

// Как часто TIM3 запускает измерение АЦП. Это не тик системы: таймер только
// стартует АЦП, а процессор просыпается, когда DMA положил готовые данные.
#define ADC_SAMPLE_PERIOD_MS  10u

// Инициализация всей периферии. Измерения АЦП здесь не стартуют.
void config_init(void);

// Запуск измерений АЦП. Вызывается последним в app_init().
void config_start(void);

// Сырое состояние кнопки: 1 - нажата (LOW), 0 - отпущена.
uint8_t config_button_pressed(GPIO_TypeDef *port, uint16_t pin);

// Включить / выключить светодиод.
void config_led_write(GPIO_TypeDef *port, uint16_t pin, uint8_t on);

#endif
