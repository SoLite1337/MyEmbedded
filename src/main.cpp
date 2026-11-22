#include "stm32f4xx_hal.h"
#include <cstdio>
#include <cstdint>
#include <cstdlib>

/* ==================== Пины ====================
 PA1 - ШИМ сервопривода (TIM2_CH2)
 PA2 - TX USART2 (консоль)
 PA0 - кнопка энкодера SW (активная LOW)
 PB6 - энкодер A (TIM4_CH1)
 PB7 - энкодер B (TIM4_CH2)
 * ================================================ */

#define SERVO_PORT   GPIOA
#define SERVO_PIN    GPIO_PIN_1
#define ENC_PORT     GPIOB
#define ENC_A_PIN    GPIO_PIN_6
#define ENC_B_PIN    GPIO_PIN_7
#define BTN_PORT     GPIOA
#define BTN_PIN      GPIO_PIN_0

/* ============== ШИМ сервопривода 50 Гц ============== */
#define SERVO_FREQ_HZ   50U
#define TIM_TICK_HZ     1000000U
#define PWM_PSC         16U
#define PWM_ARR         (TIM_TICK_HZ / SERVO_FREQ_HZ - 1U)
#define SERVO_MIN_US    500U
#define SERVO_MAX_US    2400U
#define SERVO_MAX_ANGLE 180U
#define SERVO_CENTER    90U

/* ============== Энкодер EC11 ============== */
#define ENC_COUNTS_PER_DETENT 4
#define ENC_DEG_PER_DETENT    5
#define ENC_MAX_COUNTS  ((SERVO_MAX_ANGLE / ENC_DEG_PER_DETENT) * ENC_COUNTS_PER_DETENT)

/* ============== Кнопка ============== */
#define BTN_DEBOUNCE_MS 200U

/* ============== Глобальный хэндл UART для _write ============== */
UART_HandleTypeDef huart2;


class Servo 
{
    public:
        void init() 
        {
            __HAL_RCC_TIM2_CLK_ENABLE();

            htim_.Instance               = TIM2;
            htim_.Init.Prescaler         = PWM_PSC - 1;
            htim_.Init.CounterMode       = TIM_COUNTERMODE_UP;
            htim_.Init.Period            = PWM_ARR;
            htim_.Init.ClockDivision     = TIM_CLOCKDIVISION_DIV1;
            htim_.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
            HAL_TIM_PWM_Init(&htim_);

            TIM_OC_InitTypeDef oc = {0};
            oc.OCMode     = TIM_OCMODE_PWM1;
            oc.Pulse      = (SERVO_MIN_US + SERVO_MAX_US) / 2U;
            oc.OCPolarity = TIM_OCPOLARITY_HIGH;
            oc.OCFastMode = DISABLE;
            HAL_TIM_PWM_ConfigChannel(&htim_, &oc, TIM_CHANNEL_2);
            HAL_TIM_PWM_Start(&htim_, TIM_CHANNEL_2);
        }

        void setAngle(uint32_t angle) 
        {
            if (angle > SERVO_MAX_ANGLE) angle = SERVO_MAX_ANGLE;
            uint32_t pulse = SERVO_MIN_US
                        + ((SERVO_MAX_US - SERVO_MIN_US) * angle) / SERVO_MAX_ANGLE;
            __HAL_TIM_SET_COMPARE(&htim_, TIM_CHANNEL_2, pulse);
        }

    private:
        TIM_HandleTypeDef htim_;
};

class Encoder 
{
    public:
        void init() 
        {
            __HAL_RCC_TIM4_CLK_ENABLE();

            htim_.Instance               = TIM4;
            htim_.Init.Prescaler         = 0;
            htim_.Init.CounterMode       = TIM_COUNTERMODE_UP;
            htim_.Init.Period            = 0xFFFF;
            htim_.Init.ClockDivision     = TIM_CLOCKDIVISION_DIV1;
            htim_.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;

            TIM_Encoder_InitTypeDef e = {0};
            e.EncoderMode  = TIM_ENCODERMODE_TI12;
            e.IC1Polarity  = TIM_ICPOLARITY_RISING;
            e.IC1Selection = TIM_ICSELECTION_DIRECTTI;
            e.IC1Prescaler = TIM_ICPSC_DIV1;
            e.IC1Filter    = 15;
            e.IC2Polarity  = TIM_ICPOLARITY_RISING;
            e.IC2Selection = TIM_ICSELECTION_DIRECTTI;
            e.IC2Prescaler = TIM_ICPSC_DIV1;
            e.IC2Filter    = 15;

            HAL_TIM_Encoder_Init(&htim_, &e);
            HAL_TIM_Encoder_Start(&htim_, TIM_CHANNEL_ALL);

            last_ = (uint16_t)__HAL_TIM_GET_COUNTER(&htim_);
            pos_  = ENC_MAX_COUNTS / 2;
        }

        bool update() 
        {
            uint16_t cnt   = (uint16_t)__HAL_TIM_GET_COUNTER(&htim_);
            int16_t  delta = (int16_t)(uint16_t)(cnt - last_);
            last_ = cnt;
            if (delta == 0) 
            {
                return false;
            }

            pos_ += delta;
            if (pos_ < 0)
            {
                pos_ = 0;
            }
            if (pos_ > ENC_MAX_COUNTS) 
            {
                pos_ = ENC_MAX_COUNTS;
            }
            return true;
        }

        // Сброс позиции в центр (90°) БЕЗ изменения счётчика таймера
        void resetToCenter() 
        {
            pos_ = ENC_MAX_COUNTS / 2;
        }

