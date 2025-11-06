#ifndef SCREEN_TIME_SETTING_H
#define SCREEN_TIME_SETTING_H

#include "ssd1306.h"
#include "../../core/kharebeney_agent.h"

// Состояния экрана настройки времени
typedef enum {
    TIME_SETTING_IDLE,        // Ожидание входа в режим
    TIME_SETTING_NORMAL,      // Штатный режим (время отображается нормально)
    TIME_SETTING_HOURS,       // Редактирование часов
    TIME_SETTING_MINUTES,     // Редактирование минут
    TIME_SETTING_SECONDS,     // Редактирование секунд
    TIME_SETTING_SAVE         // Сохранение и выход
} time_setting_state_t;

// Структура состояния экрана настройки времени
typedef struct {
    time_setting_state_t state;
    int current_hour;
    int current_minute;
    int current_second;
    bool is_blinking;
    unsigned long last_blink_time;
    unsigned long enter_time;  // Время входа в режим для таймаута
    unsigned long last_second_update;  // Последнее обновление секунд
    bool needs_redraw;  // Флаг необходимости перерисовки
} time_setting_screen_t;

/**
 * @brief Инициализация экрана настройки времени
 * @param agent Указатель на агента
 */
void screen_time_setting_init(KharebeneyAgent* agent);

/**
 * @brief Обновление состояния экрана настройки времени
 * @param agent Указатель на агента
 */
void screen_time_setting_update(KharebeneyAgent* agent);

/**
 * @brief Отрисовка экрана настройки времени
 * @param agent Указатель на агента
 * @param oled Указатель на дисплей
 */
void screen_time_setting_render(KharebeneyAgent* agent, SSD1306_t* oled);

/**
 * @brief Обработка нажатий кнопок для экрана настройки времени
 * @param agent Указатель на агента
 * @param button Кнопка (A, B, C)
 */
void screen_time_setting_handle_button(KharebeneyAgent* agent, char button);

/**
 * @brief Проверка, активен ли экран настройки времени
 * @param agent Указатель на агента
 * @return true если активен
 */
bool screen_time_setting_is_active(KharebeneyAgent* agent);

/**
 * @brief Вход в режим настройки времени
 * @param agent Указатель на агента
 */
void screen_time_setting_enter(KharebeneyAgent* agent);

/**
 * @brief Выход из режима настройки времени
 * @param agent Указатель на агента
 */
void screen_time_setting_exit(KharebeneyAgent* agent);

#endif // SCREEN_TIME_SETTING_H