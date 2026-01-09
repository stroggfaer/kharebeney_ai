#include "prompt_systems.h"
#include <esp_timer.h>
#include <algorithm>
#include <cstring>
#include <sstream>
#include <iostream>
#include <cstdio>

const char* PromptSystems::TAG = "PromptSystems";

PromptSystems::PromptSystems() : max_prompts(MAX_PROMPTS) {
    // Инициализация параметров по умолчанию
    default_params.hunger_change = 0.0f;
    default_params.happiness_change = 0.0f;
    default_params.health_change = 0.0f;
    default_params.energy_change = 0.0f;
    default_params.social_change = 0.0f;
    default_params.curiosity_change = 0.0f;
    
    // Инициализация приоритетов действий
    for (int i = 0; i < 7; i++) {
        default_params.action_priority[i] = 1.0f;
    }
    
    default_params.learning_mode = false;
    default_params.social_mode = false;
    default_params.exploratory_mode = false;
    
    // Добавляем базовые промты с параметрическим подходом
    set_prompt("personality", "smart,efficient,adaptive", false, 3600, PROMPT_SYSTEM_ROLE);
    set_prompt("behavior", "microcontroller,optimize,preserve", false, 3600, PROMPT_BEHAVIORAL);
    
    // Парсим параметры базовых промтов
    PromptParams personality_params = parse_prompt_parameters("smart,efficient,adaptive");
    PromptParams behavior_params = parse_prompt_parameters("microcontroller,optimize,preserve");
    
    // Применяем параметры
    apply_prompt_parameters(personality_params);
    apply_prompt_parameters(behavior_params);
    
    // PromptSystems initialized
}

void PromptSystems::set_prompt(const char* prompt_type, const char* content, bool temporary, uint32_t duration, PromptType type) {
    if (!prompt_type || !content) {
        return;
    }
    
    if (temporary) {
        TemporaryPrompt prompt;
        prompt.content = content;
        prompt.expires = (esp_timer_get_time() / 1000) + duration;
        prompt.type = type; // Устанавливаем тип промта
        // Поле parameters инициализируется пустым значением по умолчанию
        
        temporary_prompts[prompt_type] = prompt;
        
        // Temporary prompt set
    } else {
        PersistentPrompt prompt;
        prompt.content = content;
        prompt.type = type; // Устанавливаем тип промта
        
        persistent_prompts[prompt_type] = prompt;
        
        // Ограничиваем количество постоянных промтов
        if (persistent_prompts.size() > max_prompts) {
            // Удаляем первый элемент (простая реализация)
            auto it = persistent_prompts.begin();
            if (it != persistent_prompts.end()) {
                persistent_prompts.erase(it);
            }
        }
        
        // Persistent prompt set
    }
}

void PromptSystems::unset_prompt(const char* prompt_type) {
    if (prompt_type) {
        persistent_prompts.erase(prompt_type);
        temporary_prompts.erase(prompt_type);
        // Prompt removed
    }
}

std::string PromptSystems::get_prompt(const char* prompt_type) const {
    if (!prompt_type) {
        return "";
    }
    
    auto it = persistent_prompts.find(prompt_type);
    if (it != persistent_prompts.end()) {
        return it->second.content;
    }
    
    auto temp_it = temporary_prompts.find(prompt_type);
    if (temp_it != temporary_prompts.end()) {
        return temp_it->second.content;
    }
    
    return "";
}

bool PromptSystems::has_prompt(const char* prompt_type) const {
    if (!prompt_type) {
        return false;
    }
    
    return persistent_prompts.find(prompt_type) != persistent_prompts.end() || 
           temporary_prompts.find(prompt_type) != temporary_prompts.end();
}

