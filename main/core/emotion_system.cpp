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
    
    // Инициализация эмоций
    emotions = {
        {EmotionPooledString("joy"), 0.5f, 1.2f},
        {EmotionPooledString("apathy"), 0.0f, 0.8f},
        {EmotionPooledString("discontent"), 0.0f, 0.9f},
        {EmotionPooledString("capricious"), 0.0f, 1.1f},
        {EmotionPooledString("anger"), 0.0f, 1.3f},
        {EmotionPooledString("satisfaction"), 0.0f, 1.1f},
        {EmotionPooledString("curiosity"), 0.3f, 1.4f},
        {EmotionPooledString("fear"), 0.0f, 0.7f},
        {EmotionPooledString("excitement"), 0.0f, 1.3f},
        {EmotionPooledString("calm"), 0.2f, 1.0f},
        {EmotionPooledString("loneliness"), 0.0f, 0.9f},
        {EmotionPooledString("love"), 0.1f, 1.2f}
    };

    LOG_INFO("EmotionSystem initialized");
}

void EmotionSystem::update() {
    uint32_t current_time = esp_timer_get_time() / 1000;
    uint32_t time_delta = current_time - last_update_time;

    if (time_delta > 0) {
        LOG_DEBUG("Updating emotions, time delta=%u ms", time_delta);
        
        // Затухание эмоций
        for (auto& emotion : emotions) {
            if (emotion.intensity > 0) {
                float old_intensity = emotion.intensity;
                // Исправляем расчет затухания: используем правильные единицы времени и коэффициент
                emotion.intensity = std::max(0.0f, emotion.intensity - decay_rate * time_delta / 1000.0f);
                if (old_intensity > 0 && emotion.intensity == 0) {
                    LOG_DEBUG("Emotion %s decayed to zero", emotion.name.c_str());
                }
                // Логируем изменение интенсивности для отладки
                LOG_DEBUG("Emotion %s intensity changed from %.3f to %.3f",
                          emotion.name.c_str(), old_intensity, emotion.intensity);
            }
        }

        normalize_emotions();
        last_update_time = current_time;
        
        LOG_DEBUG("Emotions updated successfully");
    }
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
        "Loving and tender"
    };

    const char* emotion_names[] = {
        "joy", "apathy", "discontent", "capricious", "anger",
        "satisfaction", "curiosity", "fear", "excitement", "calm",
        "loneliness", "love"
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