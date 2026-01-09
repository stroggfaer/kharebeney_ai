#include <string>
#include "internal_state.h"
#include <esp_timer.h>
#include <algorithm>
#include <cmath>
#include "error_handling.h"

const char* InternalState::TAG = "InternalState";

InternalState::InternalState() {
    // Инициализация состояний
    // По умолчанию считаем персонажа "свежим": полный голос и с максимальными ресурсами
    // Масштаб: 1.0 = максимум, 0.0 = минимум для всех параметров
    states.hunger = 1.0f;       // 1.0 = не голоден, 0.0 = сильно голоден (инвертированная шкала)
    states.happiness = 1.0f;    // Начальное счастье = максимум
    states.health = 1.0f;       // Начальное здоровье = максимум
    states.energy = 1.0f;       // Начальная энергия = максимум
    states.social = 1.0f;       // Начальная социальность = максимум
    states.curiosity = 1.0f;    // Начальное любопытство = максимум
    states.level = 1;
    states.age = 0;
    states.time = 0;

    // Скорости затухания (используем константы из config.h)
    decay_rates[0] = DECAY_HUNGER;     // hunger (уменьшается со временем, от 1.0 к 0.0)
    decay_rates[1] = DECAY_HAPPINESS;  // happiness (не используется: зависит от energy)
    decay_rates[2] = DECAY_HEALTH;     // health (не используется: зависит от energy)
    decay_rates[3] = DECAY_ENERGY;     // energy (не используется: зависит от hunger)
    decay_rates[4] = DECAY_SOCIAL;     // social (не используется: зависит от health/happiness)
    decay_rates[5] = DECAY_CURIOSITY;  // curiosity (не используется: зависит от health/happiness)

    // Эффекты действий — в масштабе где 1.0 = максимум, 0.0 = минимум
    // feed: УВЕЛИЧИВАЕТ Hunger (к 1.0 = насыщение) и Energy (восстановление от еды)
    action_effects[0] = {0.40f, 0.10f, 0.05f, 0.20f, 0.0f, 0.0f};  // Увеличены все показатели
    // play: уменьшает энергию, увеличивает счастье, социальность, любопытство
    action_effects[1] = {0.0f, 0.08f, 0.0f, -0.06f, 0.05f, 0.05f};
    // heal: восстанавливает здоровье, немного энергию
    action_effects[2] = {0.0f, 0.0f, 0.15f, 0.03f, 0.0f, 0.0f};
    // rest: конвертирует Hunger → Energy (логика в perform_action), даёт немного счастья/здоровья
    action_effects[3] = {0.0f, 0.02f, 0.03f, 0.0f, 0.0f, 0.0f};  // Energy=0 т.к. конвертируется из Hunger
    // socialize: уменьшает энергию, увеличивает счастье и социальность
    action_effects[4] = {0.0f, 0.08f, 0.0f, -0.03f, 0.12f, 0.0f};
    // explore: уменьшает энергию, увеличивает любопытство
    action_effects[5] = {0.0f, 0.05f, 0.0f, -0.06f, 0.0f, 0.08f};
    // wait: минимальная потеря энергии
    action_effects[6] = {0.0f, 0.0f, 0.0f, -0.01f, 0.0f, 0.0f};

    last_update_time = esp_timer_get_time() / 1000;
    update_interval = STATE_UPDATE_INTERVAL_MS;

    // printf("InternalState initialized\n");
}