PromptParams PromptSystems::parse_prompt_parameters(const char* content) const {
    PromptParams params = default_params;
    
    if (!content) {
        return params;
    }
    
    std::string content_str = content;
    std::transform(content_str.begin(), content_str.end(), content_str.begin(), ::tolower);
    
    // Парсинг ключевых слов для определения параметров
    // ВНИМАНИЕ: изменения состояний теперь только через action_effects в internal_state.cpp
    // Промты влияют только на приоритеты действий и режимы, НЕ на прямые значения состояний
    if (content_str.find("smart") != std::string::npos) {
        // params.happiness_change = 0.1f;  // УБРАНО - иначе счастье не падает
        // params.curiosity_change = 0.2f;  // УБРАНО - иначе любопытство не падает
        params.action_priority[1] = 1.2f; // play
        params.action_priority[5] = 1.3f; // explore
    }
    
    if (content_str.find("efficient") != std::string::npos) {
        params.action_priority[0] = 1.2f; // feed
        params.action_priority[3] = 1.2f; // rest
    }
    
    if (content_str.find("adaptive") != std::string::npos) {
        params.learning_mode = true;
        params.action_priority[5] = 1.3f; // explore
    }
    
    if (content_str.find("microcontroller") != std::string::npos) {
        params.energy_change = -0.1f; // Экономим энергию
        params.action_priority[3] = 1.3f; // rest
    }
    
    if (content_str.find("optimize") != std::string::npos) {
        params.action_priority[2] = 1.2f; // heal
        params.health_change = 0.1f;
    }
    
    if (content_str.find("preserve") != std::string::npos) {
        params.energy_change = 0.2f;
        params.action_priority[3] = 1.4f; // rest
    }
    
    // Парсинг параметрических промтов
    // Обработка ключевых слов для определения параметров
    if (content_str.find("tea") != std::string::npos ||
        content_str.find("food") != std::string::npos ||
        content_str.find("water") != std::string::npos ||
        content_str.find("hungry") != std::string::npos) {
        
        // Увеличиваем приоритеты связанные с едой
        params.action_priority[0] = 1.5f; // feed
        params.hunger_change = -0.3f;     // Уменьшаем голод
        params.happiness_change = 0.2f;   // Увеличиваем счастье
        params.energy_change = 0.1f;      // Увеличиваем энергию
    }
    
    if (content_str.find("social") != std::string::npos ||
        content_str.find("interact") != std::string::npos ||
        content_str.find("communicate") != std::string::npos ||
        content_str.find("friend") != std::string::npos) {
        
        // Увеличиваем приоритет социальных действий
        params.action_priority[4] = 2.0f; // socialize
        params.social_change = 0.3f;      // Увеличиваем социальность
        params.happiness_change = 0.1f;   // Увеличиваем счастье
    }
    
    if (content_str.find("explore") != std::string::npos ||
        content_str.find("curious") != std::string::npos ||
        content_str.find("discover") != std::string::npos ||
        content_str.find("adventure") != std::string::npos) {
        
        // Увеличиваем приоритет исследовательских действий
        params.action_priority[5] = 2.0f; // explore
        // params.curiosity_change = 0.3f;   // УБРАНО - иначе любопытство не падает
        // params.happiness_change = 0.1f;   // УБРАНО - иначе счастье не падает
    }
    
    if (content_str.find("play") != std::string::npos ||
        content_str.find("fun") != std::string::npos ||
        content_str.find("happy") != std::string::npos ||
        content_str.find("entertain") != std::string::npos) {
        
        // Увеличиваем приоритет игровых действий
        params.action_priority[1] = 1.8f; // play
        // params.happiness_change = 0.3f;   // УБРАНО - иначе счастье не падает
        // params.energy_change = -0.1f;     // УБРАНО - используется только в action_effects
    }
    
    if (content_str.find("rest") != std::string::npos ||
        content_str.find("tired") != std::string::npos ||
        content_str.find("sleepy") != std::string::npos ||
        content_str.find("relax") != std::string::npos) {
        
        // Увеличиваем приоритет отдыха
        params.action_priority[3] = 1.7f; // rest
        // params.energy_change = 0.3f;      // УБРАНО - используется в action_effects
        // params.happiness_change = 0.1f;   // УБРАНО - иначе счастье не падает
    }
    
    if (content_str.find("cautious") != std::string::npos ||
        content_str.find("careful") != std::string::npos ||
        content_str.find("safe") != std::string::npos ||
        content_str.find("protect") != std::string::npos) {
        
        // Увеличиваем приоритет заботы о здоровье
        params.action_priority[2] = 1.6f; // heal
        // params.health_change = 0.2f;      // УБРАНО - используется в action_effects
        // params.happiness_change = 0.05f;  // УБРАНО - иначе счастье не падает
    }
    
    if (content_str.find("learn") != std::string::npos ||
        content_str.find("training") != std::string::npos ||
        content_str.find("practice") != std::string::npos ||
        content_str.find("study") != std::string::npos) {
        
        // Включаем режим обучения
        params.learning_mode = true;
        params.action_priority[1] = 1.3f; // play (для обучения)
        params.action_priority[5] = 1.3f; // explore (для обучения)
    }
    
    // Поддержка пользовательских команд из TODO списка
    if (content_str.find("feed") != std::string::npos) {
        params.action_priority[0] = 2.0f; // feed
        params.hunger_change = -0.5f;     // Уменьшаем голод
    }
    
    if (content_str.find("poop") != std::string::npos) {
        params.action_priority[0] = 1.8f; // feed (для очистки)
        // params.happiness_change = 0.2f;   // УБРАНО
        // params.health_change = 0.1f;      // УБРАНО
    }
    
    if (content_str.find("clear") != std::string::npos) {
        // params.happiness_change = 0.3f;   // УБРАНО
        // params.health_change = 0.2f;      // УБРАНО
    }
    
    if (content_str.find("heal") != std::string::npos) {
        params.action_priority[2] = 2.0f; // heal
        params.health_change = 0.5f;      // Увеличиваем здоровье
    }
    
    if (content_str.find("socialize") != std::string::npos) {
        params.action_priority[4] = 2.0f; // socialize
        params.social_change = 0.5f;      // Увеличиваем социальность
    }
    
    if (content_str.find("explore") != std::string::npos) {
        params.action_priority[5] = 2.0f; // explore
        params.curiosity_change = 0.5f;   // Увеличиваем любопытство
    }
    
    if (content_str.find("wait") != std::string::npos) {
        params.action_priority[6] = 1.5f; // wait
    }
    
    // Поддержка временных команд
    if (content_str.find("day") != std::string::npos) {
        params.action_priority[1] = 1.5f; // play
        params.action_priority[5] = 1.5f; // explore
        // params.happiness_change = 0.2f;   // УБРАНО
    }
    
    if (content_str.find("night") != std::string::npos) {
        params.action_priority[3] = 1.8f; // rest
        // params.energy_change = 0.4f;      // УБРАНО - используется в action_effects
    }
    
    // Парсинг числовых параметров
    std::istringstream iss(content_str);
    std::string word;
    
    while (iss >> word) {
        // Проверяем, есть ли числовые значения
        if (word.find_first_of("0123456789.") != std::string::npos) {
            // Можно добавить парсинг числовых значений
        }
    }
    
    return params;
}