        int32_t position() const { return pos_; }
        int     angle() const 
        {
            return (int)((pos_ * ENC_DEG_PER_DETENT) / ENC_COUNTS_PER_DETENT);
        }

    private:
        TIM_HandleTypeDef htim_;
        uint16_t          last_ = 0;
        int32_t           pos_  = 0;
};

class Button 
{
    public:
        void init() 
        {
            // Пин уже сконфигурирован в GPIO_Init как input pull-up.
            was_pressed_ = false;
            last_ms_     = 0;
            count_       = 0;
        }

        // Возвращает true ровно один раз на нажатие (по фронту + антидребезг)
        bool pressed() 
        {
            bool now_pressed = (HAL_GPIO_ReadPin(BTN_PORT, BTN_PIN) == GPIO_PIN_RESET);
            bool fire = false;

            if (now_pressed && !was_pressed_) {
                uint32_t now = HAL_GetTick();
                if (now - last_ms_ > BTN_DEBOUNCE_MS) {
                    last_ms_ = now;
                    count_++;
                    fire = true;
                }
            }
            was_pressed_ = now_pressed;
            return fire;
        }

        uint32_t count() const { return count_; }

    private:
        bool     was_pressed_ = false;
        uint32_t last_ms_     = 0;
        uint32_t count_       = 0;
};

/* ==================== GPIO ==================== */
static void GPIO_Init(void)
{
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();

    GPIO_InitTypeDef g = {0};

    /* PA1 - TIM2_CH2 серва */
    g.Pin       = SERVO_PIN;
    g.Mode      = GPIO_MODE_AF_PP;
    g.Pull      = GPIO_NOPULL;
    g.Speed     = GPIO_SPEED_FREQ_LOW;
    g.Alternate = GPIO_AF1_TIM2;
    HAL_GPIO_Init(SERVO_PORT, &g);

    /* PA2 - USART2_TX */
    g.Pin       = GPIO_PIN_2;
    g.Mode      = GPIO_MODE_AF_PP;
    g.Pull      = GPIO_PULLUP;
    g.Speed     = GPIO_SPEED_FREQ_VERY_HIGH;
    g.Alternate = GPIO_AF7_USART2;
    HAL_GPIO_Init(GPIOA, &g);

    /* PA0 - кнопка энкодера SW (вход, подтяжка вверх) */
    g.Pin       = BTN_PIN;
    g.Mode      = GPIO_MODE_INPUT;
    g.Pull      = GPIO_PULLUP;
    g.Speed     = GPIO_SPEED_FREQ_LOW;
    g.Alternate = 0;
    HAL_GPIO_Init(BTN_PORT, &g);

    /* PB6/PB7 - TIM4 энкодер */
    g.Pin       = ENC_A_PIN | ENC_B_PIN;
    g.Mode      = GPIO_MODE_AF_PP;
    g.Pull      = GPIO_PULLUP;
    g.Speed     = GPIO_SPEED_FREQ_LOW;
    g.Alternate = GPIO_AF2_TIM4;
    HAL_GPIO_Init(ENC_PORT, &g);
}

/* ==================== USART2 ==================== */
static void UART2_Init(void)
{
    __HAL_RCC_USART2_CLK_ENABLE();

    huart2.Instance          = USART2;
    huart2.Init.BaudRate     = 115200;
    huart2.Init.WordLength   = UART_WORDLENGTH_8B;
    huart2.Init.StopBits     = UART_STOPBITS_1;
    huart2.Init.Parity       = UART_PARITY_NONE;
    huart2.Init.Mode         = UART_MODE_TX;
    huart2.Init.HwFlowCtl    = UART_HWCONTROL_NONE;
    huart2.Init.OverSampling = UART_OVERSAMPLING_16;
    HAL_UART_Init(&huart2);
}

/* ==================== main ==================== */
int main(void)
{
    HAL_Init();
    GPIO_Init();
    UART2_Init();

    Servo   servo;
    Encoder encoder;
    Button  button;

    servo.init();
    encoder.init();
    button.init();

    setvbuf(stdout, NULL, _IONBF, 0);

    printf("Servo + Encoder + Button started\r\n");
    printf("Rotate encoder or press SW (PA0) to reset to 90 deg\r\n");

    int last_angle = -1;

    while (1)
    {
        // Кнопка: сброс в 90°
        if (button.pressed())
        {
            encoder.resetToCenter();
            servo.setAngle(SERVO_CENTER);
            last_angle = (int)SERVO_CENTER;

            printf("[BTN] press #%lu -> 90 deg  (enc=%ld)\r\n", (unsigned long)button.count(), (long)encoder.position());
        }

        // Энкодер: обычное вращение
        if (encoder.update())
        {
            int angle = encoder.angle();
            if (angle != last_angle)
            {
                last_angle = angle;
                servo.setAngle((uint32_t)angle);
                printf("enc=%3ld  angle=%3d deg\r\n", (long)encoder.position(), angle);
            }
        }

        HAL_Delay(5);
    }
}

/* ==================== Обработчики / ретаргет ==================== */
extern "C" {

void SysTick_Handler(void)
{
    HAL_IncTick();
}

int _write(int fd, char *ptr, int len)
{
    (void)fd;
    HAL_UART_Transmit(&huart2, (uint8_t *)ptr, (uint16_t)len, HAL_MAX_DELAY);
    return len;
}

} // extern "C"

void Error_Handler(void)
{
    __disable_irq();
    while (1) { }
}