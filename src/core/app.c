#include "app.h"
#include "config.h"
#include "event.h"
#include "timer.h"

// Драйверы (DL)
#include "button.h"
#include "led.h"
#include "analog.h"

// Подсистемы (CL)
#include "photo_sensor.h"
#include "thermal_traps.h"
#include "combat_system.h"
#include "alarm_system.h"
#include "weapon_system.h"

// Системный уровень (BL)
#include "system_state.h"

// Экземпляры. Светодиодами управляют подсистемы, поэтому они глобальные.
// Кнопки видны только здесь: подсистемы получают от них события, а не читают их состояние.
static button_t s_btn_thermal;   // кнопка тепловых ловушек
static button_t s_btn_combat;    // кнопка боевого режима
static button_t s_btn_enc;       // SW энкодера

led_t g_led_red;                 // тепловые ловушки
led_t g_led_green;               // боевой режим
led_t g_led_yellow;              // датчик / тревога

void app_init(void)
{
    event_init();
    config_init();            // железо; запуск АЦП-триггера позже
    timer_service_init();     // до любого timer_register()

    button_init(&s_btn_thermal, BTN_ID_THERMAL, BTN_THERMAL_PORT, BTN_THERMAL_PIN);
    button_init(&s_btn_combat,  BTN_ID_COMBAT,  BTN_COMBAT_PORT,  BTN_COMBAT_PIN);
    button_init(&s_btn_enc,     BTN_ID_ENC,     ENC_SW_PORT,      ENC_SW_PIN);

    led_init(&g_led_red,    LED_ID_RED,    LED_RED_PORT,    LED_RED_PIN,    0);
    led_init(&g_led_green,  LED_ID_GREEN,  LED_GREEN_PORT,  LED_GREEN_PIN,  0);
    led_init(&g_led_yellow, LED_ID_YELLOW, LED_YELLOW_PORT, LED_YELLOW_PIN, 0);

    analog_init();            // АЦП и DMA ждут триггер

    photo_sensor_init();
    weapon_system_init();
    thermal_traps_init();
    combat_system_init();
    alarm_system_init();
    system_state_init();

    config_start();           // запускаем измерения последним, когда всё готово
}

// Раздача события. Порядок: драйверы, подсистемы, агрегатор.
// Компонент реагирует только на свои события, остальные пропускает.
void app_dispatch(const event_t *e)
{
    // 1. Драйверы
    button_handle(&s_btn_thermal, e);
    button_handle(&s_btn_combat,  e);
    button_handle(&s_btn_enc,     e);
    led_handle(&g_led_red,    e);
    led_handle(&g_led_green,  e);
    led_handle(&g_led_yellow, e);
    analog_handle(e);

    // 2. Подсистемы
    photo_sensor_handle(e);
    thermal_traps_handle(e);
    combat_system_handle(e);
    alarm_system_handle(e);
    weapon_system_handle(e);

    // 3. Агрегатор
    system_state_handle(e);
}

// Главный цикл: обработать все накопившиеся события, затем спать до следующего прерывания.
void app_run(void)
{
    event_t e;
    for (;;)
    {
        while (event_get(&e))
        {
            app_dispatch(&e);
        }
        event_wait();
    }
}
