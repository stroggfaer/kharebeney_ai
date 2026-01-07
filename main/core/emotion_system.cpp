#include "emotion_system.h"
#include <esp_timer.h>
#include <algorithm>
#include <cstring>
#include "simple_logger.h"

const char* EmotionSystem::TAG = "EmotionSystem";

EmotionSystem::EmotionSystem() :
    last_update_time(esp_timer_get_time() / 1000),
    decay_rate(EMOTION_DECAY_RATE),
    max_active_emotions(MAX_ACTIVE_EMOTIONS)
{
    // Инициализируем пул памяти для EmotionSystem
    EmotionSystemPool::init();
    
    // Инициализация эмоций - добавляем "neutral" как основную
    emotions = {
        {EmotionPooledString("neutral"), 0.7f, 1.0f},    // Нейтральное состояние (базовое)
        {EmotionPooledString("joy"), 0.2f, 1.2f},
        {EmotionPooledString("apathy"), 0.0f, 0.8f},
        {EmotionPooledString("discontent"), 0.0f, 0.9f},
        {EmotionPooledString("capricious"), 0.0f, 1.1f},
        {EmotionPooledString("anger"), 0.0f, 1.3f},
        {EmotionPooledString("satisfaction"), 0.0f, 1.1f},
        {EmotionPooledString("curiosity"), 0.1f, 1.4f},
        {EmotionPooledString("fear"), 0.0f, 0.7f},
        {EmotionPooledString("excitement"), 0.0f, 1.3f},
        {EmotionPooledString("calm"), 0.1f, 1.0f},
        {EmotionPooledString("loneliness"), 0.0f, 0.9f},
        {EmotionPooledString("love"), 0.0f, 1.2f},
        // Эмоции для критических состояний
        {EmotionPooledString("hunger_stress"), 0.0f, 1.5f},
        {EmotionPooledString("tired"), 0.0f, 1.2f},
        {EmotionPooledString("sick"), 0.0f, 1.4f},
        {EmotionPooledString("sad"), 0.0f, 1.2f}
    };

    LOG_INFO("EmotionSystem initialized with neutral state");
}

