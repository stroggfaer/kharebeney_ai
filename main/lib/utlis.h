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

/**
 * @brief Эффект печатания текста с курсором и горизонтальным скроллингом
 * @param oled Указатель на структуру дисплея SSD1306_t
 * @param text Строка текста для отображения
 * @param page Номер страницы (0-7) для отображения текста
 * @param typing_speed_ms Задержка в миллисекундах между появлением символов
 * @param should_continue Функция-проверка для прерывания эффекта (возвращает true для продолжения), может быть nullptr
 *
 * Функция имитирует эффект печатной машинки: текст появляется посимвольно с курсором в конце.
 * При превышении ширины экрана (16 символов) происходит горизонтальный скроллинг влево,
 * чтобы курсор оставался видимым. Использует ssd1306_display_text_box1 для позиционирования
 * и минимизирует мерцание путем очистки только области текста.
 * Можно прервать, если should_continue != nullptr и возвращает false.
 */
void typewriter_effect_single(SSD1306_t* oled, const char* text, int page, int typing_speed_ms, bool (*should_continue)());

// Variant that draws the typing effect at an X offset (pixels) within the page.
void typewriter_effect_single_at(SSD1306_t* oled, const char* text, int page, int x_offset, int typing_speed_ms, bool (*should_continue)());

/**
 * @brief Очередь эффектов печатания текста с паузами между текстами
 * @param oled Указатель на структуру дисплея SSD1306_t
 * @param texts Массив строк для отображения
 * @param num_texts Количество строк в массиве
 * @param page Номер страницы (0-7) для отображения текста
 * @param inter_text_delay_ms Задержка в миллисекундах между текстами
 * @param typing_speed_ms Задержка в миллисекундах между появлением символов
 * @param should_continue Функция-проверка для прерывания эффекта (возвращает true для продолжения), может быть nullptr
 *
 * Функция последовательно отображает тексты из массива с эффектом печатания.
 * Между текстами пауза inter_text_delay_ms. Каждый текст можно прервать.
 */
void typewriter_effect_queue(SSD1306_t* oled, const char* texts[], int num_texts, int page, int inter_text_delay_ms, int typing_speed_ms, bool (*should_continue)());

// Variant that draws the queue at an X offset (pixels) within the page.
void typewriter_effect_queue_at(SSD1306_t* oled, const char* texts[], int num_texts, int page, int x_offset, int inter_text_delay_ms, int typing_speed_ms, bool (*should_continue)());

#endif // UTILS_H
