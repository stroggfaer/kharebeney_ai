#pragma once

#include <stdio.h>

#ifdef __cplusplus
extern "C" {
#endif

// Уровни логирования
typedef enum {
    LOG_LEVEL_DEBUG = 0,
    LOG_LEVEL_INFO,
    LOG_LEVEL_WARN,
    LOG_LEVEL_ERROR
} log_level_t;

// Макросы для логирования
#define LOG_DEBUG(format, ...) simple_log(LOG_LEVEL_DEBUG, "[%s:%d] " format, __FILE__, __LINE__, ##__VA_ARGS__)
#define LOG_INFO(format, ...)  simple_log(LOG_LEVEL_INFO, format, ##__VA_ARGS__)
#define LOG_WARN(format, ...)  simple_log(LOG_LEVEL_WARN, format, ##__VA_ARGS__)
#define LOG_ERROR(format, ...) simple_log(LOG_LEVEL_ERROR, format, ##__VA_ARGS__)

/**
 * @brief Инициализация системы логирования
 * @param[in] level Уровень логирования
 */
void simple_logger_init(log_level_t level);

/**
 * @brief Функция логирования
 * @param[in] level Уровень логирования
 * @param[in] format Формат строки лога
 * @param[in] ... Аргументы формата
 */
void simple_log(log_level_t level, const char* format, ...);

/**
 * @brief Установка уровня логирования
 * @param[in] level Уровень логирования
 */
void simple_logger_set_level(log_level_t level);

#ifdef __cplusplus
}
#endif