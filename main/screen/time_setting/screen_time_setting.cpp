#include "screen_time_setting.h"
#include "../../lib/utlis.h"
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

// Глобальное состояние экрана настройки времени
static time_setting_screen_t time_setting_screen = {
    .state = TIME_SETTING_IDLE,
    .current_hour = 0,
    .current_minute = 0,
    .current_second = 0,
    .is_blinking = false,
    .last_blink_time = 0,
    .enter_time = 0,
    .last_second_update = 0,
    .needs_redraw = false
};

// Константы для мигания
#define BLINK_INTERVAL_MS 500
#define TIMEOUT_MS 30000  // 30 секунд таймаут

void screen_time_setting_init(KharebeneyAgent* agent) {
    // Инициализация состояния
    time_setting_screen.state = TIME_SETTING_IDLE;
    time_setting_screen.is_blinking = false;
    time_setting_screen.last_blink_time = 0;
    time_setting_screen.enter_time = 0;
}

void screen_time_setting_update(KharebeneyAgent* agent) {
    if (time_setting_screen.state == TIME_SETTING_IDLE) {
        return;
    }

    unsigned long current_time = xTaskGetTickCount() * 10; // Предполагаем 100Hz

    // Проверка таймаута
    if (time_setting_screen.enter_time > 0 &&
        (current_time - time_setting_screen.enter_time) > TIMEOUT_MS) {
        screen_time_setting_exit(agent);
        return;
    }

    // Обновление мигания
    if ((current_time - time_setting_screen.last_blink_time) >= BLINK_INTERVAL_MS) {
        time_setting_screen.is_blinking = !time_setting_screen.is_blinking;
        time_setting_screen.last_blink_time = current_time;
        time_setting_screen.needs_redraw = true;
    }

    // 🔹 Реальный "тик" секунд
    if (time_setting_screen.state == TIME_SETTING_NORMAL) {
        if ((current_time - time_setting_screen.last_second_update) >= 1000) {
            time_setting_screen.last_second_update = current_time;

            // Инкремент секунд
            time_setting_screen.current_second++;
            if (time_setting_screen.current_second >= 60) {
                time_setting_screen.current_second = 0;
                time_setting_screen.current_minute++;
                if (time_setting_screen.current_minute >= 60) {
                    time_setting_screen.current_minute = 0;
                    time_setting_screen.current_hour = (time_setting_screen.current_hour + 1) % 24;
                }
            }
            
            time_setting_screen.needs_redraw = true;
        }
    }
}

void screen_time_setting_render(KharebeneyAgent* agent, SSD1306_t* oled) {
    if (time_setting_screen.state == TIME_SETTING_IDLE) {
        return;
    }

    // Чистим весь экран
    ssd1306_clear_screen(oled, 0);

    char time_buffer[9];
    
    // Для штатного режима отображаем текущее системное время
    if (time_setting_screen.state == TIME_SETTING_NORMAL) {
        // Используем внутренние значения, которые обновляются в screen_time_setting_update
        format_time_string(time_setting_screen.current_hour,
                          time_setting_screen.current_minute,
                          time_setting_screen.current_second,
                          time_buffer);
    } else {
        // Для режимов редактирования используем текущие значения
        format_time_string(time_setting_screen.current_hour,
                          time_setting_screen.current_minute,
                          time_setting_screen.current_second,
                          time_buffer);
    }

    // Отображение заголовка (перезаписывает верхнюю строку)
    ssd1306_display_text(oled, 0, (const char*)"Time Setting", 12, false);

    // Отображение времени с миганием активного поля
    int y_pos = 2;

    if (time_setting_screen.state == TIME_SETTING_NORMAL) {
        // Штатный режим - время отображается нормально
        ssd1306_display_text(oled, y_pos, (const char*)time_buffer, 8, false);
    } else if (time_setting_screen.state == TIME_SETTING_HOURS) {
        // Часы мигают
        if (time_setting_screen.is_blinking) {
            char hours_part[3] = "__";
            char mins_secs[7];
            snprintf(mins_secs, sizeof(mins_secs), ":%02d:%02d",
                    time_setting_screen.current_minute,
                    time_setting_screen.current_second);
            ssd1306_display_text(oled, y_pos, (const char*)hours_part, 2, false);
            ssd1306_display_text(oled, y_pos, (const char*)mins_secs, 6, false);
        } else {
            ssd1306_display_text(oled, y_pos, (const char*)time_buffer, 8, false);
        }
    } else if (time_setting_screen.state == TIME_SETTING_MINUTES) {
        // Минуты мигают
        if (time_setting_screen.is_blinking) {
            char hours_part[3];
            char mins_secs[7] = ":__:__";
            snprintf(hours_part, sizeof(hours_part), "%02d", time_setting_screen.current_hour);
            ssd1306_display_text(oled, y_pos, (const char*)hours_part, 2, false);
            ssd1306_display_text(oled, y_pos, (const char*)mins_secs, 6, false);
        } else {
            ssd1306_display_text(oled, y_pos, (const char*)time_buffer, 8, false);
        }
    } else if (time_setting_screen.state == TIME_SETTING_SECONDS) {
        // Секунды мигают
        if (time_setting_screen.is_blinking) {
            char hours_mins[7];
            char secs_part[3] = "__";
            snprintf(hours_mins, sizeof(hours_mins), "%02d:%02d:",
                    time_setting_screen.current_hour,
                    time_setting_screen.current_minute);
            ssd1306_display_text(oled, y_pos, (const char*)hours_mins, 6, false);
            ssd1306_display_text(oled, y_pos, (const char*)secs_part, 2, false);
        } else {
            ssd1306_display_text(oled, y_pos, (const char*)time_buffer, 8, false);
        }
    } else {
        // Обычное отображение
        ssd1306_display_text(oled, y_pos, (const char*)time_buffer, 8, false);
    }

    // Подсказки (нижняя строка) – перезаписывает нижний оверлей
    ssd1306_display_text(oled, 6, (const char*)"A:next B:+ C:exit", 15, false);
    
    // Обновляем экран
    ssd1306_show_buffer(oled);
}

