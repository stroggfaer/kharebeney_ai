// ======================== menu.cpp ========================
#include "menu.h"
#include <stdio.h>
#include <string.h>
#include <time.h>
#include "ssd1306.h"
#include "../characters/test.h"
#include "../characters/pico/render_pico.h"
#include "../fonts/icons.h"

// Подключаем заголовочные файлы экранов
#include "food/screen_food.h"
#include "game/screen_game.h"
#include "medicine/screen_medicine.h"
#include "toilet/screen_toilet.h"
#include "status/screen_status.h"
#include "study/screen_study.h"
#include "discipline/screen_discipline.h"
#include "settings/screen_settings.h"
#include "main/screen_main.h"
#include "time_setting/screen_time_setting.h"
#if DIAGNOSTIC == 1
#include "test/screen_test.h"
#endif
#include "../lib/utlis.h"
#include "menu.h"  // Добавляем заголовочный файл меню для доступа к функциям

// Extern для функций экрана настройки времени
extern bool screen_time_setting_needs_redraw();

// ────────────────────────────────────────────────
// Меню: верхний и нижний ряды пунктов
// ────────────────────────────────────────────────
static const char* topMenu[] = {"E","G"};
static const char* bottomMenu[] = {"M","T","C","Y","D","S"};

static const int topCount = 2;
static const int bottomCount = 6;

// ────────────────────────────────────────────────
// Время и батарея (заглушки)
// ────────────────────────────────────────────────
static void get_time_string(char* buf, size_t len) {
    time_t now;
    struct tm* timeinfo;
    time(&now);
    timeinfo = localtime(&now);
    snprintf(buf, len, "%02d:%02d", timeinfo->tm_hour, timeinfo->tm_min);
}
static int get_battery_percent() {
    return 100; // Заглушка: заменить на реальное чтение батареи
}

// ────────────────────────────────────────────────
// Отрисовка верхнего и нижнего меню
// ────────────────────────────────────────────────
static void draw_top_bottom_menu(SSD1306_t* oled, const MenuState* state) {
    char topBuf[64] = "";
    char bottomBuf[32] = "";

    // Формируем объединенное меню в верхней строке
    for (int i = 0; i < topCount; i++) {
        char tmp[8];
        if (state->mode == SCREEN_MAIN && state->selectedIndex == i)
            snprintf(tmp, sizeof(tmp), "[%s]", topMenu[i]);
        else
            snprintf(tmp, sizeof(tmp), " %s ", topMenu[i]);
        strcat(topBuf, tmp);
    }

    // // Добавляем время и процент батареи в ту же строку
    // char timeBuf[16], battBuf[8], status[32];
    // get_time_string(timeBuf, sizeof(timeBuf));
    // snprintf(battBuf, sizeof(battBuf), "%d%%", get_battery_percent());
    // snprintf(status, sizeof(status), " %s %s", timeBuf, battBuf);
    // strcat(topBuf, status);

    // Нижний ряд меню (для совместимости, но не отображаем)
    for (int i = 0; i < bottomCount; i++) {
        char tmp[8];
        if (state->mode == SCREEN_MAIN && state->selectedIndex == i + topCount)
            snprintf(tmp, sizeof(tmp), "[%s]", bottomMenu[i]);
        else
            snprintf(tmp, sizeof(tmp), " %s ", bottomMenu[i]);
        strcat(bottomBuf, tmp);
    }

    // Чистим только строки, где меню (чтобы избежать мерцания)
    memset(oled->_page[0]._segs, 0, 128);
    memset(oled->_page[6]._segs, 0, 128);

    // ssd1306_display_text(oled, 0, topBuf, strlen(topBuf), false);
    // ssd1306_display_text(oled, 6, bottomBuf, strlen(bottomBuf), false);

    ssd1306_display_text_small(oled, 0, 0, topBuf, strlen(topBuf), false, false);
    ssd1306_display_text_small(oled, 6, 0, bottomBuf, strlen(bottomBuf), false, false);

    
}

