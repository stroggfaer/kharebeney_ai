#include "internal_state.h"
#include <esp_timer.h>
#include <algorithm>
#include <cmath>
#include "error_handling.h"

const char* InternalState::TAG = "InternalState";

InternalState::InternalState() {
    // Инициализация состояний
    states.hunger = 0.5f;
    states.happiness = 0.5f;
    states.health = 0.8f;
    states.energy = 0.7f;
    states.social = 0.5f;
    states.curiosity = 0.6f;
    states.level = 1;
    states.age = 0;
    states.time = 0;

    // Скорости затухания
    decay_rates[0] = 0.01f;  // hunger (увеличивается)
    decay_rates[1] = 0.005f; // happiness
    decay_rates[2] = 0.002f; // health
    decay_rates[3] = 0.008f; // energy
    decay_rates[4] = 0.003f; // social
    decay_rates[5] = 0.004f; // curiosity

    // Эффекты действий
    // feed
    action_effects[0] = {-0.3f, 0.1f, 0.05f, 0.0f, 0.0f, 0.0f};
    // play
    action_effects[1] = {0.0f, 0.2f, 0.0f, -0.1f, 0.0f, 0.1f};
    // heal
    action_effects[2] = {0.0f, 0.0f, 0.3f, 0.1f, 0.0f, 0.0f};
    // rest
    action_effects[3] = {0.0f, 0.05f, 0.1f, 0.4f, 0.0f, 0.0f};
    // socialize
    action_effects[4] = {0.0f, 0.15f, 0.0f, -0.05f, 0.2f, 0.0f};
    // explore
    action_effects[5] = {0.0f, 0.1f, 0.0f, -0.1f, 0.0f, 0.2f};
    // wait
    action_effects[6] = {0.0f, 0.0f, 0.0f, 0.1f, 0.0f, 0.0f};

    last_update_time = esp_timer_get_time() / 1000;
    update_interval = STATE_UPDATE_INTERVAL_MS;

    // printf("InternalState initialized\n");
}

void InternalState::update() {
    uint32_t current_time = esp_timer_get_time() / 1000;
    uint32_t time_delta = current_time - last_update_time;

    if (time_delta >= update_interval) {
        // Применяем затухание
        states.hunger = std::min(1.0f, states.hunger + decay_rates[0] * (time_delta / 1000.0f));
        states.happiness = std::max(0.0f, states.happiness - decay_rates[1] * (time_delta / 1000.0f));
        states.health = std::max(0.0f, states.health - decay_rates[2] * (time_delta / 1000.0f));
        states.energy = std::max(0.0f, states.energy - decay_rates[3] * (time_delta / 1000.0f));
        states.social = std::max(0.0f, states.social - decay_rates[4] * (time_delta / 1000.0f));
        states.curiosity = std::max(0.0f, states.curiosity - decay_rates[5] * (time_delta / 1000.0f));

        // Обновляем время
        states.time += time_delta / 1000;
        states.age += time_delta / 1000;

    // Иногда питомец может сделать "помёт" (упрощённый триггер): если голод резко упал
    // (например после еды сладкого) это может быть установлено внешними методами.
    // По умолчанию флаг остается прежним.
        last_update_time = current_time;
    }
}