void screen_time_setting_handle_button(KharebeneyAgent* agent, char button) {
    if (time_setting_screen.state == TIME_SETTING_IDLE) {
        return;
    }

    switch (button) {
        case 'A':  // Переключение между полями или сохранение
            if (time_setting_screen.state == TIME_SETTING_SECONDS) {
                // Сохраняем время и выходим
                if (set_system_time(time_setting_screen.current_hour,
                                   time_setting_screen.current_minute,
                                   time_setting_screen.current_second)) {
                    screen_time_setting_exit(agent);
                }
            } else if (time_setting_screen.state >= TIME_SETTING_HOURS && time_setting_screen.state < TIME_SETTING_SECONDS) {
                // Переходим к следующему полю
                time_setting_screen.state = (time_setting_state_t)(time_setting_screen.state + 1);
            }
            break;

        case 'B':  // Увеличение значения
            switch (time_setting_screen.state) {
                case TIME_SETTING_HOURS:
                    time_setting_screen.current_hour = (time_setting_screen.current_hour + 1) % 24;
                    break;
                case TIME_SETTING_MINUTES:
                    time_setting_screen.current_minute = (time_setting_screen.current_minute + 1) % 60;
                    break;
                case TIME_SETTING_SECONDS:
                    time_setting_screen.current_second = (time_setting_screen.current_second + 1) % 60;
                    break;
                default:
                    break;
            }
            break;

        case 'C':  // Выход из режима настройки времени
            screen_time_setting_exit(agent);
            break;

        default:
            break;
    }
}

bool screen_time_setting_is_active(KharebeneyAgent* agent) {
    return time_setting_screen.state != TIME_SETTING_IDLE;
}

void screen_time_setting_enter(KharebeneyAgent* agent) {
    // Получаем текущее время
    const char* current_time = get_current_time_string();
    sscanf(current_time, "%d:%d:%d",
           &time_setting_screen.current_hour,
           &time_setting_screen.current_minute,
           &time_setting_screen.current_second);

    time_setting_screen.state = TIME_SETTING_NORMAL;
    time_setting_screen.is_blinking = false;
    unsigned long now = xTaskGetTickCount() * 10;
    time_setting_screen.last_blink_time = now;
    time_setting_screen.enter_time = now;
    time_setting_screen.last_second_update = now;  // Установим время последнего обновления
}

void screen_time_setting_exit(KharebeneyAgent* agent) {
    time_setting_screen.state = TIME_SETTING_IDLE;
    time_setting_screen.enter_time = 0;
}

bool screen_time_setting_needs_redraw() {
    bool result = time_setting_screen.needs_redraw;
    if (result) {
        time_setting_screen.needs_redraw = false;  // Сбрасываем флаг после проверки
    }
    return result;
}