// ────────────────────────────────────────────────
// 🧩 Инициализация меню
// ────────────────────────────────────────────────
void menu_init(SSD1306_t* oled) {
    ssd1306_clear_screen(oled, false);
    #if DIAGNOSTIC == 1
       draw_screen_test(oled);
    #else
       // Инициализация экрана настройки времени
       screen_time_setting_init(agent);
       
       // Инициализация состояния меню
       MenuState initState = { 
            .selectedIndex = 0, 
            .currentScreen = 'E', 
            .mode = SCREEN_MAIN, 
            .is_menu_show = !screen_time_setting_is_active(agent) 
       };
       
       // Логирование состояния флага при инициализации
       // printf("Menu init: is_menu_show = %d\n", initState.is_menu_show);
       
       // Отрисовываем меню если разрешено
       if (initState.is_menu_show) {
           menu_draw(oled, &initState);
           menu_update_status(oled, &initState);
       }
    #endif
}

// ────────────────────────────────────────────────
// 🎨 Основная функция отрисовки меню
// ────────────────────────────────────────────────
void menu_draw(SSD1306_t* oled, const MenuState* state) {
   // bool showMenu = should_show_menu(state->currentScreen);

    // Экран настройки времени
    if (state->mode == SCREEN_TIME_SETTING) {
        // printf("Menu draw: TIME_SETTING mode, is_menu_show = %d\n", state->is_menu_show);
        // Вызываем обновление для обеспечения синхронизации времени
        screen_time_setting_update(agent);
        // Рисуем только если есть изменения
        if (screen_time_setting_needs_redraw()) {
            screen_time_setting_render(agent, oled);
        }
        // printf("DEBUG: Called screen_time_setting_update from menu_draw\n");
        return; 
    }
    

    // Подменю (экраны)
    if (state->mode == SCREEN_SUBMENU) {
        // printf("Menu draw: SUBMENU mode, is_menu_show = %d\n", state->is_menu_show);
        // Теперь рисуем содержимое выбранного экрана
        switch (state->currentScreen) {
            case 'E': draw_screen_food(oled); break;
            case 'G': draw_screen_game(oled); break;
            case 'M': draw_screen_medicine(oled); break;
            case 'T': draw_screen_toilet(oled); break;
            case 'C': draw_screen_status(oled); break;
            case 'Y': draw_screen_study(oled); break;
            case 'D': draw_screen_discipline(oled); break;
            case 'S': draw_screen_settings(oled); break;
            default:
                ssd1306_clear_screen(oled, false);
                MenuState mainState = { .selectedIndex = 0, .currentScreen = 'E', .mode = SCREEN_MAIN, .is_menu_show = true };
                menu_draw(oled, &mainState);
                break;
        }

        ssd1306_show_buffer(oled);
        return;
    }
    // Главный экран
    // printf("Menu draw: MAIN mode, is_menu_show = %d\n", state->is_menu_show);
    if (state->is_menu_show) {
        draw_top_bottom_menu(oled, state);
    
        draw_screen_main(oled);
      
        ssd1306_show_buffer(oled); 
    }
}
// ────────────────────────────────
// 🔁 Обновление статуса (часы + батарея)
// ────────────────────────────────────────────────
void menu_update_status(SSD1306_t* oled, const MenuState* state) {
    // Показываем статус только если не в режиме настройки времени
    if (state->mode != SCREEN_TIME_SETTING) {
        char timeBuf[16];
        char battBuf[8];
        get_time_string(timeBuf, sizeof(timeBuf));
        snprintf(battBuf, sizeof(battBuf), "%d%%", get_battery_percent());
        char status[32];
        snprintf(status, sizeof(status), "%s %s", timeBuf, battBuf);
        // Очищаем область для статуса (page 0, начиная с seg 60)
        memset(oled->_page[0]._segs + 60, 0, 128 - 60);
        ssd1306_display_text_small(oled, 0, 60, status, strlen(status), false, true);
        ssd1306_show_buffer(oled);
    }
}