void EmotionSystem::calculate_emotion_from_states(const InternalStates* states) {
    if (!states) return;
    
    // Рассчитываем общее благополучие персонажа
    float wellbeing = 0.0f;
    wellbeing += states->happiness * 0.25f;      // Счастье - 25%
    wellbeing += states->health * 0.25f;          // Здоровье - 25%
    wellbeing += states->energy * 0.20f;          // Энергия - 20%
    wellbeing += (1.0f - states->hunger) * 0.15f; // Сытость (1-hunger) - 15%
    wellbeing += states->social * 0.10f;          // Социальность - 10%
    wellbeing += states->curiosity * 0.05f;       // Любопытство - 5%
    
    // Общее состояние в диапазоне [0, 1]
    
    // Находим эмоции
    float neutral_intensity = 0.0f;
    float joy_intensity = 0.0f;
    float sadness_intensity = 0.0f;
    float fear_intensity = 0.0f;
    float anger_intensity = 0.0f;
    float curiosity_intensity = 0.0f;
    float fatigue_intensity = 0.0f;
    float hunger_stress_intensity = 0.0f;
    
    // Базовое настроение от благополучия
    if (wellbeing >= 0.7f) {
        joy_intensity = (wellbeing - 0.7f) / 0.3f * 0.5f + 0.2f;
        neutral_intensity = 0.3f;
    } else if (wellbeing >= 0.4f) {
        neutral_intensity = 0.5f;
        joy_intensity = wellbeing * 0.3f;
    } else {
        neutral_intensity = 0.2f;
        sadness_intensity = (0.4f - wellbeing) / 0.4f * 0.5f;
    }
    
    // Корректировка от конкретных состояний
    // Голод
    if (states->hunger > 0.7f) {
        hunger_stress_intensity = (states->hunger - 0.7f) / 0.3f * 0.6f;
        sadness_intensity += 0.2f;
        neutral_intensity = std::max(0.0f, neutral_intensity - 0.3f);
    }
    
    // Низкая энергия
    if (states->energy < 0.3f) {
        fatigue_intensity = (0.3f - states->energy) / 0.3f * 0.5f;
        sadness_intensity += 0.1f;
        neutral_intensity = std::max(0.0f, neutral_intensity - 0.2f);
    }
    
    // Низкое здоровье
    if (states->health < 0.4f) {
        fear_intensity = (0.4f - states->health) / 0.4f * 0.4f;
        sadness_intensity += 0.2f;
        neutral_intensity = std::max(0.0f, neutral_intensity - 0.2f);
    }
    
    // Низкое счастье
    if (states->happiness < 0.3f) {
        sadness_intensity = (0.3f - states->happiness) / 0.3f * 0.6f;
        neutral_intensity = std::max(0.0f, neutral_intensity - 0.3f);
    }
    
    // Низкая социальность
    if (states->social < 0.2f) {
        fear_intensity += 0.2f;
    }
    
    // Высокое любопытство
    if (states->curiosity > 0.7f) {
        curiosity_intensity = (states->curiosity - 0.7f) / 0.3f * 0.4f;
    }
    
    // Высокая энергия + высокое любопытство = возбуждение
    if (states->energy > 0.7f && states->curiosity > 0.6f) {
        // Возбуждение уже учтено в curiosity
    }
    
    // Грязь вызывает недовольство
    if (states->dirty) {
        anger_intensity = 0.3f;
        sadness_intensity += 0.1f;
    }
    
    // Ограничиваем интенсивности
    neutral_intensity = std::max(0.0f, std::min(1.0f, neutral_intensity));
    joy_intensity = std::max(0.0f, std::min(1.0f, joy_intensity));
    sadness_intensity = std::max(0.0f, std::min(1.0f, sadness_intensity));
    fear_intensity = std::max(0.0f, std::min(1.0f, fear_intensity));
    anger_intensity = std::max(0.0f, std::min(1.0f, anger_intensity));
    curiosity_intensity = std::max(0.0f, std::min(1.0f, curiosity_intensity));
    fatigue_intensity = std::max(0.0f, std::min(1.0f, fatigue_intensity));
    hunger_stress_intensity = std::max(0.0f, std::min(1.0f, hunger_stress_intensity));
    
    // Применяем рассчитанные интенсивности
    for (auto& emotion : emotions) {
        if (strcmp(emotion.name.c_str(), "neutral") == 0) {
            emotion.intensity = neutral_intensity;
        } else if (strcmp(emotion.name.c_str(), "joy") == 0) {
            emotion.intensity = joy_intensity;
        } else if (strcmp(emotion.name.c_str(), "loneliness") == 0) {
            emotion.intensity = sadness_intensity;
        } else if (strcmp(emotion.name.c_str(), "fear") == 0) {
            emotion.intensity = fear_intensity;
        } else if (strcmp(emotion.name.c_str(), "anger") == 0) {
            emotion.intensity = anger_intensity;
        } else if (strcmp(emotion.name.c_str(), "curiosity") == 0) {
            emotion.intensity = curiosity_intensity;
        } else if (strcmp(emotion.name.c_str(), "tired") == 0) {
            emotion.intensity = fatigue_intensity;
        } else if (strcmp(emotion.name.c_str(), "hunger_stress") == 0) {
            emotion.intensity = hunger_stress_intensity;
        } else {
            // Другие эмоции затухают при авторасчёте
            emotion.intensity *= 0.95f;
        }
    }
    
    normalize_emotions();
    
    LOG_DEBUG("Emotions calculated from states: wellbeing=%.2f, neutral=%.2f, joy=%.2f, sadness=%.2f",
              wellbeing, neutral_intensity, joy_intensity, sadness_intensity);
}

void EmotionSystem::update() {
    uint32_t current_time = esp_timer_get_time() / 1000;
    uint32_t time_delta = current_time - last_update_time;

    if (time_delta > 0) {
        LOG_DEBUG("Updating emotions, time delta=%u ms", time_delta);
        
        // Затухание эмоций (кроме neutral который поддерживается состояниями)
        for (auto& emotion : emotions) {
            // neutral не затухает - он поддерживается состояниями
            if (strcmp(emotion.name.c_str(), "neutral") != 0 && emotion.intensity > 0) {
                float old_intensity = emotion.intensity;
                emotion.intensity = std::max(0.0f, emotion.intensity - decay_rate * time_delta / 1000.0f);
                if (old_intensity > 0 && emotion.intensity == 0) {
                    LOG_DEBUG("Emotion %s decayed to zero", emotion.name.c_str());
                }
            }
        }

        normalize_emotions();
        last_update_time = current_time;
        
        LOG_DEBUG("Emotions updated successfully");
    }
}

void EmotionSystem::update_with_states(const InternalStates* states) {
    // Сначала рассчитываем эмоции из состояний
    calculate_emotion_from_states(states);
    
    // Затем обновляем затухание в обычном режиме
    update();
}

