#ifndef ANIMATIONS_PIXEL_H
#define ANIMATIONS_PIXEL_H

#include "ssd1306.h"
#include <stdint.h>

// Структура для хранения состояния анимации персонажа
typedef struct {
    float x;          // Текущая позиция X
    float y;          // Текущая позиция Y
    float target_x;   // Целевая позиция X
    float target_y;   // Целевая позиция Y
    float speed;      // Скорость движения
    int movement_timer; // Таймер для обновления целевой позиции
    int movement_duration; // Продолжительность движения до новой цели
} CharacterAnimation;

// Инициализация анимации персонажа
void init_character_animation(CharacterAnimation* anim, float start_x, float start_y, float speed);

// Обновление позиции анимации
void update_character_animation(CharacterAnimation* anim);

// Отображение спрайта с текущей позицией
void display_sprite_at_position(SSD1306_t* oled, const uint8_t* sprite_matrix, 
                                int sprite_width, int sprite_height, 
                                int pixel_size, int pos_x, int pos_y);

// Отображение спрайта с анимацией
void display_animated_sprite(SSD1306_t* oled, const uint8_t* sprite_matrix, 
                             int sprite_width, int sprite_height, 
                             int pixel_size, CharacterAnimation* anim);

#endif // ANIMATIONS_PIXEL_H