void PromptSystems::apply_prompt_parameters(const PromptParams& params) {
    // Здесь можно реализовать логику применения параметров к системам агента
    // Например, изменение весов действий в DecisionEngine или состояний в InternalState
    // printf("Applying prompt parameters:\n");
    // printf("  hunger_change: %.3f\n", params.hunger_change);
    // printf("  happiness_change: %.3f\n", params.happiness_change);
    // printf("  health_change: %.3f\n", params.health_change);
    // printf("  energy_change: %.3f\n", params.energy_change);
    // printf("  social_change: %.3f\n", params.social_change);
    // printf("  curiosity_change: %.3f\n", params.curiosity_change);
    
    // printf("  action_priorities: \n");
    // for (int i = 0; i < 7; i++) {
    //     printf("    action %d: %.3f\n", i, params.action_priority[i]);
    // }
    
    // printf("  learning_mode: %s\n", params.learning_mode ? "true" : "false");
    // printf("  social_mode: %s\n", params.social_mode ? "true" : "false");
    // printf("  exploratory_mode: %s\n", params.exploratory_mode ? "true" : "false");
}

PromptParams PromptSystems::get_active_prompt_params() const {
    PromptParams active_params = default_params;
    
    // Иерархия приоритетов: TEMPORARY > USER_INPUT > SYSTEM_ROLE > BEHAVIORAL
    // Сначала применяем поведенческие промты (низший приоритет)
    for (const auto& pair : persistent_prompts) {
        if (pair.second.type == PROMPT_BEHAVIORAL) {
            PromptParams parsed = parse_prompt_parameters(pair.second.content.c_str());
            // Объединяем параметры (суммируем изменения)
            active_params.hunger_change += parsed.hunger_change;
            active_params.happiness_change += parsed.happiness_change;
            active_params.health_change += parsed.health_change;
            active_params.energy_change += parsed.energy_change;
            active_params.social_change += parsed.social_change;
            active_params.curiosity_change += parsed.curiosity_change;
            
            // Обновляем приоритеты действий (берем максимальное значение)
            for (int i = 0; i < 7; i++) {
                if (parsed.action_priority[i] > active_params.action_priority[i]) {
                    active_params.action_priority[i] = parsed.action_priority[i];
                }
            }
            
            // Устанавливаем флаги режимов
            if (parsed.learning_mode) active_params.learning_mode = true;
            if (parsed.social_mode) active_params.social_mode = true;
            if (parsed.exploratory_mode) active_params.exploratory_mode = true;
        }
    }
    
    // Затем применяем системные/ролевые промты
    for (const auto& pair : persistent_prompts) {
        if (pair.second.type == PROMPT_SYSTEM_ROLE) {
            PromptParams parsed = parse_prompt_parameters(pair.second.content.c_str());
            // Объединяем параметры (суммируем изменения)
            active_params.hunger_change += parsed.hunger_change;
            active_params.happiness_change += parsed.happiness_change;
            active_params.health_change += parsed.health_change;
            active_params.energy_change += parsed.energy_change;
            active_params.social_change += parsed.social_change;
            active_params.curiosity_change += parsed.curiosity_change;
            
            // Обновляем приоритеты действий (берем максимальное значение)
            for (int i = 0; i < 7; i++) {
                if (parsed.action_priority[i] > active_params.action_priority[i]) {
                    active_params.action_priority[i] = parsed.action_priority[i];
                }
            }
            
            // Устанавливаем флаги режимов
            if (parsed.learning_mode) active_params.learning_mode = true;
            if (parsed.social_mode) active_params.social_mode = true;
            if (parsed.exploratory_mode) active_params.exploratory_mode = true;
        }
    }
    
    // Затем применяем пользовательские команды
    for (const auto& pair : persistent_prompts) {
        if (pair.second.type == PROMPT_USER_INPUT) {
            PromptParams parsed = parse_prompt_parameters(pair.second.content.c_str());
            // Объединяем параметры (суммируем изменения)
            active_params.hunger_change += parsed.hunger_change;
            active_params.happiness_change += parsed.happiness_change;
            active_params.health_change += parsed.health_change;
            active_params.energy_change += parsed.energy_change;
            active_params.social_change += parsed.social_change;
            active_params.curiosity_change += parsed.curiosity_change;
            
            // Обновляем приоритеты действий (берем максимальное значение)
            for (int i = 0; i < 7; i++) {
                if (parsed.action_priority[i] > active_params.action_priority[i]) {
                    active_params.action_priority[i] = parsed.action_priority[i];
                }
            }
            
            // Устанавливаем флаги режимов
            if (parsed.learning_mode) active_params.learning_mode = true;
            if (parsed.social_mode) active_params.social_mode = true;
            if (parsed.exploratory_mode) active_params.exploratory_mode = true;
        }
    }
    
    // Обрабатываем временные промты (высший приоритет)
    uint32_t current_time = esp_timer_get_time() / 1000;
    for (const auto& pair : temporary_prompts) {
        if (pair.second.type == PROMPT_TEMPORARY && pair.second.expires > current_time) {  // Проверяем, не истек ли промт
            PromptParams parsed = parse_prompt_parameters(pair.second.content.c_str());
            // Объединяем параметры (суммируем изменения)
            active_params.hunger_change += parsed.hunger_change;
            active_params.happiness_change += parsed.happiness_change;
            active_params.health_change += parsed.health_change;
            active_params.energy_change += parsed.energy_change;
            active_params.social_change += parsed.social_change;
            active_params.curiosity_change += parsed.curiosity_change;
            
            // Обновляем приоритеты действий (берем максимальное значение)
            for (int i = 0; i < 7; i++) {
                if (parsed.action_priority[i] > active_params.action_priority[i]) {
                    active_params.action_priority[i] = parsed.action_priority[i];
                }
            }
            
            // Устанавливаем флаги режимов
            if (parsed.learning_mode) active_params.learning_mode = true;
            if (parsed.social_mode) active_params.social_mode = true;
            if (parsed.exploratory_mode) active_params.exploratory_mode = true;
        }
    }
    
    // Ограничиваем значения параметров в допустимом диапазоне
    active_params.hunger_change = std::max(-1.0f, std::min(1.0f, active_params.hunger_change));
    active_params.happiness_change = std::max(-1.0f, std::min(1.0f, active_params.happiness_change));
    active_params.health_change = std::max(-1.0f, std::min(1.0f, active_params.health_change));
    active_params.energy_change = std::max(-1.0f, std::min(1.0f, active_params.energy_change));
    active_params.social_change = std::max(-1.0f, std::min(1.0f, active_params.social_change));
    active_params.curiosity_change = std::max(-1.0f, std::min(1.0f, active_params.curiosity_change));
    
    // Логируем активные параметры для отладки
    // printf("Active prompt parameters:\n");
    // printf("  hunger_change: %.3f\n", active_params.hunger_change);
    // printf("  happiness_change: %.3f\n", active_params.happiness_change);
    // printf("  health_change: %.3f\n", active_params.health_change);
    // printf("  energy_change: %.3f\n", active_params.energy_change);
    // printf("  social_change: %.3f\n", active_params.social_change);
    // printf("  curiosity_change: %.3f\n", active_params.curiosity_change);
    
    // printf("  action_priorities: \n");
    // for (int i = 0; i < 7; i++) {
    //     printf("    action %d: %.3f\n", i, active_params.action_priority[i]);
    // }
    
    // printf("  learning_mode: %s\n", active_params.learning_mode ? "true" : "false");
    // printf("  social_mode: %s\n", active_params.social_mode ? "true" : "false");
    // printf("  exploratory_mode: %s\n", active_params.exploratory_mode ? "true" : "false");
    
    return active_params;
}

