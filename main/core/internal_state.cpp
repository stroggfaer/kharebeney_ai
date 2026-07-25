// main/core/internal_state.cpp (исправленный)

#include <string>
#include "internal_state.h"
#include <esp_timer.h>
#include <algorithm>
#include <cmath>
#include "error_handling.h"

const char* InternalState::TAG = "InternalState";

InternalState::InternalState() :
    accumulated_time(0.0f),
    accumulated_age(0.0f) {
    states.hunger = 1.0f;       // 100% при старте
    states.happiness = 1.0f;
    states.health = 1.0f;
    states.energy = 1.0f;
    states.social = 1.0f;
    states.curiosity = 1.0f;
    states.level = 1;
    states.age = 0;
    states.time = 0;
    states.dirty = 0;           // Убедимся, что dirty флаг также сброшен

    decay_rates[0] = DECAY_HUNGER;
    decay_rates[1] = DECAY_HAPPINESS;
    decay_rates[2] = DECAY_HEALTH;
    decay_rates[3] = DECAY_ENERGY;
    decay_rates[4] = DECAY_SOCIAL;
    decay_rates[5] = DECAY_CURIOSITY;

    // Увеличены эффекты для ощутимого прибавления при кормлении/отдыхе
    action_effects[0] = {0.25f, 0.18f, 0.10f, 0.20f, 0.08f, 0.08f};  // feed: +25% hunger, +20% energy, +18% happiness, +10% health
    action_effects[1] = {0.0f, 0.08f, 0.0f, -0.06f, 0.05f, 0.05f}; // play
    action_effects[2] = {0.0f, 0.0f, 0.15f, 0.0f, 0.0f, 0.0f};    // heal
    action_effects[3] = {0.0f, 0.02f, 0.03f, 0.10f, 0.0f, 0.0f};    // rest: +10% energy
    action_effects[4] = {0.0f, 0.08f, 0.0f, -0.03f, 0.12f, 0.0f};  // socialize
    action_effects[5] = {0.0f, 0.05f, 0.0f, -0.06f, 0.0f, 0.08f};  // explore
    action_effects[6] = {0.0f, 0.0f, 0.0f, -0.01f, 0.0f, 0.0f};    // wait

    last_update_time = esp_timer_get_time() / 1000;
    update_interval = STATE_UPDATE_INTERVAL_MS;
}

