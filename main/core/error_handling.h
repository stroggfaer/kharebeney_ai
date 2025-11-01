#ifndef ERROR_HANDLING_H
#define ERROR_HANDLING_H

#include <stdint.h>
#include <stdio.h>

// Коды ошибок
typedef enum {
    KHAREBENEY_SUCCESS = 0,
    KHAREBENEY_ERROR_INVALID_BUFFER = -1,
    KHAREBENEY_ERROR_INSUFFICIENT_BUFFER = -2,
    KHAREBENEY_ERROR_SERIALIZATION_FAILED = -3,
    KHAREBENEY_ERROR_DESERIALIZATION_FAILED = -4,
    KHAREBENEY_ERROR_INVALID_DATA = -5,
    KHAREBENEY_ERROR_FILE_IO = -6,
    KHAREBENEY_ERROR_MEMORY_ALLOCATION = -7,
    KHAREBENEY_ERROR_NULL_POINTER = -8,
    KHAREBENEY_ERROR_BUFFER_OVERFLOW = -9,
    KHAREBENEY_ERROR_BUFFER_UNDERFLOW = -10,
    KHAREBENEY_ERROR_INVALID_STATE = -11
} KharebeneyErrorCode;

// Макрос для проверки ошибок
#define CHECK_ERROR(condition, error_code, message) \
    do { \
        if (condition) { \
            printf("Error: %s (%s:%d)\n", message, __FILE__, __LINE__); \
            return error_code; \
        } \
    } while(0)

#define CHECK_WARNING(condition, message) \
    do { \
        if (condition) { \
            printf("Warning: %s (%s:%d)\n", message, __FILE__, __LINE__); \
        } \
    } while(0)

// Функция для получения описания ошибки
inline const char* get_error_message(KharebeneyErrorCode code) {
    switch (code) {
        case KHAREBENEY_SUCCESS: return "Success";
        case KHAREBENEY_ERROR_INVALID_BUFFER: return "Invalid buffer";
        case KHAREBENEY_ERROR_INSUFFICIENT_BUFFER: return "Insufficient buffer";
        case KHAREBENEY_ERROR_SERIALIZATION_FAILED: return "Serialization failed";
        case KHAREBENEY_ERROR_DESERIALIZATION_FAILED: return "Deserialization failed";
        case KHAREBENEY_ERROR_INVALID_DATA: return "Invalid data";
        case KHAREBENEY_ERROR_FILE_IO: return "File I/O error";
        case KHAREBENEY_ERROR_MEMORY_ALLOCATION: return "Memory allocation error";
        case KHAREBENEY_ERROR_NULL_POINTER: return "Null pointer";
        case KHAREBENEY_ERROR_BUFFER_OVERFLOW: return "Buffer overflow";
        case KHAREBENEY_ERROR_BUFFER_UNDERFLOW: return "Buffer underflow";
        case KHAREBENEY_ERROR_INVALID_STATE: return "Invalid state";
        default: return "Unknown error";
    }
}

// Валидация числовых значений
inline bool validate_float_range(float value, float min, float max) {
    return (value >= min && value <= max && value == value); // Проверка на NaN
}

inline bool validate_uint32_range(uint32_t value, uint32_t max) {
    return (value <= max);
}

// Макрос для логгирования ошибки
#define LOG_KHAREBENEY_ERROR(code, message) \
    do { \
        printf("Error: %s (%s:%d) - %s\n", get_error_message(code), __FILE__, __LINE__, message); \
    } while(0)

#endif // ERROR_HANDLING_H