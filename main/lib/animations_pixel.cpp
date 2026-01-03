#include "animations_pixel.h"
#include <math.h>
#include <stdlib.h>

// Инициализация анимации персонажа
void init_character_animation(CharacterAnimation* anim, float start_x, float start_y, float speed) {
    if (!anim) return;
    
    anim->x = start_x;
    anim->y = start_y;
    anim->target_x = start_x;
    anim->target_y = start_y;
    anim->speed = speed;
    anim->movement_timer = 0;
    anim->movement_duration = 100; // Пример продолжительности движения
}

// Обновление позиции анимации
void update_character_animation(CharacterAnimation* anim) {
    if (!anim) return;
    
    // Обновляем таймер движения
    anim->movement_timer++;
    
    // Если прошло достаточно времени, устанавливаем новую целевую позицию
    if (anim->movement_timer >= anim->movement_duration) {
        // Устанавливаем новую целевую позицию (в пределах экрана)
        anim->target_x = 20 + (rand() % (100 - 20)); // Случайная позиция по X от 20 до 100
        anim->target_y = 20 + (rand() % (40 - 20));  // Случайная позиция по Y от 20 до 40
        anim->movement_timer = 0;
    }
    
    // Плавное движение к целевой позиции
    if (anim->x < anim->target_x) {
        anim->x += anim->speed;
        if (anim->x > anim->target_x) anim->x = anim->target_x;
    } else if (anim->x > anim->target_x) {
        anim->x -= anim->speed;
        if (anim->x < anim->target_x) anim->x = anim->target_x;
    }
    
    if (anim->y < anim->target_y) {
        anim->y += anim->speed;
        if (anim->y > anim->target_y) anim->y = anim->target_y;
    } else if (anim->y > anim->target_y) {
        anim->y -= anim->speed;
        if (anim->y < anim->target_y) anim->y = anim->target_y;
    }
}

// Отображение спрайта с текущей позицией
void display_sprite_at_position(SSD1306_t* oled, const uint8_t* sprite_matrix, 
                                int sprite_width, int sprite_height, 
                                int pixel_size, int pos_x, int pos_y) {
    if (!oled || !sprite_matrix) return;

    int screen_width = 128;
    int screen_height = 64;

    for (int y = 0; y < sprite_height; y++) {
        for (int x = 0; x < sprite_width; x++) {
            if (sprite_matrix[y * sprite_width + x] == 1) {
                for (int py = 0; py < pixel_size; py++) {
                    for (int px = 0; px < pixel_size; px++) {
                        int target_x = pos_x + (x * pixel_size) + px;
                        int target_y = pos_y + (y * pixel_size) + py;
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

// Отображение спрайта с анимацией
void display_animated_sprite(SSD1306_t* oled, const uint8_t* sprite_matrix, 
                             int sprite_width, int sprite_height, 
                             int pixel_size, CharacterAnimation* anim) {
    if (!oled || !sprite_matrix || !anim) return;
    
    int pos_x = (int)anim->x;
    int pos_y = (int)anim->y;
    
    display_sprite_at_position(oled, sprite_matrix, sprite_width, sprite_height, 
                               pixel_size, pos_x, pos_y);
}