void InternalState::update() {
    uint32_t current_time = esp_timer_get_time() / 1000;  // Преобразуем микросекунды в миллисекунды
    uint32_t time_delta = current_time - last_update_time;

    if (time_delta >= update_interval) {
        float seconds = time_delta / 1000.0f;  // Преобразуем миллисекунды в секунды

        float old_hunger = states.hunger;
        float old_energy = states.energy;
        float old_health = states.health;
        float old_happiness = states.happiness;

        // 1. Hunger — всегда уменьшается (медленно)
        float hunger_decay = decay_rates[0] * seconds;
        states.hunger = std::max(0.0f, states.hunger - hunger_decay);

        // 2. Energy — свой собственный медленный decay + зависимость от Hunger
        // Сначала базовый decay энергии (как у всех параметров)
        float energy_decay = decay_rates[3] * seconds;  // DECAY_ENERGY = 0.00004/s
        states.energy = std::max(0.0f, states.energy - energy_decay);
        
        // Дополнительный дефицит энергии от голода (значительно ослаблено)
        if (states.hunger < 0.2f) {
            float deficit = (0.2f - states.hunger) * 0.0005f * seconds;  // БЫЛО 0.005 → СТАЛО 0.0005
            states.energy = std::max(0.0f, states.energy - deficit);
        } else if (states.hunger < 0.4f) {
            float deficit = (0.4f - states.hunger) * 0.0003f * seconds;  // БЫЛО 0.003 → СТАЛО 0.0003
            states.energy = std::max(0.0f, states.energy - deficit);
        } else if (states.hunger < 0.7f) {
            float deficit = (0.7f - states.hunger) * 0.0001f * seconds;  // БЫЛО 0.001 → СТАЛО 0.0001
            states.energy = std::max(0.0f, states.energy - deficit);
        }

        // 3. Health и Happiness — НЕ зависят напрямую от Energy
        // Вместо этого у них свой базовый decay (медленный)
        float health_decay = decay_rates[2] * seconds;   // DECAY_HEALTH = 0.00002/s
        float happiness_decay = decay_rates[1] * seconds; // DECAY_HAPPINESS = 0.00003/s
        states.health = std::max(0.0f, states.health - health_decay);
        states.happiness = std::max(0.0f, states.happiness - happiness_decay);
        
        // Дополнительная деградация ТОЛЬКО при критически низкой энергии
        if (states.energy <= 0.0f) {
            float critical_rate = 0.0005f * seconds;  // 0.05% в секунду
            states.health = std::max(0.0f, states.health - critical_rate);
            states.happiness = std::max(0.0f, states.happiness - critical_rate);
        }

        // Восстановление Health/Happiness при хорошей Energy
        if (states.energy > 0.6f) {
            float recovery = 0.002f * seconds;  // 0.2% в секунду
            states.health = std::min(1.0f, states.health + recovery);
            states.happiness = std::min(1.0f, states.happiness + recovery);
        }

        // 4. Social и Curiosity — свой базовый decay
        float social_decay = decay_rates[4] * seconds;    // DECAY_SOCIAL = 0.00003/s
        float curiosity_decay = decay_rates[5] * seconds; // DECAY_CURIOSITY = 0.00003/s
        states.social = std::max(0.0f, states.social - social_decay);
        states.curiosity = std::max(0.0f, states.curiosity - curiosity_decay);
        
        // Восстановление Social/Curiosity при хороших Health/Happiness
        if (states.health > 0.7f && states.happiness > 0.7f) {
            float recovery = 0.001f * seconds;  // 0.1% в секунду
            states.social = std::min(1.0f, states.social + recovery);
            states.curiosity = std::min(1.0f, states.curiosity + recovery);
        }

    // Накапливаем time и age в секундах с помощью float, чтобы не терять доли секунд
    // time_delta в ms, делим на 1000.0f чтобы получить секунды с плавающей точкой
    this->accumulated_time += time_delta / 1000.0f;
    this->accumulated_age += time_delta / 1000.0f;
    states.time = (uint32_t)this->accumulated_time;
    states.age = (uint32_t)this->accumulated_age;
        
        // Проверяем повышение уровня
        check_level_up();

        // Вычисляем реальные значения для логирования с учетом временного интервала
        float real_decay_hunger = (old_hunger - states.hunger) / seconds;
        float real_decay_energy = (old_energy - states.energy) / seconds;
        float real_decay_health = (old_health - states.health) / seconds;
        float real_decay_happiness = (old_happiness - states.happiness) / seconds;

        ESP_LOGD(TAG, "UPDATE: time_delta=%ums, seconds=%.3fs", time_delta, seconds);
        ESP_LOGD(TAG, "UPDATE: hunger %.3f->%.3f (rate=%.6f/s), energy %.3f->%.3f (rate=%.6f/s)",
                 old_hunger, states.hunger, real_decay_hunger, old_energy, states.energy, real_decay_energy);
        ESP_LOGD(TAG, "UPDATE: health %.3f->%.3f (rate=%.6f/s), happiness %.3f->%.3f (rate=%.6f/s)",
                 old_health, states.health, real_decay_health, old_happiness, states.happiness, real_decay_happiness);

        last_update_time = current_time;
    }
}

