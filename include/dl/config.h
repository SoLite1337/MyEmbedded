#ifndef CONFIG_H
#define CONFIG_H
#include "stm32f4xx_hal.h"

// НАЗНАЧЕНИЕ:
//   1. Объявление пинов + портов.
//   2. Инициализация: GPIO, EXTI, NVIC, ADC1, TIM1..TIM4.
//   3. Обёртки над HAL.

// Светодиоды (active-high)
#define LED_RED_PORT     GPIOA       // Красный: тепловые ловушки
#define LED_RED_PIN      GPIO_PIN_0
#define LED_GREEN_PORT   GPIOB       // Зелёный: боевой режим
#define LED_GREEN_PIN    GPIO_PIN_10
#define LED_YELLOW_PORT  GPIOA       // Жёлтый: датчик облучения / тревога
#define LED_YELLOW_PIN   GPIO_PIN_2


// Кнопки (active-low, EXTI по обоим фронтам)
#define BTN_THERMAL_PORT GPIOA       // Пуск тепловых ловушек
#define BTN_THERMAL_PIN  GPIO_PIN_3
#define BTN_COMBAT_PORT  GPIOA       // Боевой режим
#define BTN_COMBAT_PIN   GPIO_PIN_4
#define ENC_SW_PORT      GPIOA       // Кнопка энкодера (SW)
#define ENC_SW_PIN       GPIO_PIN_6

// Исполнительные устройства
#define SERVO_PORT       GPIOA       // ШИМ сервопривода (TIM2_CH2)
#define SERVO_PIN        GPIO_PIN_1
#define MOTOR_PORT       GPIOA       // ШИМ мотора (TIM1_CH1)
#define MOTOR_PIN        GPIO_PIN_8

// Энкодер (TIM4 в аппаратном режиме энкодера)
#define ENC_A_PORT       GPIOB       // CLK
#define ENC_A_PIN        GPIO_PIN_6
#define ENC_B_PORT       GPIOB       // DT
#define ENC_B_PIN        GPIO_PIN_7

// Аналоговые датчики (ADC1)
#define PHOTO_PORT       GPIOA       // Фоторезистор (ADC1_IN5)
#define PHOTO_PIN        GPIO_PIN_5
#define POT_PORT         GPIOA       // Потенциометр (ADC1_IN7)
#define POT_PIN          GPIO_PIN_7

// Инициализация всей периферии.
void config_init(void);
// Запуск тика 1 мс (TIM3). Вызывается последним, когда все подсистемы готовы.
void config_start_tick(void);
// Неотфильтрованное состояние кнопки: 1 - нажата (LOW), 0 - отпущена.
uint8_t config_button_pressed(GPIO_TypeDef *port, uint16_t pin);
// Включить / выключить светодиод.
void config_led_write(GPIO_TypeDef *port, uint16_t pin, uint8_t on);
#endif