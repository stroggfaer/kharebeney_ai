#include "utlis.h"
#include "ssd1306.h"
#include <string.h>
#include <time.h>
#include <sys/time.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

// Функция для центрирования и отображения спрайта на экране
void display_centered_sprite(SSD1306_t* oled, const uint8_t* sprite_matrix, int sprite_width, int sprite_height, int pixel_size) {
    if (!oled || !sprite_matrix) return;

    int screen_width = 128;
    int screen_height = 64;
    int total_width = sprite_width * pixel_size;
    int total_height = sprite_height * pixel_size;
    int start_x = (screen_width - total_width) / 2;
    int start_y = (screen_height - total_height) / 2;

    for (int y = 0; y < sprite_height; y++) {
        for (int x = 0; x < sprite_width; x++) {
            if (sprite_matrix[y * sprite_width + x] == 1) {
                for (int py = 0; py < pixel_size; py++) {
                    for (int px = 0; px < pixel_size; px++) {
                        int target_x = start_x + (x * pixel_size) + px;
                        int target_y = start_y + (y * pixel_size) + py;
                        if (target_x >= 0 && target_x < screen_width && target_y >= 0 && target_y < screen_height) {
                            int page = target_y / 8;
                            int bit = target_y % 8;
                            oled->_page[page]._segs[target_x] |= (1 << bit);
                        }
                    }
                }
            }
        }
    }
}

// Функция для центрирования и отображения текста на экране
void display_centered_text(SSD1306_t* oled, const char* text) {
    if (!oled || !text) return;

    int screen_width = 128;  // ширина экрана SSD1306
    int text_len = strlen(text);
    int x = (screen_width - (text_len * 8)) / 2; // 8 - ширина символа в шрифте 8x8
    int y = 3; // строка 3 - центр экрана
    // Используем ssd1306_display_text_box1 для отображения текста с заданной позицией X
    ssd1306_display_text_box1(oled, y, x, text, text_len, text_len, true, 0);
}

// Очистка экран центр
void clear_screen_center(SSD1306_t* oled) {
    // очищаем всё, кроме верхнего и нижнего меню (верх: page 0, низ: page 6)
    for (int page = 1; page <= 5; page++) {
        memset(oled->_page[page]._segs, 0, 128);
    }
} 

// Вспомогательные функции для работы со временем

const char* get_current_time_string() {
    static char time_buffer[9]; // HH:MM:SS + null terminator
    time_t now = time(NULL);
    struct tm* timeinfo = localtime(&now);

    if (timeinfo) {
        strftime(time_buffer, sizeof(time_buffer), "%H:%M:%S", timeinfo);
    } else {
        strcpy(time_buffer, "00:00:00");
    }

    return time_buffer;
}

time_t get_current_time_unix() {
    return time(NULL);
}

bool set_system_time(int hour, int minute, int second) {
    if (hour < 0 || hour > 23 || minute < 0 || minute > 59 || second < 0 || second > 59) {
        return false;
    }

    struct tm timeinfo = {};
    time_t now = time(NULL);

    // Получаем текущую дату, но обновляем время
    if (localtime_r(&now, &timeinfo) == NULL) {
        return false;
    }

    timeinfo.tm_hour = hour;
    timeinfo.tm_min = minute;
    timeinfo.tm_sec = second;

    time_t new_time = mktime(&timeinfo);
    if (new_time == -1) {
        return false;
    }

    struct timeval tv = {new_time, 0};
    return settimeofday(&tv, NULL) == 0;
}

void format_time_string(int hour, int minute, int second, char* buffer) {
    if (!buffer) return;

    snprintf(buffer, 9, "%02d:%02d:%02d", hour, minute, second);
}

// Отобразить спрайт в указанной позиции (start_x, start_y) с масштабированием в pixel_size
void display_sprite(SSD1306_t* oled, const uint8_t* sprite_matrix, int sprite_width, int sprite_height, int pixel_size, int start_x, int start_y) {
    if (!oled || !sprite_matrix) return;

    int screen_width = 128;
    int screen_height = 64;

    for (int y = 0; y < sprite_height; y++) {
        for (int x = 0; x < sprite_width; x++) {
            if (sprite_matrix[y * sprite_width + x] == 1) {
                for (int py = 0; py < pixel_size; py++) {
                    for (int px = 0; px < pixel_size; px++) {
                        int target_x = start_x + (x * pixel_size) + px;
                        int target_y = start_y + (y * pixel_size) + py;
                        if (target_x >= 0 && target_x < screen_width && target_y >= 0 && target_y < screen_height) {
                            int page = target_y / 8;
                            int bit = target_y % 8;
                            oled->_page[page]._segs[target_x] |= (1 << bit);
                        }
                    }
                }
            }
        }
    }
}