// ────────────────────────────────────────────────
// 🔄 Обновление активных экранов (например, экрана настройки времени)
// ────────────────────────────────────────────────
void menu_update_active_screen(SSD1306_t* oled, MenuState* state) {
    // Обновляем экран настройки времени, если он активен
    if (state->mode == SCREEN_TIME_SETTING && screen_time_setting_is_active(agent)) {
        screen_time_setting_update(agent);
        
        // Перерисовываем экран только если есть изменения
        extern bool screen_time_setting_needs_redraw();
        if (screen_time_setting_needs_redraw()) {
            screen_time_setting_render(agent, oled);
        }
        return;
    }

    // Обновление активных подэкранов (SUBMENU)
    if (state->mode == SCREEN_SUBMENU) {
        bool should_close = false;
        if (state->currentScreen == 'E') {
            if (screen_food_update(0)) should_close = true;
        } else if (state->currentScreen == 'M') {
            if (screen_medicine_update(0)) should_close = true;
        } else if (state->currentScreen == 'T') {
            if (screen_toilet_update(0)) should_close = true;
        } else if (state->currentScreen == 'D') {
            if (screen_discipline_update(0)) should_close = true;
        }

        if (should_close) {
            state->mode = SCREEN_MAIN;
            state->is_menu_show = true;
            menu_draw(oled, state);
            return;
        }
    }

    // Обновление главного экрана — нужно перерисовывать каждый тик,
    // чтобы анимация (Pico) могла продвигаться
    if (state->mode == SCREEN_MAIN) {
        // Рисуем верхнее/нижнее меню только если изменилось состояние меню/выделение,
        // чтобы избежать лишнего перерисовывания и моргания
        static int prev_selected = -1;
        static bool prev_menu_show = false;
        if (state->is_menu_show != prev_menu_show || state->selectedIndex != prev_selected) {
            draw_top_bottom_menu(oled, state);
            prev_selected = state->selectedIndex;
            prev_menu_show = state->is_menu_show;
        }

        // Отдельно от меню перерисовываем центр (Pico) — центр очищается/рисуется только для предыдущей области
        draw_screen_main(oled);
        ssd1306_show_buffer(oled);
        return;
    }
}