bool InternalState::perform_action(const char* action) {
    int action_index = -1;

    // Определяем индекс действия
    if (strcmp(action, "feed") == 0) action_index = 0;
    else if (strcmp(action, "play") == 0) action_index = 1;
    else if (strcmp(action, "heal") == 0) action_index = 2;
    else if (strcmp(action, "rest") == 0) action_index = 3;
    else if (strcmp(action, "socialize") == 0) action_index = 4;
    else if (strcmp(action, "explore") == 0) action_index = 5;
    else if (strcmp(action, "wait") == 0) action_index = 6;

    if (action_index >= 0) {
        ActionEffect effect = action_effects[action_index];

        // Проверяем, достаточно ли энергии для выполнения действия
        float energy_cost = 0.0f;
        if (strcmp(action, "explore") == 0) {
            energy_cost = 0.15f;  // explore требует меньше энергии
        } else if (strcmp(action, "play") == 0) {
            energy_cost = 0.1f; // play требует среднюю энергию
        } else if (strcmp(action, "socialize") == 0) {
            energy_cost = 0.05f;  // socialize требует немного энергии
        } else if (strcmp(action, "heal") == 0) {
            energy_cost = 0.03f; // heal требует меньше энергии
        } else if (strcmp(action, "rest") == 0) {
            energy_cost = -0.2f; // rest восстанавливает больше энергии
        } else if (strcmp(action, "feed") == 0) {
            energy_cost = 0.02f; // feed требует меньше энергии
        } else if (strcmp(action, "wait") == 0) {
            energy_cost = 0.0f;  // wait не требует энергии
        }

        // Проверяем, достаточно ли энергии для действия
        if (states.energy < energy_cost && energy_cost > 0) {
            // printf("Action %s failed: insufficient energy. Required: %.2f, Available: %.2f\n",
            //         action, energy_cost, states.energy);
            // Логируем отказ выполнения действия из-за нехватки энергии
            return false; // Возвращаем false при неудаче
        }

        // Применяем эффекты
        if (action_index == 0) { // feed - hunger уменьшается
            states.hunger = std::max(0.0f, states.hunger + effect.hunger);
        } else {
            states.hunger = std::min(1.0f, states.hunger + effect.hunger);
        }

        states.happiness = std::min(1.0f, states.happiness + effect.happiness);
        states.health = std::min(1.0f, states.health + effect.health);
        states.energy = std::min(1.0f, std::max(0.0f, states.energy + effect.energy - energy_cost)); // Учитываем затраты энергии
        states.social = std::min(1.0f, states.social + effect.social);
        states.curiosity = std::min(1.0f, states.curiosity + effect.curiosity);

        normalize_states();
        // printf("Action performed: %s, energy cost: %.2f\n", action, energy_cost);
        return true; // Возвращаем true при успехе
    }
    return false; // Возвращаем false если действие не найдено
}

void InternalState::set_states(const InternalStates* new_states) {
    if (new_states) {
        memcpy(&states, new_states, sizeof(InternalStates));
        normalize_states();
        // printf("States set\n");
    }
} 

void InternalState::set_dirty(bool d) {
    states.dirty = d ? 1 : 0;
}

bool InternalState::is_dirty() const {
    return states.dirty != 0;
}

uint32_t InternalState::get_critical_states() const {
    uint32_t critical = 0;

    if (states.hunger > 0.8f) critical |= (1 << 0); // hungry
    if (states.health < 0.3f) critical |= (1 << 1); // sick
    if (states.energy < 0.2f) critical |= (1 << 2); // tired
    if (states.happiness < 0.2f) critical |= (1 << 3); // sad

    return critical;
}

const char* InternalState::get_priority_action() const {
    uint32_t critical = get_critical_states();

    if (critical & (1 << 0)) return "feed";      // hungry
    if (critical & (1 << 1)) return "heal";      // sick
    if (critical & (1 << 2)) return "rest";      // tired
    if (critical & (1 << 3)) return "play";      // sad

    if (states.curiosity > 0.7f) return "explore";
    if (states.social < 0.3f) return "socialize";

    return "play";
}

void InternalState::normalize_states() {
    // Ограничиваем значения
    states.hunger = std::max(0.0f, std::min(1.0f, states.hunger));
    states.happiness = std::max(0.0f, std::min(1.0f, states.happiness));
    states.health = std::max(0.0f, std::min(1.0f, states.health));
    states.energy = std::max(0.0f, std::min(1.0f, states.energy));
    states.social = std::max(0.0f, std::min(1.0f, states.social));
    states.curiosity = std::max(0.0f, std::min(1.0f, states.curiosity));
}

void InternalState::check_level_up() {
    uint32_t required_time = states.level * 100;

    if (states.age >= required_time) {
        states.level++;
        // Level up notification

        // Бонус за уровень
        states.health = std::min(1.0f, states.health + 0.1f);
        states.energy = std::min(1.0f, states.energy + 0.1f);
        states.happiness = std::min(1.0f, states.happiness + 0.1f);
    }
}

size_t InternalState::serialize(uint8_t* buffer, size_t buffer_size) const {
    if (!buffer) {
        LOG_KHAREBENEY_ERROR(KHAREBENEY_ERROR_NULL_POINTER, "InternalState serialize - null buffer");
        return 0;
    }

    if (buffer_size < sizeof(InternalStates)) {
        LOG_KHAREBENEY_ERROR(KHAREBENEY_ERROR_INSUFFICIENT_BUFFER, "InternalState serialize - insufficient buffer size");
        return 0;
    }

    memcpy(buffer, &states, sizeof(InternalStates));
    return sizeof(InternalStates);
}