// Очистить прямоугольную область, занимаемую спрайтом (используется при переходе между экранами)
void clear_sprite_region(SSD1306_t* oled, int start_x, int start_y, int pixel_size, int sprite_width, int sprite_height) {
    if (!oled) return;

    int total_width = sprite_width * pixel_size;
    int total_height = sprite_height * pixel_size;
    int screen_width = 128;
    int screen_height = 64;

    int x0 = start_x < 0 ? 0 : start_x;
    int x1 = start_x + total_width - 1;
    if (x1 >= screen_width) x1 = screen_width - 1;
    int y0 = start_y < 0 ? 0 : start_y;
    int y1 = start_y + total_height - 1;
    if (y1 >= screen_height) y1 = screen_height - 1;

    int page0 = y0 / 8;
    int page1 = y1 / 8;

    for (int page = page0; page <= page1; page++) {
        for (int x = x0; x <= x1; x++) {
            oled->_page[page]._segs[x] = 0;
        }
    }
}

// Эффект печатания текста с курсором и горизонтальным скроллингом
void typewriter_effect_single_at(SSD1306_t* oled, const char* text, int page, int x_offset, int typing_speed_ms, bool (*should_continue)()) {
    if (!oled || !text) return;

    int len = strlen(text);
    int max_chars_on_screen = 16; // Предполагаем шрифт 8x8, экран 128px / 8 = 16 символов
    int text_y = page * 8; // Верхняя позиция текста

    // Очищаем область текста один раз в начале (только нужный диапазон по X)
    int initial_clear_width = 128 - x_offset;
    if (initial_clear_width > 0) {
        int x0 = x_offset;
        int x1 = 127;
        for (int p = page; p <= page; p++) {
            for (int x = x0; x <= x1; x++) {
                oled->_page[p]._segs[x] = 0;
            }
        }
    }

    for (int i = 0; i < len; i++) {
        if (should_continue && !should_continue()) break; // Прерываем, если нужно

        // Определяем, сколько символов показать и с какого индекса начать
        int display_len = (i + 1 > max_chars_on_screen) ? max_chars_on_screen : i + 1;
        int start_index = (i + 1 > max_chars_on_screen) ? i + 1 - max_chars_on_screen : 0;

        // Копируем подстроку для отображения
        char display_buffer[max_chars_on_screen + 1];
        strncpy(display_buffer, text + start_index, display_len);
        display_buffer[display_len] = '\0';

        // Очищаем область текста перед выводом нового (только область под текст и курсор)
        int text_width = display_len * 8;
        int clear_x0 = x_offset;
        int clear_x1 = x_offset + text_width + 8;
        if (clear_x1 > 127) clear_x1 = 127;
        for (int p = page; p <= page; p++) {
            for (int x = clear_x0; x <= clear_x1; x++) {
                oled->_page[p]._segs[x] = 0;
            }
        }

        // Отображаем текст с помощью ssd1306_display_text_box1
        ssd1306_display_text_box1(oled, page, x_offset, display_buffer, display_len, display_len, false, 0);

        // Добавляем курсор: вертикальная линия в конце текста
        int cursor_x = x_offset + display_len * 8;
        int cursor_y_end = text_y + 7;

        for (int y = text_y; y <= cursor_y_end; y++) {
            int page_idx = y / 8;
            int bit = y % 8;
            if (cursor_x < 128) {
                oled->_page[page_idx]._segs[cursor_x] |= (1 << bit);
            }
        }

        // Обновляем экран
        ssd1306_show_buffer(oled);

        // Задержка
        vTaskDelay(pdMS_TO_TICKS(typing_speed_ms));
    }
}

// Backwards compatible wrapper
void typewriter_effect_single(SSD1306_t* oled, const char* text, int page, int typing_speed_ms, bool (*should_continue)()) {
    typewriter_effect_single_at(oled, text, page, 0, typing_speed_ms, should_continue);
}

// Очередь эффектов печатания текста с паузами между текстами
void typewriter_effect_queue_at(SSD1306_t* oled, const char* texts[], int num_texts, int page, int x_offset, int inter_text_delay_ms, int typing_speed_ms, bool (*should_continue)()) {
    if (!oled || !texts || num_texts <= 0) return;

    for (int t = 0; t < num_texts; t++) {
        if (should_continue && !should_continue()) break; // Прерываем очередь

        // Очищаем центр экрана перед новым текстом, чтобы не трогать верх/низ меню
        clear_screen_center(oled);

        // Печатаем текущий текст в указанной позиции
        typewriter_effect_single_at(oled, texts[t], page, x_offset, typing_speed_ms, should_continue);

        // Задержка перед следующим текстом
        if (t < num_texts - 1) {
            vTaskDelay(pdMS_TO_TICKS(inter_text_delay_ms));
            if (should_continue && !should_continue()) break;
        }
    }
}

// Backwards compatible wrapper: draw at x=0
void typewriter_effect_queue(SSD1306_t* oled, const char* texts[], int num_texts, int page, int inter_text_delay_ms, int typing_speed_ms, bool (*should_continue)()) {
    typewriter_effect_queue_at(oled, texts, num_texts, page, 0, inter_text_delay_ms, typing_speed_ms, should_continue);
}