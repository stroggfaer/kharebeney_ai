#include "prompt_systems.h"
#include <esp_timer.h>
#include <algorithm>
#include <cstring>
#include <sstream>
#include <iostream>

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
    set_prompt("personality", "smart,efficient,adaptive");
    set_prompt("behavior", "microcontroller,optimize,preserve");
    
    // Парсим параметры базовых промтов
    PromptParams personality_params = parse_prompt_parameters("smart,efficient,adaptive");
    PromptParams behavior_params = parse_prompt_parameters("microcontroller,optimize,preserve");
    
    // Применяем параметры
    apply_prompt_parameters(personality_params);
    apply_prompt_parameters(behavior_params);
    
    printf("PromptSystems initialized\n");
}

void PromptSystems::set_prompt(const char* prompt_type, const char* content, bool temporary, uint32_t duration) {
    if (!prompt_type || !content) {
        return;
    }
    
    if (temporary) {
        TemporaryPrompt prompt;
        prompt.content = content;
        prompt.expires = (esp_timer_get_time() / 1000) + duration;
        // Поле parameters инициализируется пустым значением по умолчанию
        
        temporary_prompts[prompt_type] = prompt;
        
        printf("Temporary prompt set: %s\n", prompt_type);
    } else {
        prompts[prompt_type] = content;
        
        // Ограничиваем количество постоянных промтов
        if (prompts.size() > max_prompts) {
            // Удаляем первый элемент (простая реализация)
            auto it = prompts.begin();
            if (it != prompts.end()) {
                prompts.erase(it);
            }
        }
        
        printf("Persistent prompt set: %s\n", prompt_type);
    }
}

void PromptSystems::unset_prompt(const char* prompt_type) {
    if (prompt_type) {
        prompts.erase(prompt_type);
        temporary_prompts.erase(prompt_type);
        printf("Prompt removed: %s\n", prompt_type);
    }
}

std::string PromptSystems::get_prompt(const char* prompt_type) const {
    if (!prompt_type) {
        return "";
    }
    
    auto it = prompts.find(prompt_type);
    if (it != prompts.end()) {
        return it->second;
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
    
    return prompts.find(prompt_type) != prompts.end() || 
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
    // Обработка параметрических промтов
    if (content_str.find("smart") != std::string::npos) {
        params.happiness_change = 0.1f;
        params.curiosity_change = 0.2f;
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
        params.curiosity_change = 0.3f;   // Увеличиваем любопытство
        params.happiness_change = 0.1f;   // Увеличиваем счастье
    }
    
    if (content_str.find("play") != std::string::npos ||
        content_str.find("fun") != std::string::npos ||
        content_str.find("happy") != std::string::npos ||
        content_str.find("entertain") != std::string::npos) {
        
        // Увеличиваем приоритет игровых действий
        params.action_priority[1] = 1.8f; // play
        params.happiness_change = 0.3f;   // Увеличиваем счастье
        params.energy_change = -0.1f;     // Уменьшаем энергию (пока не используется)
    }
    
    if (content_str.find("rest") != std::string::npos ||
        content_str.find("tired") != std::string::npos ||
        content_str.find("sleepy") != std::string::npos ||
        content_str.find("relax") != std::string::npos) {
        
        // Увеличиваем приоритет отдыха
        params.action_priority[3] = 1.7f; // rest
        params.energy_change = 0.3f;      // Увеличиваем энергию
        params.happiness_change = 0.1f;   // Увеличиваем счастье
    }
    
    if (content_str.find("cautious") != std::string::npos ||
        content_str.find("careful") != std::string::npos ||
        content_str.find("safe") != std::string::npos ||
        content_str.find("protect") != std::string::npos) {
        
        // Увеличиваем приоритет заботы о здоровье
        params.action_priority[2] = 1.6f; // heal
        params.health_change = 0.2f;      // Увеличиваем здоровье
        params.happiness_change = 0.05f;  // Увеличиваем счастье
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
    printf("Applying prompt parameters:\n");
    printf("  hunger_change: %.3f\n", params.hunger_change);
    printf("  happiness_change: %.3f\n", params.happiness_change);
    printf("  health_change: %.3f\n", params.health_change);
    printf("  energy_change: %.3f\n", params.energy_change);
    printf("  social_change: %.3f\n", params.social_change);
    printf("  curiosity_change: %.3f\n", params.curiosity_change);
    
    printf("  action_priorities: \n");
    for (int i = 0; i < 7; i++) {
        printf("    action %d: %.3f\n", i, params.action_priority[i]);
    }
    
    printf("  learning_mode: %s\n", params.learning_mode ? "true" : "false");
    printf("  social_mode: %s\n", params.social_mode ? "true" : "false");
    printf("  exploratory_mode: %s\n", params.exploratory_mode ? "true" : "false");
}

PromptParams PromptSystems::get_active_prompt_params() const {
    PromptParams active_params = default_params;
    
    // Собираем параметры из всех постоянных промтов
    for (const auto& pair : prompts) {
        PromptParams parsed = parse_prompt_parameters(pair.second.c_str());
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
    
    // Обрабатываем временные промты
    uint32_t current_time = esp_timer_get_time() / 1000;
    for (const auto& pair : temporary_prompts) {
        if (pair.second.expires > current_time) {  // Проверяем, не истек ли промт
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
    printf("Active prompt parameters:\n");
    printf("  hunger_change: %.3f\n", active_params.hunger_change);
    printf("  happiness_change: %.3f\n", active_params.happiness_change);
    printf("  health_change: %.3f\n", active_params.health_change);
    printf("  energy_change: %.3f\n", active_params.energy_change);
    printf("  social_change: %.3f\n", active_params.social_change);
    printf("  curiosity_change: %.3f\n", active_params.curiosity_change);
    
    printf("  action_priorities: \n");
    for (int i = 0; i < 7; i++) {
        printf("    action %d: %.3f\n", i, active_params.action_priority[i]);
    }
    
    printf("  learning_mode: %s\n", active_params.learning_mode ? "true" : "false");
    printf("  social_mode: %s\n", active_params.social_mode ? "true" : "false");
    printf("  exploratory_mode: %s\n", active_params.exploratory_mode ? "true" : "false");
    
    return active_params;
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
    for (const auto& pair : prompts) {
        result += pair.second + " ";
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
    return prompts.size() + temporary_prompts.size();
}