// ────────────────────────────────────────────────
// 🎮 Обработка кнопок
// ────────────────────────────────────────────────
void menu_handle_input(SSD1306_t* oled, MenuState* state, int btnA, int btnB, int btnC) {
    if (DIAGNOSTIC == 1) {

    } else {
        // Обработка экрана настройки времени
        if (state->mode == SCREEN_TIME_SETTING) {
            // printf("Menu handle input: TIME_SETTING mode, is_menu_show before = %d\n", state->is_menu_show);
            if (btnA == 0) screen_time_setting_handle_button(agent, 'A');
            if (btnB == 0) screen_time_setting_handle_button(agent, 'B');
            if (btnC == 0) screen_time_setting_handle_button(agent, 'C');

            // Если экран настройки времени завершился, возвращаемся в главное меню
            if (!screen_time_setting_is_active(agent)) {
                state->mode = SCREEN_MAIN;
                state->is_menu_show = true;
                // printf("Menu handle input: Exiting TIME_SETTING, is_menu_show = %d\n", state->is_menu_show);
                menu_draw(oled, state);
                return;
            } else {
                state->is_menu_show = false;
                // printf("Menu handle input: In TIME_SETTING, is_menu_show = %d\n", state->is_menu_show);
                menu_draw(oled, state);
                return;
            }
        }

        if (btnA == 0 && state->mode == SCREEN_MAIN) {
            // Переключение пунктов меню
            // printf("Menu handle input: A button, MAIN mode, is_menu_show = %d\n", state->is_menu_show);
            state->selectedIndex = (state->selectedIndex + 1) % (topCount + bottomCount);
            state->is_menu_show = true;
            menu_draw(oled, state);
        }

        if (btnB == 0 && state->mode == SCREEN_MAIN) {
            // Переход в подменю
            // printf("Menu handle input: B button, MAIN mode, is_menu_show = %d\n", state->is_menu_show);
            // Очищаем анимацию Pico при переходе в подменю
            pico_clear(oled);
            pico_reset();

            if (state->selectedIndex < topCount)
                state->currentScreen = topMenu[state->selectedIndex][0];
            else
                state->currentScreen = bottomMenu[state->selectedIndex - topCount][0];
            state->mode = SCREEN_SUBMENU;
            state->is_menu_show = true;
            // Initialize specific submenu state only once on entry
            if (state->currentScreen == 'C') screen_status_init();
            if (state->currentScreen == 'E') screen_food_init();
            if (state->currentScreen == 'M') screen_medicine_init();
            if (state->currentScreen == 'T') screen_toilet_init();
            if (state->currentScreen == 'D') screen_discipline_init();
            menu_draw(oled, state);
            // Consume the button that caused submenu entry so it doesn't immediately act as scroll
            return;
        }

        if (btnC == 0 && state->mode == SCREEN_SUBMENU) {
            // Возврат в главное меню
            // printf("Menu handle input: C button, SUBMENU mode, is_menu_show = %d\n", state->is_menu_show);
            state->mode = SCREEN_MAIN;
            state->is_menu_show = true;
            menu_draw(oled, state);
            return;
        }

        if (state->mode == SCREEN_SUBMENU && state->currentScreen == 'C') {
            if (btnA == 0) {
                handle_screen_status_input('A');
                menu_draw(oled, state);
            }
            if (btnB == 0) {
                handle_screen_status_input('B');
                menu_draw(oled, state);
            }
        }

        // Submenu inputs: Food
        if (state->mode == SCREEN_SUBMENU && state->currentScreen == 'E') {
            if (btnA == 0) {
                handle_screen_food_input('A');
                menu_draw(oled, state);
            }
            if (btnB == 0) {
                handle_screen_food_input('B');
                menu_draw(oled, state);
            }
        }

        // Submenu inputs: Medicine
        if (state->mode == SCREEN_SUBMENU && state->currentScreen == 'M') {
            if (btnB == 0) {
                handle_screen_medicine_input('B');
                menu_draw(oled, state);
            }
        }

        // Submenu inputs: Toilet
        if (state->mode == SCREEN_SUBMENU && state->currentScreen == 'T') {
            if (btnB == 0) {
                handle_screen_toilet_input('B');
                menu_draw(oled, state);
            }
        }

        // Submenu inputs: Discipline
        if (state->mode == SCREEN_SUBMENU && state->currentScreen == 'D') {
            if (btnA == 0) {
                handle_screen_discipline_input('A');
                menu_draw(oled, state);
            }
            if (btnB == 0) {
                handle_screen_discipline_input('B');
                menu_draw(oled, state);
            }
        }

        // Вход в режим настройки времени (нажатие C на главном экране)
        if (btnC == 0 && state->mode == SCREEN_MAIN) {
            // printf("Menu handle input: C button, MAIN mode -> TIME_SETTING, is_menu_show = %d\n", state->is_menu_show);
            // Очищаем анимацию Pico при входе в режим настройки времени
            pico_clear(oled);
            pico_reset();

            state->mode = SCREEN_TIME_SETTING;
            state->is_menu_show = false;
            screen_time_setting_enter(agent);
            menu_draw(oled, state);
            return;
        }
        
        // Обработка нажатия C в режиме TIME_SETTING для выхода
        if (btnC == 0 && state->mode == SCREEN_TIME_SETTING) {
            // printf("Menu handle input: C button, TIME_SETTING mode -> MAIN, is_menu_show = %d\n", state->is_menu_show);
            state->mode = SCREEN_MAIN;
            state->is_menu_show = true;
            screen_time_setting_exit(agent);
            menu_draw(oled, state);
            return; 
        }
    }

}