PromptParams PromptSystems::combine_params_with_priority(const std::vector<std::pair<PromptParams, float>>& params_with_weights) const {
    PromptParams combined_params = default_params;
    
    // Объединяем параметры с учетом весов
    for (const auto& param_weight_pair : params_with_weights) {
        const PromptParams& params = param_weight_pair.first;
        float weight = param_weight_pair.second;
        
        // Суммируем изменения состояний с учетом веса
        combined_params.hunger_change += params.hunger_change * weight;
        combined_params.happiness_change += params.happiness_change * weight;
        combined_params.health_change += params.health_change * weight;
        combined_params.energy_change += params.energy_change * weight;
        combined_params.social_change += params.social_change * weight;
        combined_params.curiosity_change += params.curiosity_change * weight;
        
        // Обновляем приоритеты действий (берем максимальное значение с учетом веса)
        for (int i = 0; i < 7; i++) {
            float weighted_priority = params.action_priority[i] * weight;
            if (weighted_priority > combined_params.action_priority[i]) {
                combined_params.action_priority[i] = weighted_priority;
            }
        }
        
        // Устанавливаем флаги режимов (если хотя бы один параметр имеет флаг)
        if (params.learning_mode) combined_params.learning_mode = true;
        if (params.social_mode) combined_params.social_mode = true;
        if (params.exploratory_mode) combined_params.exploratory_mode = true;
    }
    
    // Ограничиваем значения параметров в допустимом диапазоне
    combined_params.hunger_change = std::max(-1.0f, std::min(1.0f, combined_params.hunger_change));
    combined_params.happiness_change = std::max(-1.0f, std::min(1.0f, combined_params.happiness_change));
    combined_params.health_change = std::max(-1.0f, std::min(1.0f, combined_params.health_change));
    combined_params.energy_change = std::max(-1.0f, std::min(1.0f, combined_params.energy_change));
    combined_params.social_change = std::max(-1.0f, std::min(1.0f, combined_params.social_change));
    combined_params.curiosity_change = std::max(-1.0f, std::min(1.0f, combined_params.curiosity_change));
    
    // Ограничиваем приоритеты действий в допустимом диапазоне
    for (int i = 0; i < 7; i++) {
        combined_params.action_priority[i] = std::max(0.0f, std::min(2.0f, combined_params.action_priority[i]));
    }
    
    return combined_params;
}