void EmotionSystem::trigger_emotion(const char* emotion_name, float intensity) {
    intensity = std::max(0.0f, std::min(1.0f, intensity));

    for (auto& emotion : emotions) {
        if (strcmp(emotion.name.c_str(), emotion_name) == 0) {
            emotion.intensity = intensity;
            LOG_DEBUG("Emotion triggered: emotion=%s, intensity=%.2f", emotion_name, intensity);
        } else {
            // Уменьшаем интенсивность других эмоций, чтобы обеспечить переключение
            // Но не обнуляем полностью, чтобы сохранить возможность смешивания эмоций
            if (emotion.intensity > 0.1f) {
                emotion.intensity *= 0.7f; // Уменьшаем интенсивность других эмоций
            }
        }
    }

    normalize_emotions();
}

const Emotion* EmotionSystem::get_current_emotion() const {
    if (emotions.empty()) return nullptr;

    // Находим эмоцию с максимальной интенсивностью
    auto max_emotion = std::max_element(emotions.begin(), emotions.end(),
        [](const Emotion& a, const Emotion& b) {
            return a.intensity < b.intensity;
        });

    return &(*max_emotion);
}

const char* EmotionSystem::get_emotional_description() const {
    const Emotion* current = get_current_emotion();
    if (!current) return "Neutral state";

    static char buffer[128];
    const char* descriptions[] = {
        "Calm and neutral",
        "Joyful and happy",
        "Apathetic and indifferent",
        "Discontent and upset",
        "Capricious and unpredictable",
        "Angry and irritated",
        "Satisfied and content",
        "Curious and interested",
        "Fearful and anxious",
        "Excited and energetic",
        "Calm and relaxed",
        "Lonely and sad",
        "Loving and tender",
        "Hungry and stressed",
        "Tired and exhausted",
        "Sick and unwell",
        "Sad and depressed"
    };

    const char* emotion_names[] = {
        "neutral", "joy", "apathy", "discontent", "capricious", "anger",
        "satisfaction", "curiosity", "fear", "excitement", "calm",
        "loneliness", "love", "hunger_stress", "tired", "sick", "sad"
    };

    for (size_t i = 0; i < sizeof(emotion_names)/sizeof(emotion_names[0]); ++i) {
        if (strcmp(current->name.c_str(), emotion_names[i]) == 0) {
            snprintf(buffer, sizeof(buffer), "%s (intensity: %.2f)",
                    descriptions[i], current->intensity);
            return buffer;
        }
    }

    return "Unknown emotional state";
}

float EmotionSystem::get_emotional_weight(const char* emotion_name) const {
    for (const auto& emotion : emotions) {
        if (strcmp(emotion.name.c_str(), emotion_name) == 0) {
            return emotion.weight;
        }
    }
    return 1.0f;
}

void EmotionSystem::normalize_emotions() {
    // Ограничиваем количество активных эмоций
    std::vector<std::pair<std::string, float>> active_emotions;

    for (const auto& emotion : emotions) {
        if (emotion.intensity > 0.1f) {
            active_emotions.emplace_back(std::string(emotion.name.c_str()), emotion.intensity);
        }
    }

    // Сортируем по интенсивности
    std::sort(active_emotions.begin(), active_emotions.end(),
        [](const auto& a, const auto& b) { return a.second > b.second; });

    // Оставляем только самые сильные эмоции
    if (active_emotions.size() > max_active_emotions) {
        for (size_t i = max_active_emotions; i < active_emotions.size(); ++i) {
            for (auto& emotion : emotions) {
                if (strcmp(emotion.name.c_str(), active_emotions[i].first.c_str()) == 0) {
                    emotion.intensity = 0.0f;
                    break;
                }
            }
        }
    }

    // Нормализуем интенсивность
    float max_intensity = 0.0f;
    for (const auto& emotion : emotions) {
        max_intensity = std::max(max_intensity, emotion.intensity);
    }

    if (max_intensity > 1.0f) {
        for (auto& emotion : emotions) {
            emotion.intensity /= max_intensity;
        }
    }
}