bool InternalState::deserialize(const uint8_t* buffer, size_t buffer_size) {
    if (!buffer) {
        LOG_KHAREBENEY_ERROR(KHAREBENEY_ERROR_NULL_POINTER, "InternalState deserialize - null buffer");
        return false;
    }

    if (buffer_size < sizeof(InternalStates)) {
        LOG_KHAREBENEY_ERROR(KHAREBENEY_ERROR_INSUFFICIENT_BUFFER, "InternalState deserialize - insufficient buffer size");
        return false;
    }

    memcpy(&states, buffer, sizeof(InternalStates));
    normalize_states();
    return true;
}

bool InternalState::validate_state() const {
    // Проверяем диапазоны значений состояний
    if (!validate_float_range(states.hunger, 0.0f, 1.0f)) {
        printf("Validation error: hunger value out of range: %f\n", states.hunger);
        return false;
    }
    
    if (!validate_float_range(states.happiness, 0.0f, 1.0f)) {
        printf("Validation error: happiness value out of range: %f\n", states.happiness);
        return false;
    }
    
    if (!validate_float_range(states.health, 0.0f, 1.0f)) {
        printf("Validation error: health value out of range: %f\n", states.health);
        return false;
    }
    
    if (!validate_float_range(states.energy, 0.0f, 1.0f)) {
        printf("Validation error: energy value out of range: %f\n", states.energy);
        return false;
    }
    
    if (!validate_float_range(states.social, 0.0f, 1.0f)) {
        printf("Validation error: social value out of range: %f\n", states.social);
        return false;
    }
    
    if (!validate_float_range(states.curiosity, 0.0f, 1.0f)) {
        printf("Validation error: curiosity value out of range: %f\n", states.curiosity);
        return false;
    }
    
    // Проверяем целочисленные значения
    if (!validate_uint32_range(states.level, 1000)) { // Максимальный уровень 1000
        printf("Validation error: level value out of range: %u\n", (unsigned int)states.level);
        return false;
    }
    
    if (!validate_uint32_range(states.age, 1000000)) { // Максимальный возраст 1000 секунд
        printf("Validation error: age value out of range: %u\n", (unsigned int)states.age);
        return false;
    }
    
    if (!validate_uint32_range(states.time, 1000000)) { // Максимальное время 100000 секунд
        printf("Validation error: time value out of range: %u\n", (unsigned int)states.time);
        return false;
    }
    
    // Проверяем, что значения не являются NaN
    if (states.hunger != states.hunger ||
        states.happiness != states.happiness ||
        states.health != states.health ||
        states.energy != states.energy ||
        states.social != states.social ||
        states.curiosity != states.curiosity) {
        printf("Validation error: state contains NaN value\n");
        return false;
    }
    
    return true;
}

void InternalState::log_current_states() const {
    ESP_LOGI(TAG, "=== Character States ===");
    ESP_LOGI(TAG, "Hunger:    %3d%%", (int)(states.hunger * 100));
    ESP_LOGI(TAG, "Happiness: %3d%%", (int)(states.happiness * 100));
    ESP_LOGI(TAG, "Health:    %3d%%", (int)(states.health * 100));
    ESP_LOGI(TAG, "Energy:    %3d%%", (int)(states.energy * 100));
    ESP_LOGI(TAG, "Social:    %3d%%", (int)(states.social * 100));
    ESP_LOGI(TAG, "Curiosity: %3d%%", (int)(states.curiosity * 100));
    ESP_LOGI(TAG, "Level:     %lu", (unsigned long)states.level);
    
    uint32_t age_years = states.age / (3600 * 24 * 365);
    uint32_t age_days = (states.age % (3600 * 24 * 365)) / (3600 * 24);
    ESP_LOGI(TAG, "Age:       %lu years, %lu days", (unsigned long)age_years, (unsigned long)age_days);
    
    ESP_LOGI(TAG, "Dirty:     %s", states.dirty ? "Yes" : "No");
    ESP_LOGI(TAG, "=======================");
}