void PromptSystems::cleanup_expired_prompts() {
    uint32_t current_time = esp_timer_get_time() / 1000;
    std::vector<std::string> expired;
    
    for (const auto& pair : temporary_prompts) {
        if (pair.second.expires <= current_time) {
            expired.push_back(pair.first);
        }
    }
    
    // Удаляем истекшие промты
    for (const auto& key : expired) {
        temporary_prompts.erase(key);
    }
}

bool PromptSystems::is_prompt_expired(const char* prompt_type) const {
    if (!prompt_type) {
        return true;
    }
    
    auto it = temporary_prompts.find(prompt_type);
    if (it != temporary_prompts.end()) {
        uint32_t current_time = esp_timer_get_time() / 1000;
        return it->second.expires <= current_time;
    }
    
    return false;
}

std::string PromptSystems::generate_combined_prompt(const float* states, const char* emotional_state,
                                                  const std::vector<std::string>* learning_recommendations) const {
    std::string result;
    
    // Используем const_cast для вызова неконстантного метода
    PromptSystems* mutable_this = const_cast<PromptSystems*>(this);
    mutable_this->cleanup_expired_prompts();
    
    // Базовые промты
    for (const auto& pair : persistent_prompts) {
        result += pair.second.content + " ";
    }
    
    // Временные промты
    uint32_t current_time = esp_timer_get_time() / 1000;
    for (const auto& pair : temporary_prompts) {
        if (pair.second.expires > current_time) {
            result += pair.second.content + " ";
        }
    }
    
    return result;
}