bool InternalState::perform_action(const char* action) {
    int action_index = -1;
    float old_hunger = states.hunger;
    float old_energy = states.energy;
    float old_health = states.health;
    float old_happiness = states.happiness;

    if (strcmp(action, "feed") == 0) action_index = 0;
    else if (strcmp(action, "play") == 0) action_index = 1;
    else if (strcmp(action, "heal") == 0) action_index = 2;
    else if (strcmp(action, "rest") == 0) action_index = 3;
    else if (strcmp(action, "socialize") == 0) action_index = 4;
    else if (strcmp(action, "explore") == 0) action_index = 5;
    else if (strcmp(action, "wait") == 0) action_index = 6;

    if (action_index >= 0) {
        ActionEffect effect = action_effects[action_index];
        
        ESP_LOGD(TAG, "ACTION START: %s, hunger=%.3f, energy=%.3f, health=%.3f, happiness=%.3f",
                 action, old_hunger, old_energy, old_health, old_happiness);

        float energy_cost = 0.0f;
        if (strcmp(action, "explore") == 0) energy_cost = 0.10f;
        else if (strcmp(action, "play") == 0) energy_cost = 0.12f;
        else if (strcmp(action, "socialize") == 0) energy_cost = 0.08f;
        else if (strcmp(action, "heal") == 0) energy_cost = 0.05f;
        else if (strcmp(action, "rest") == 0) energy_cost = 0.02f;
        else if (strcmp(action, "feed") == 0) energy_cost = 0.0f;
        else if (strcmp(action, "wait") == 0) energy_cost = 0.01f;

        if (states.energy < energy_cost && energy_cost > 0) {
            return false;
        }

        if (action_index == 0) { // feed
            float new_hunger = std::min(1.0f, states.hunger + effect.hunger);
            if (new_hunger > states.hunger + 0.2f) {
                ESP_LOGE(TAG, "WARNING: Hunger increased too much! old=%.3f, new=%.3f, delta=%.3f",
                         states.hunger, new_hunger, new_hunger - states.hunger);
                new_hunger = states.hunger + 0.2f;
            }
            states.hunger = new_hunger;
            
            float new_energy = std::min(1.0f, states.energy + effect.energy);
            if (new_energy > states.energy + 0.2f) {
                ESP_LOGE(TAG, "WARNING: Energy increased too much! old=%.3f, new=%.3f, delta=%.3f",
                         states.energy, new_energy, new_energy - states.energy);
                new_energy = states.energy + 0.2f;
            }
            states.energy = new_energy;
            
            states.happiness = std::min(1.0f, states.happiness + effect.happiness);
            states.health = std::min(1.0f, states.health + effect.health);
            states.social = std::min(1.0f, std::max(0.0f, states.social + effect.social));
            states.curiosity = std::min(1.0f, std::max(0.0f, states.curiosity + effect.curiosity));
            
            ESP_LOGD(TAG, "FEED action: hunger %.3f->%.3f (+%.3f), energy %.3f->%.3f (+%.3f)",
                     old_hunger, states.hunger, states.hunger - old_hunger,
                     old_energy, states.energy, states.energy - old_energy);
        } else if (action_index == 3) { // rest (ИСПРАВЛЕНО: rest больше не уменьшает hunger)
            // Восстанавливаем энергию напрямую, не трогая hunger
            float energy_recovery = std::min(0.15f, effect.energy + 0.05f);
            states.energy = std::min(1.0f, states.energy + energy_recovery);
            
            states.happiness = std::min(1.0f, states.happiness + effect.happiness);
            states.health = std::min(1.0f, states.health + effect.health);
            states.social = std::min(1.0f, std::max(0.0f, states.social + effect.social));
            states.curiosity = std::min(1.0f, std::max(0.0f, states.curiosity + effect.curiosity));
            
            ESP_LOGD(TAG, "REST action: hunger %.3f->%.3f (%+.3f), energy %.3f->%.3f (%+.3f)",
                     old_hunger, states.hunger, states.hunger - old_hunger,
                     old_energy, states.energy, states.energy - old_energy);
        } else {
            states.happiness = std::min(1.0f, std::max(0.0f, states.happiness + effect.happiness));
            states.health = std::min(1.0f, std::max(0.0f, states.health + effect.health));
            states.energy = std::min(1.0f, std::max(0.0f, states.energy + effect.energy - energy_cost));
            states.social = std::min(1.0f, std::max(0.0f, states.social + effect.social));
            states.curiosity = std::min(1.0f, std::max(0.0f, states.curiosity + effect.curiosity));
            
            states.hunger = std::max(0.0f, states.hunger + effect.hunger);
        }

        ESP_LOGD(TAG, "ACTION END: %s, hunger=%.3f->%.3f (%+.3f), energy=%.3f->%.3f (%+.3f), health=%.3f->%.3f (%+.3f), happiness=%.3f->%.3f (%+.3f)",
                 action, old_hunger, states.hunger, states.hunger - old_hunger,
                 old_energy, states.energy, states.energy - old_energy,
                 old_health, states.health, states.health - old_health,
                 old_happiness, states.happiness, states.happiness - old_happiness);

        if (strcmp(action, "feed") != 0 && states.hunger > old_hunger + 0.1f) {
            ESP_LOGW(TAG, "WARNING: Hunger increased unexpectedly for action %s! delta=%.3f", action, states.hunger - old_hunger);
        }
        
        if (strcmp(action, "rest") != 0 && states.energy > old_energy + 0.1f) {
            ESP_LOGW(TAG, "WARNING: Energy increased unexpectedly for action %s! delta=%.3f", action, states.energy - old_energy);
        }

        normalize_states();
        return true;
    }
    return false;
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

    // Hunger: теперь 1.0 = не голоден, 0.0 = голодный
    // Критичное состояние: Hunger < 0.2 (голодный)
    if (states.hunger < 0.2f) critical |= (1 << 0); // hungry

    if (states.health < 0.3f) critical |= (1 << 1); // sick (критическое здоровье)
    if (states.health < 0.5f) critical |= (1 << 4); // low_health (низкое здоровье)
    if (states.energy < 0.2f) critical |= (1 << 2); // tired
    if (states.happiness < 0.2f) critical |= (1 << 3); // sad

    return critical;
}

