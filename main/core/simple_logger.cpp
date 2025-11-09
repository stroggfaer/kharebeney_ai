#include "simple_logger.h"
#include <stdarg.h>
#include <string.h>
#include <time.h>
#include <stdio.h>

// Включаем esp_log.h если проект использует ESP-IDF
#ifdef ESP_PLATFORM
#include "esp_log.h"
#endif

// Глобальная переменная для хранения текущего уровня логирования
static log_level_t current_log_level = LOG_LEVEL_INFO;

#ifndef ESP_PLATFORM
// Массив строк с названиями уровней логирования
static const char* log_level_names[] = {
    "DEBUG",
    "INFO",
    "WARN",
    "ERROR"
};
#endif

#ifdef ESP_PLATFORM
// Соответствие уровней логирования ESP-IDF
static const esp_log_level_t esp_log_levels[] = {
    ESP_LOG_DEBUG,
    ESP_LOG_INFO,
    ESP_LOG_WARN,
    ESP_LOG_ERROR
};

// Тег для ESP-IDF логирования
static const char* LOGGER_TAG = "LOGGER";
#endif

void simple_logger_init(log_level_t level) {
    current_log_level = level;
#ifdef ESP_PLATFORM
    // Устанавливаем уровень логирования для ESP-IDF
    esp_log_level_set(LOGGER_TAG, esp_log_levels[level]);
#endif
}

void simple_logger_set_level(log_level_t level) {
    current_log_level = level;
#ifdef ESP_PLATFORM
    esp_log_level_set(LOGGER_TAG, esp_log_levels[level]);
#endif
}

void simple_log(log_level_t level, const char* format, ...) {
    // Проверяем, нужно ли логировать на данном уровне
    if (level < current_log_level) {
        return;
    }

    // Временные метки
    time_t rawtime;
    struct tm *timeinfo;
    char time_buffer[20];
    
    time(&rawtime);
    timeinfo = localtime(&rawtime);
    strftime(time_buffer, sizeof(time_buffer), "%H:%M:%S", timeinfo);

#ifdef ESP_PLATFORM
    // Используем ESP-IDF логирование для вывода в UART
    va_list args;
    va_start(args, format);
    
    // Создаем буфер для форматированной строки
    char log_buffer[256];
    int len = snprintf(log_buffer, sizeof(log_buffer), "[%s] ", time_buffer);
    vsnprintf(log_buffer + len, sizeof(log_buffer) - len, format, args);
    
    switch (level) {
        case LOG_LEVEL_DEBUG:
            ESP_LOGD(LOGGER_TAG, "%s", log_buffer);
            break;
        case LOG_LEVEL_INFO:
            ESP_LOGI(LOGGER_TAG, "%s", log_buffer);
            break;
        case LOG_LEVEL_WARN:
            ESP_LOGW(LOGGER_TAG, "%s", log_buffer);
            break;
        case LOG_LEVEL_ERROR:
            ESP_LOGE(LOGGER_TAG, "%s", log_buffer);
            break;
        default:
            ESP_LOGI(LOGGER_TAG, "%s", log_buffer);
            break;
    }
    
    va_end(args);
#else
    // Выводим уровень логирования и время
    printf("[%s %s] ", time_buffer, log_level_names[level]);

    // Обработка аргументов формата
    va_list args;
    va_start(args, format);
    vprintf(format, args);
    va_end(args);

    // Перевод строки
    printf("\n");
    fflush(stdout);
#endif
}