void PromptSystems::optimize_prompts() {
    cleanup_expired_prompts();
}

size_t PromptSystems::get_total_prompts() const {
    return persistent_prompts.size() + temporary_prompts.size();
}

void PromptSystems::handle_user_input(const char* command) {
    if (!command) return;
    
    std::string cmd = command;
    
    // Обработка составных команд
    if (cmd == "poop,clear") {
        // Устанавливаем промт для очистки
        set_prompt("user_command", "poop clear", true, 3600, PROMPT_USER_INPUT);
    } else if (cmd == "feed") {
        // Устанавливаем промт для кормления
        set_prompt("user_command", "feed", true, 3600, PROMPT_USER_INPUT);
    } else if (cmd == "poop") {
        // Устанавливаем промт для похода в туалет
        set_prompt("user_command", "poop", true, 3600, PROMPT_USER_INPUT);
    } else if (cmd == "day") {
        // Устанавливаем промт для дневного режима
        set_prompt("user_command", "day", true, 3600, PROMPT_USER_INPUT);
    } else if (cmd == "night") {
        // Устанавливаем промт для ночного режима
        set_prompt("user_command", "night", true, 3600, PROMPT_USER_INPUT);
    } else {
        // Для других команд устанавливаем как есть
        set_prompt("user_command", command, true, 3600, PROMPT_USER_INPUT);
    }
}