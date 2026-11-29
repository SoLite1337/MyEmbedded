#include "app.h"
#include "config.h"

// Драйверы (DL)
#include "button.h"
#include "led.h"
#include "analog.h"

// Подсистемы (CL)
#include "thermal_traps.h"
#include "combat_system.h"
#include "alarm_system.h"
#include "weapon_system.h"

// Системный уровень (BL)
#include "system_state.h"

// Общие экземпляры. 
button_t g_btn_thermal;   // кнопка тепловых ловушек
button_t g_btn_combat;    // кнопка боевого режима
button_t g_btn_enc;       // SW энкодера

led_t g_led_red;          // тепловые ловушки
led_t g_led_green;        // боевой режим
led_t g_led_yellow;       // датчик / тревога

void app_init(void)
{
    config_init();

    button_init(&g_btn_thermal, BTN_THERMAL_PORT, BTN_THERMAL_PIN);
    button_init(&g_btn_combat,  BTN_COMBAT_PORT,  BTN_COMBAT_PIN);
    button_init(&g_btn_enc,     ENC_SW_PORT,      ENC_SW_PIN);

    led_init(&g_led_red,    LED_RED_PORT,    LED_RED_PIN,    0);
    led_init(&g_led_green,  LED_GREEN_PORT,  LED_GREEN_PIN,  0);
    led_init(&g_led_yellow, LED_YELLOW_PORT, LED_YELLOW_PIN, 0);

    analog_init();

    weapon_system_init();
    thermal_traps_init();
    combat_system_init();
    alarm_system_init();
    system_state_init();

    config_start_tick(); 
}

// Тик системы, раз в 1 мс. Порядок важен:
// сначала драйверы, затем подсистемы, в конце агрегатор.
void app_tick(void)
{
    // 1. Драйверы
    button_tick(&g_btn_thermal);
    button_tick(&g_btn_combat);
    button_tick(&g_btn_enc);
    analog_tick();
    led_tick(&g_led_red);
    led_tick(&g_led_green);
    led_tick(&g_led_yellow);

    // 2. Подсистемы
    thermal_traps_tick();
    combat_system_tick();
    alarm_system_tick();

    // 3. Орудие после combat_system, чтобы оно знало, заблокировано ли наведение
    weapon_system_tick();

    // 4. Агрегатор
    system_state_tick();
}