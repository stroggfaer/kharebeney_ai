#include "screen_main.h"
#include "../../characters/pico/render_pico.h"
#include "../core/kharebeney_agent.h"
#include "ssd1306.h"
#include "../display.h"
#include "../lib/utlis.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "../lib/typewriter_manager.h"
#include "../lib/dictionary_text.h"
#include "../core/simple_logger.h"

extern KharebeneyAgent* agent;

// Track message changes for typewriter
static const char* last_msg = nullptr;
// Track last emotion to avoid log spam
static const char* last_emotion = nullptr;
static float last_emotion_intensity = -1.0f; 

void draw_screen_main(SSD1306_t* oled) {
    clear_screen_center(oled);

    // Use central wrapper for characters
    draw_character_on_main_screen(oled);

    // Compute the message based on emotion and states
    const char* msg = nullptr;
    if (agent) {
        const InternalStates* states = agent->get_internal_states();
        const Emotion* em = agent->get_emotional_state();
        const char* ename = em ? em->name.c_str() : "neutral";

        // Debug log: log emotion and key states when emotion or intensity changes
        if (em) {
            float diff = em->intensity - last_emotion_intensity;
            if (!last_emotion || strcmp(ename, last_emotion) != 0 || diff > 0.01f || diff < -0.01f) {
                LOG_DEBUG("Screen emotion update: emotion=%s, intensity=%.2f, hunger=%.2f, energy=%.2f, happiness=%.2f, health=%.2f, social=%.2f, curiosity=%.2f",
                          ename, em->intensity, states->hunger, states->energy, states->happiness, states->health, states->social, states->curiosity);
                last_emotion = ename;
                last_emotion_intensity = em->intensity;
            }
        }

        // Priority 1: Critical needs (most urgent)
        if (states->dirty) {
            msg = dict_get("need_clean"); // "Please clean"
        } else if (states->hunger < 0.2f) {
            // Hunger инвертирована: 1.0 = не голоден, 0.0 = голодный
            msg = dict_get("need_feed"); // "Feed me"
        } else if (states->health < 0.3f) {
            msg = dict_get("need_heal"); // "I'm sick"
        } else if (states->energy < 0.2f) {
            msg = dict_get("need_rest"); // "I'm tired"
        } else if (states->happiness < 0.3f || states->social < 0.3f) {
            msg = dict_get("need_socialize"); // "Play with me!"
        } 
        // Priority 2: Emotion-based messages (dynamic)
        else if (em && em->intensity > 0.2f) {
            msg = dict_emotion_message(ename);
        } 
        // Priority 3: Wellbeing-based fallback
        else {
            // Calculate wellbeing for status message
            float wellbeing = 0.0f;
            wellbeing += states->happiness * 0.25f;
            wellbeing += states->health * 0.25f;
            wellbeing += states->energy * 0.20f;
            wellbeing += states->hunger * 0.15f;  // Hunger уже в правильной шкале (1.0 = хорошо)
            wellbeing += states->social * 0.10f;
            wellbeing += states->curiosity * 0.05f;
            
            msg = dict_status_from_wellbeing(wellbeing);
        }
    }

    // Start typewriter if there's a new message (appearance)
    // Only update if message changed to avoid flickering
    if (msg != last_msg) {
        last_msg = msg;
        if (msg) {
            int text_length = strlen(msg);
            int box_width = 16; // Максимальная ширина в символах для экрана 128px / 8px per char = 16
            ssd1306_display_text_box1(oled, 6, 0, msg, box_width, text_length, false, 50); // Задержка 50мс между шагами скроллинга
        }
    }
}