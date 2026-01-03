#ifndef UTILS_H
#define UTILS_H

#include "ssd1306.h"
#include <time.h>

// Функция для центрирования и отображения спрайта на экране
void display_centered_sprite(SSD1306_t* oled, const uint8_t* sprite_matrix, int sprite_width, int sprite_height, int pixel_size);

// Функция для центрирования и отображения текста на экране
void display_centered_text(SSD1306_t* oled, const char* text);

void clear_screen_center(SSD1306_t* oled);

// Отобразить спрайт в произвольной позиции
void display_sprite(SSD1306_t* oled, const uint8_t* sprite_matrix, int sprite_width, int sprite_height, int pixel_size, int start_x, int start_y);

// Очистить область, которая занимает спрайт (с учётом масштабирования)
void clear_sprite_region(SSD1306_t* oled, int start_x, int start_y, int pixel_size, int sprite_width, int sprite_height);

// Вспомогательные функции для работы со временем

/**
 * @brief Получить текущее время в формате ЧЧ:ММ:СС
 * @return Строка в формате "HH:MM:SS"
 */
const char* get_current_time_string();

/**
 * @brief Получить текущее время в Unix формате
 * @return time_t текущее время в секундах с 1970 года
 */
time_t get_current_time_unix();

/**
 * @brief Установить системное время
 * @param hour Часы (0-23)
 * @param minute Минуты (0-59)
 * @param second Секунды (0-59)
 * @return true если успешно, false при ошибке
 */
bool set_system_time(int hour, int minute, int second);

/**
 * @brief Конвертировать время в строку формата ЧЧ:ММ:СС
 * @param hour Часы
 * @param minute Минуты
 * @param second Секунды
 * @param buffer Буфер для результата (минимум 9 байт)
 */
void format_time_string(int hour, int minute, int second, char* buffer);

#endif // UTILS_H