size_t EmotionSystem::serialize(uint8_t* buffer, size_t buffer_size) const {
    size_t required_size = emotions.size() * (20 + sizeof(float) * 2); // name + intensity + weight

    if (!buffer) {
        LOG_KHAREBENEY_ERROR(KHAREBENEY_ERROR_NULL_POINTER, "EmotionSystem serialize - null buffer");
        return 0;
    }

    if (buffer_size < required_size) {
        LOG_KHAREBENEY_ERROR(KHAREBENEY_ERROR_INSUFFICIENT_BUFFER, "EmotionSystem serialize - insufficient buffer size");
        return 0;
    }

    uint8_t* ptr = buffer;

    for (const auto& emotion : emotions) {
        uint8_t name_len = std::min((size_t)19, emotion.name.get_length());
        if (ptr + sizeof(uint8_t) + name_len + sizeof(float) * 2 > buffer + buffer_size) {
            LOG_KHAREBENEY_ERROR(KHAREBENEY_ERROR_BUFFER_OVERFLOW, "EmotionSystem serialize - buffer overflow during serialization");
            return 0;
        }
        
        memcpy(ptr, &name_len, sizeof(uint8_t));
        ptr += sizeof(uint8_t);
        
        memcpy(ptr, emotion.name.c_str(), name_len);
        ptr += name_len;
        
        memcpy(ptr, &emotion.intensity, sizeof(float));
        ptr += sizeof(float);
        
        memcpy(ptr, &emotion.weight, sizeof(float));
        ptr += sizeof(float);
    }

    return ptr - buffer;
}

bool EmotionSystem::deserialize(const uint8_t* buffer, size_t buffer_size) {
    if (!buffer) {
        LOG_KHAREBENEY_ERROR(KHAREBENEY_ERROR_NULL_POINTER, "EmotionSystem deserialize - null buffer");
        return false;
    }
    
    if (buffer_size < emotions.size() * (1 + sizeof(float) * 2)) {
        LOG_KHAREBENEY_ERROR(KHAREBENEY_ERROR_INSUFFICIENT_BUFFER, "EmotionSystem deserialize - insufficient buffer size");
        return false;
    }

    const uint8_t* ptr = buffer;

    for (auto& emotion : emotions) {
        if (ptr + sizeof(uint8_t) > buffer + buffer_size) {
            LOG_KHAREBENEY_ERROR(KHAREBENEY_ERROR_BUFFER_UNDERFLOW, "EmotionSystem deserialize - buffer underflow when reading name length");
            return false;
        }
        
        uint8_t name_len;
        memcpy(&name_len, ptr, sizeof(uint8_t));
        ptr += sizeof(uint8_t);

        if (ptr + name_len + sizeof(float) * 2 > buffer + buffer_size) {
            LOG_KHAREBENEY_ERROR(KHAREBENEY_ERROR_BUFFER_UNDERFLOW, "EmotionSystem deserialize - buffer underflow when reading emotion data");
            return false;
        }

        char name_buf[20] = {0};
        memcpy(name_buf, ptr, name_len);
        ptr += name_len;
        emotion.name = EmotionPooledString(name_buf);

        memcpy(&emotion.intensity, ptr, sizeof(float));
        ptr += sizeof(float);

        memcpy(&emotion.weight, ptr, sizeof(float));
        ptr += sizeof(float);
    }

    return true;
}

bool EmotionSystem::validate_state() const {
    // Проверяем каждую эмоцию
    for (const auto& emotion : emotions) {
        // Проверяем интенсивность
        if (!validate_float_range(emotion.intensity, 0.0f, 1.0f)) {
            LOG_ERROR("Validation error: emotion intensity out of range: %f for emotion %s",
                   emotion.intensity, emotion.name.c_str());
            return false;
        }
        
        // Проверяем вес
        if (!validate_float_range(emotion.weight, 0.0f, 5.0f)) { // Максимальный вес 5.0
            LOG_ERROR("Validation error: emotion weight out of range: %f for emotion %s",
                   emotion.weight, emotion.name.c_str());
            return false;
        }
        
        // Проверяем, что значения не являются NaN
        if (emotion.intensity != emotion.intensity || emotion.weight != emotion.weight) {
            LOG_ERROR("Validation error: emotion contains NaN value for emotion %s", emotion.name.c_str());
            return false;
        }
    }
    
    // Проверяем параметры системы
    if (!validate_float_range(decay_rate, 0.0f, 1.0f)) {
        LOG_ERROR("Validation error: decay_rate out of range: %f", decay_rate);
        return false;
    }
    
    if (!validate_uint32_range(max_active_emotions, 20)) { // Максимум 20 активных эмоций
        LOG_ERROR("Validation error: max_active_emotions out of range=%u", (unsigned int)max_active_emotions);
        return false;
    }
    
    return true;
}