void InternalState::update() {
    uint32_t current_time = esp_timer_get_time() / 1000;
    uint32_t time_delta = current_time - last_update_time;

    if (time_delta >= update_interval) {
        float seconds = time_delta / 1000.0f;

        // ===== ПРИЧИННО-СЛЕДСТВЕННАЯ ЦЕПОЧКА (БИОЛОГИЧЕСКАЯ МОДЕЛЬ) =====
        
        // 1️⃣ HUNGER — базовый источник энергии
        // Hunger уменьшается со временем (от 1.0 = сыт → 0.0 = голодный)
        // Увеличивается только действием "feed"
        states.hunger = std::max(0.0f, states.hunger - decay_rates[0] * seconds);

        // 2️⃣ ENERGY — СТРОГО зависит от Hunger (КЛЮЧЕВАЯ ЛОГИКА)
        // Пороги:
        //   Hunger >= 0.6f (60%+): достаточно энергии от пищи, Energy НЕ падает от голода
        //   0.3f <= Hunger < 0.6f (30-60%): умеренный голод, Energy медленно падает
        //   Hunger < 0.3f (< 30%): сильный голод, Energy быстро падает
        
        if (states.hunger >= 0.6f) {
            // ✅ Достаточно еды: Energy стабильна (не падает от голода)
            // Energy может изменяться только от действий (explore, play) и rest
            // (ничего не делаем — decay от actions/rest обрабатывается через perform_action)
        } 
        else if (states.hunger >= 0.3f) {
            // ⚠️ Умеренный голод (30-60%)
            // Energy медленно падает в зависимости от интенсивности голода
            float hunger_deficit = (0.6f - states.hunger);  // 0.0 - 0.3
            float energy_loss = hunger_deficit * 0.02f * seconds;  // 0% - 0.6% энергии в секунду
            states.energy = std::max(0.0f, states.energy - energy_loss);
        } 
        else {
            // 🔴 Сильный голод (< 30%)
            // Energy быстро падает
            float hunger_deficit = (0.3f - states.hunger);  // 0.0 - 0.3
            float energy_loss = hunger_deficit * 0.05f * seconds;  // 0% - 1.5% энергии в секунду
            states.energy = std::max(0.0f, states.energy - energy_loss);
        }

        // 3️⃣ HEALTH и HAPPINESS — зависят от Energy (каскадная деградация)
        // Только энергия может "питать" здоровье и счастье
        
        if (states.energy < 0.2f) {
            // 🔴 КРИТИЧНЫЙ уровень энергии (< 20%)
            // Health и Happiness деградируют БЫСТРО
            float energy_critical = (0.2f - states.energy);  // 0.0 - 0.2
            float degrade_rate = energy_critical * 0.1f * seconds;  // высокая скорость
            
            states.health = std::max(0.0f, states.health - degrade_rate);
            states.happiness = std::max(0.0f, states.happiness - degrade_rate);
        }
        else if (states.energy < 0.5f) {
            // ⚠️ НИЗКИЙ уровень энергии (20-50%)
            // Health и Happiness деградируют медленно
            float energy_deficit = (0.5f - states.energy);  // 0.0 - 0.3
            float degrade_rate = energy_deficit * 0.03f * seconds;  // средняя скорость
            
            states.health = std::max(0.0f, states.health - degrade_rate);
            states.happiness = std::max(0.0f, states.happiness - degrade_rate);
        }
        // Если Energy >= 0.5f: Health и Happiness НЕ деградируют (защита)

        // 4️⃣ SOCIAL и CURIOSITY — вторичный уровень (деградируют последними)
        // Они зависят от Health И/ИЛИ Happiness
        
        if (states.health < 0.6f || states.happiness < 0.6f) {
            // Если хотя бы один параметр низкий — начинают падать
            float degradation_factor = 0.0f;
            
            if (states.health < 0.6f) {
                degradation_factor = std::max(degradation_factor, (0.6f - states.health));
            }
            if (states.happiness < 0.6f) {
                degradation_factor = std::max(degradation_factor, (0.6f - states.happiness));
            }
            
            // Плавная деградация Social и Curiosity
            float social_degrade = degradation_factor * 0.015f * seconds;
            float curiosity_degrade = degradation_factor * 0.015f * seconds;
            
            states.social = std::max(0.0f, states.social - social_degrade);
            states.curiosity = std::max(0.0f, states.curiosity - curiosity_degrade);
        }
        // Если Health >= 0.6f И Happiness >= 0.6f: Social/Curiosity защищены

        // Обновляем время
        states.time += time_delta / 1000;
        states.age += time_delta / 1000;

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
            energy_cost = 0.15f;  // explore требует энергию
        } else if (strcmp(action, "play") == 0) {
            energy_cost = 0.1f;   // play требует энергию
        } else if (strcmp(action, "socialize") == 0) {
            energy_cost = 0.05f;  // socialize требует энергию
        } else if (strcmp(action, "heal") == 0) {
            energy_cost = 0.03f;  // heal требует минимум энергии
        } else if (strcmp(action, "rest") == 0) {
            energy_cost = 0.0f;   // rest НЕ требует энергию, но конвертирует Hunger → Energy
        } else if (strcmp(action, "feed") == 0) {
            energy_cost = 0.01f;  // feed требует минимум энергии
        } else if (strcmp(action, "wait") == 0) {
            energy_cost = 0.0f;   // wait НЕ требует энергию
        }

        // Проверяем, достаточно ли энергии для действия
        if (states.energy < energy_cost && energy_cost > 0) {
            return false; // Действие не выполняется
        }

        // 🔑 СПЕЦИАЛЬНАЯ ЛОГИКА ДЛЯ REST: конвертирует Hunger → Energy
        if (action_index == 3) { // rest
            // Rest не СОЗДАЁТ энергию, а конвертирует голод в энергию
            // Но это работает ТОЛЬКО если есть энергия от еды (Hunger > 0)
            if (states.hunger > 0.1f) {
                // Конвертируем часть Hunger в Energy
                float conversion_rate = 0.02f;  // преобразуем до 2% за действие
                float hunger_to_convert = states.hunger * conversion_rate;
                
                // Уменьшаем Hunger
                states.hunger = std::max(0.0f, states.hunger - hunger_to_convert);
                
                // Увеличиваем Energy (но не более максимума)
                states.energy = std::min(1.0f, states.energy + hunger_to_convert);
                
                // Применяем остальные эффекты rest (немного счастья, здоровья)
                states.happiness = std::min(1.0f, states.happiness + effect.happiness);
                states.health = std::min(1.0f, states.health + effect.health);
                states.social = std::min(1.0f, std::max(0.0f, states.social + effect.social));
                states.curiosity = std::min(1.0f, std::max(0.0f, states.curiosity + effect.curiosity));
            } else {
                // ❌ Нет энергии от еды (Hunger ≈ 0) — rest практически ничего не даёт
                // Слабый эффект счастья и здоровья
                states.happiness = std::min(1.0f, states.happiness + effect.happiness * 0.2f);
                states.health = std::min(1.0f, states.health + effect.health * 0.2f);
            }
        } 
        else {
            // СТАНДАРТНАЯ ЛОГИКА для остальных действий
            // Hunger — для feed увеличиваем к 1.0 (насыщение)
            if (action_index == 0) { // feed
                states.hunger = std::min(1.0f, states.hunger + effect.hunger);
            } else {
                // Для других действий: изменяем Hunger в зависимости от эффекта
                states.hunger = std::max(0.0f, std::min(1.0f, states.hunger + effect.hunger));
            }

            // Применяем эффекты остальных параметров
            states.happiness = std::min(1.0f, std::max(0.0f, states.happiness + effect.happiness));
            states.health = std::min(1.0f, std::max(0.0f, states.health + effect.health));
            states.energy = std::min(1.0f, std::max(0.0f, states.energy + effect.energy - energy_cost));
            states.social = std::min(1.0f, std::max(0.0f, states.social + effect.social));
            states.curiosity = std::min(1.0f, std::max(0.0f, states.curiosity + effect.curiosity));
        }

        normalize_states();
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

    // Hunger: теперь 1.0 = не голоден, 0.0 = голодный
    // Критичное состояние: Hunger < 0.2 (голодный)
    if (states.hunger < 0.2f) critical |= (1 << 0); // hungry
    
    if (states.health < 0.3f) critical |= (1 << 1); // sick
    if (states.energy < 0.2f) critical |= (1 << 2); // tired
    if (states.happiness < 0.2f) critical |= (1 << 3); // sad

    return critical;
}

const char* InternalState::get_priority_action() const {
    uint32_t critical = get_critical_states();

    if (critical & (1 << 0)) return "feed";      // hungry (Hunger < 0.2)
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
    ESP_LOGI(TAG, "Hunger:    -%.4f/s (decreases)", decay_rates[0]);
    ESP_LOGI(TAG, "Happiness: -%.4f/s (depends on Energy)", decay_rates[1]);
    ESP_LOGI(TAG, "Health:    -%.4f/s (depends on Energy)", decay_rates[2]);
    ESP_LOGI(TAG, "Energy:    -%.4f/s (depends on Hunger)", decay_rates[3]);
    ESP_LOGI(TAG, "Social:    -%.4f/s (depends on Health/Happiness)", decay_rates[4]);
    ESP_LOGI(TAG, "Curiosity: -%.4f/s (depends on Health/Happiness)", decay_rates[5]);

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