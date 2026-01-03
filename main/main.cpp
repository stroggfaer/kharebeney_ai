// ======================== main.cpp ========================
#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "i2cdev.h"
#include "ssd1306.h"
#include "config.h"
#include "menu.h"
#include "esp_mac.h"
#include "core/kharebeney_agent.h"
#include "button.h"

// Глобальная переменная для доступа к OLED дисплею из всех экранов
SSD1306_t oled;
MenuState g_menu_state;

void init_i2c() {
    i2cdev_init();
}

void init_oled() {
    memset(&oled, 0, sizeof(SSD1306_t));
    i2c_master_init(&oled, (gpio_num_t)OLED_SDA_PIN, (gpio_num_t)OLED_SCL_PIN, (gpio_num_t)-1);
    i2c_init(&oled, OLED_WIDTH, OLED_HEIGHT);
    ssd1306_clear_screen(&oled, false);
}

// Дескрипторы кнопок
static button_t btn_a, btn_b, btn_c, btn_d;

// Callback-функции для обработки событий кнопок
static void button_a_callback(button_t *btn, button_state_t state) {
    switch(state) {
        case BUTTON_CLICKED:
            menu_handle_input(&oled, &g_menu_state, 0, 1, 1);
            break;
        case BUTTON_PRESSED_LONG:
            // Долгое нажатие кнопки A - возможно, сброс или другая функция
            break;
        default:
            break;
    }
}

static void button_b_callback(button_t *btn, button_state_t state) {
    switch(state) {
        case BUTTON_CLICKED:
            menu_handle_input(&oled, &g_menu_state, 1, 0, 1);
            break;
        case BUTTON_PRESSED_LONG:
            // Долгое нажатие кнопки B
            break;
        default:
            break;
    }
}

static void button_c_callback(button_t *btn, button_state_t state) {
    switch(state) {
        case BUTTON_CLICKED:
            menu_handle_input(&oled, &g_menu_state, 1, 1, 0);
            break;
        case BUTTON_PRESSED_LONG:
            // Долгое нажатие кнопки C
            break;
        default:
            break;
    }
}

static void button_d_callback(button_t *btn, button_state_t state) {
    switch(state) {
        case BUTTON_CLICKED:
            // Кнопка D может использоваться для дополнительных функций
            break;
        case BUTTON_PRESSED_LONG:
            // Долгое нажатие кнопки D
            break;
        default:
            break;
    }
}

void init_buttons() {
    // Инициализация кнопки A
    btn_a.gpio = (gpio_num_t)BTN_A_PIN;
    btn_a.pressed_level = 0; // Активный низкий уровень
    btn_a.internal_pull = true;
    btn_a.autorepeat = false;
    btn_a.callback = button_a_callback;
    button_init(&btn_a);

    // Инициализация кнопки B
    btn_b.gpio = (gpio_num_t)BTN_B_PIN;
    btn_b.pressed_level = 0;
    btn_b.internal_pull = true;
    btn_b.autorepeat = false;
    btn_b.callback = button_b_callback;
    button_init(&btn_b);

    // Инициализация кнопки C
    btn_c.gpio = (gpio_num_t)BTN_C_PIN;
    btn_c.pressed_level = 0;
    btn_c.internal_pull = true;
    btn_c.autorepeat = false;
    btn_c.callback = button_c_callback;
    button_init(&btn_c);

    // Инициализация кнопки D
    btn_d.gpio = (gpio_num_t)BTN_D_PIN;
    btn_d.pressed_level = 0;
    btn_d.internal_pull = true;
    btn_d.autorepeat = false;
    btn_d.callback = button_d_callback;
    button_init(&btn_d);
}

extern "C" void app_main(void) {
    init_i2c();
    init_oled();
    init_buttons();

    // Создаем экземпляр агента
    agent = new KharebeneyAgent();

    menu_init(&oled);
    g_menu_state.selectedIndex = 0;
    g_menu_state.currentScreen = 'E';
    g_menu_state.mode = SCREEN_MAIN;

    while (1) {
        // Обновление агента для синхронизации времени и состояний
        if (DIAGNOSTIC == 0 && agent) {
            agent->update();
        }
       
        static int _main_loop_counter = 0;
        _main_loop_counter++;
        // Логируем каждые 50 тиков (~1s при задержке 20ms), чтобы не спамить
        if (_main_loop_counter % 50 == 0) {
            // printf("MAIN_LOOP: tick=%d mode=%d is_menu_show=%d\n", _main_loop_counter, g_menu_state.mode, g_menu_state.is_menu_show);
        }

        menu_update_status(&oled, &g_menu_state);
        menu_update_active_screen(&oled, &g_menu_state);

        vTaskDelay(pdMS_TO_TICKS(20)); // Увеличиваем задержку с 5 до 20 мс
    }
}