const char* InternalState::get_priority_action() const {
    uint32_t critical = get_critical_states();

    if (critical & (1 << 0)) return "rest";      // hungry (Hunger < 0.2) - rest to recover energy instead of auto-feed
    if (critical & (1 << 4)) return "heal";      // low_health (Health < 0.5) - prioritize heal
    if (critical & (1 << 1)) return "heal";      // sick (Health < 0.3)
    if (critical & (1 << 2)) return "rest";      // tired (Energy < 0.2)
    if (critical & (1 << 3)) return "play";      // sad (Happiness < 0.2)

    // Если все в норме — выбираем действие по интересу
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

        // Бонус за уровень - только здоровье (энергия и счастье зависят от других факторов)
        states.health = std::min(1.0f, states.health + 0.1f);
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
    // Формируем progress bar
    auto make_bar = [](float value, int width = 20) -> std::string {
        int fill = (int)(value * width);
        std::string bar = "[";
        for (int i = 0; i < width; i++) {
            if (i < fill) bar += "#";
            else bar += ".";
        }
        bar += "]";
        return bar;
    };

    ESP_LOGI(TAG, "=== Character States ===");
    ESP_LOGI(TAG, "Hunger:    %s %3d%%  %s",
             make_bar(states.hunger).c_str(),
             (int)(states.hunger * 100),
             states.hunger < 0.2f ? "[CRITICAL]" : "");
    ESP_LOGI(TAG, "Happiness: %s %3d%%  %s",
             make_bar(states.happiness).c_str(),
             (int)(states.happiness * 100),
             states.happiness < 0.2f ? "[LOW]" : "");
    ESP_LOGI(TAG, "Health:    %s %3d%%  %s",
             make_bar(states.health).c_str(),
             (int)(states.health * 100),
             states.health < 0.3f ? "[LOW]" : "");
    ESP_LOGI(TAG, "Energy:    %s %3d%%  %s",
             make_bar(states.energy).c_str(),
             (int)(states.energy * 100),
             states.energy < 0.2f ? "[LOW]" : "");
    ESP_LOGI(TAG, "Social:    %s %3d%%",
             make_bar(states.social).c_str(),
             (int)(states.social * 100));
    ESP_LOGI(TAG, "Curiosity: %s %3d%%",
             make_bar(states.curiosity).c_str(),
             (int)(states.curiosity * 100));
    ESP_LOGI(TAG, "-----------------------");
    ESP_LOGI(TAG, "Level:     %lu", (unsigned long)states.level);

    uint32_t age_years = states.age / (3600 * 24 * 365);
    uint32_t age_days = (states.age % (3600 * 24 * 365)) / (3600 * 24);
    ESP_LOGI(TAG, "Age:       %lu years, %lu days", (unsigned long)age_years, (unsigned long)age_days);
    ESP_LOGI(TAG, "Time:      %lu seconds", (unsigned long)states.time);
    ESP_LOGI(TAG, "Dirty:     %s", states.dirty ? "Yes" : "No");
    ESP_LOGI(TAG, "Critical:  0x%02lX", (unsigned long)get_critical_states());
    ESP_LOGI(TAG, "Action:    %s", get_priority_action());

    // Логирование Decay Rates
    ESP_LOGI(TAG, "");
    ESP_LOGI(TAG, "=== Decay Rates (per second) ===");
    ESP_LOGI(TAG, "Hunger:    -%.4f/s (base decay)", decay_rates[0]);
    ESP_LOGI(TAG, "Happiness: -%.4f/s (base decay, +crit if energy=0)", decay_rates[1]);
    ESP_LOGI(TAG, "Health:    -%.4f/s (base decay, +crit if energy=0)", decay_rates[2]);
    ESP_LOGI(TAG, "Energy:    -%.4f/s (base decay, +extra if hungry)", decay_rates[3]);
    ESP_LOGI(TAG, "Social:    -%.4f/s (base decay)", decay_rates[4]);
    ESP_LOGI(TAG, "Curiosity: -%.4f/s (base decay)", decay_rates[5]);

    // Логирование Action Effects
    ESP_LOGI(TAG, "");
    ESP_LOGI(TAG, "=== Action Effects ===");
    const char* action_names[] = {"feed", "play", "heal", "rest", "socialize", "explore", "wait"};
    for (int i = 0; i < 7; i++) {
        ESP_LOGI(TAG, "%-10s: HGR:%+.2f HAP:%+.2f HLH:%+.2f NRG:%+.2f SOC:%+.2f CUR:%+.2f",
                 action_names[i],
                 action_effects[i].hunger,
                 action_effects[i].happiness,
                 action_effects[i].health,
                 action_effects[i].energy,
                 action_effects[i].social,
                 action_effects[i].curiosity);
    }

    ESP_LOGI(TAG, "=======================");
}