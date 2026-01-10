#include "learning_system.h"
#include <esp_timer.h>
#include <algorithm>
#include <cstring>
#include <cmath>
#include "simple_logger.h"

const char* LearningSystem::TAG = "LearningSystem";

LearningSystem::LearningSystem() :
    experience_points(0),
    learning_level(1),
    total_actions(0),
    successful_actions(0),
    max_history(MAX_SUCCESS_HISTORY),
    learning_rate(LEARNING_RATE),
    skill_decay_rate(SKILL_DECAY_RATE),
    last_update(esp_timer_get_time() / 1000)
{
    // Инициализация навыков
    skills[0] = 0.5f; // problem_solving
    skills[1] = 0.5f; // social_interaction
    skills[2] = 0.5f; // emotional_intelligence
    skills[3] = 0.5f; // creativity
    skills[4] = 0.5f; // adaptability
    skills[5] = 0.5f; // memory
    skills[6] = 0.5f; // attention
    skills[7] = 0.5f; // patience

    LOG_INFO("LearningSystem initialized");
}

void LearningSystem::update() {
    uint32_t current_time = esp_timer_get_time() / 1000;
    uint32_t time_delta = current_time - last_update;

    // Затухание навыков
    for (int i = 0; i < 8; ++i) {
        if (skills[i] > 0.1f) {
            skills[i] = std::max(0.1f, skills[i] - skill_decay_rate * time_delta / 1000.0f);
        }
    }

    // Ограничиваем историю
    if (success_history.size() > max_history) {
        success_history.erase(success_history.begin(), success_history.end() - max_history);
    }

    last_update = current_time;
}

void LearningSystem::learn_from_experience(const char* action, bool success, const float* pre_states, const float* post_states) {
    // Анализируем успех на основе изменения состояний, если доступны
    bool actual_success = success;
    if (pre_states && post_states) {
        actual_success = analyze_success(action, pre_states, post_states);
    }

    total_actions++;
    if (actual_success) successful_actions++;

    float exp_gain = calculate_experience_gain(action, actual_success, pre_states);
    experience_points += (uint32_t)exp_gain;

    update_skills(action, actual_success);
    check_level_up();

    SuccessRecord record;
    record.action = action;
    record.success = actual_success;
    record.timestamp = esp_timer_get_time() / 1000;
    record.experience_gain = exp_gain;

    success_history.push_back(record);

    // Ограничиваем размер истории для экономии памяти
    if (success_history.size() > max_history) {
        success_history.erase(success_history.begin());
    }

    // Логируем результат для отладки
    LOG_DEBUG("Learning: action=%s, success=%d, exp=+%.2f", action, actual_success, exp_gain);
    
    // Добавляем логирование для анализа успеха
    if (pre_states && post_states) {
        LOG_DEBUG("Success analysis for action %s: pre_hunger=%.2f, post_hunger=%.2f, pre_health=%.2f, post_health=%.2f",
                  action, pre_states[0], post_states[0], pre_states[1], post_states[1]);
        
        // ДОБАВЛЕННЫЙ ЛОГ: детальное отслеживание изменений состояний
        for (int i = 0; i < 6; i++) {
            float change = post_states[i] - pre_states[i];
            if (fabsf(change) > 0.01f) { // Логируем только значимые изменения
                const char* state_names[] = {"hunger", "happiness", "health", "energy", "social", "curiosity"};
                LOG_DEBUG("State change: %s %.3f -> %.3f (%+.3f)", state_names[i], pre_states[i], post_states[i], change);
            }
        }
    }
}

float LearningSystem::calculate_experience_gain(const char* action, bool success, const float* context) const {
    float base_exp = 1.0f;

    // Множители для разных действий
    float multipliers[] = {1.2f, 1.5f, 1.3f, 1.1f, 0.8f, 0.5f}; // play, learn, explore, socialize, rest, wait
    const char* actions[] = {"play", "learn", "explore", "socialize", "rest", "wait"};

    for (size_t i = 0; i < sizeof(actions)/sizeof(actions[0]); ++i) {
        if (strcmp(action, actions[i]) == 0) {
            base_exp *= multipliers[i];
            break;
        }
    }

    if (success) base_exp *= 1.5f;

    if (context && context[0] < 0.5f) base_exp *= 1.2f; // бонус за сложность

    return base_exp * learning_rate;
}

void LearningSystem::update_skills(const char* action, bool success) {
    // Маппинг действий на навыки
    const char* action_skill_map[][3] = {
        {"play", "creativity", "attention"},
        {"learn", "problem_solving", "memory"},
        {"explore", "curiosity", "adaptability"},
        {"socialize", "social_interaction", "emotional_intelligence"},
        {"rest", "patience", "emotional_intelligence"},
        {"wait", "patience", "attention"}
    };

    // const char* skill_names[] = {"creativity", "attention", "problem_solving", "memory",
    //                             "curiosity", "adaptability", "social_interaction", "emotional_intelligence",
    //                             "patience"}; // Not used

    int skill_indices[][2] = {
        {3, 6}, // play: creativity, attention
        {0, 5}, // learn: problem_solving, memory
        {4, 4}, // explore: curiosity, adaptability (curiosity не в skills, используем adaptability)
        {1, 2}, // socialize: social_interaction, emotional_intelligence
        {7, 2}, // rest: patience, emotional_intelligence
        {7, 6}  // wait: patience, attention
    };

    for (size_t i = 0; i < sizeof(action_skill_map)/sizeof(action_skill_map[0]); ++i) {
        if (strcmp(action, action_skill_map[i][0]) == 0) {
            float skill_gain = success ? 0.01f : 0.005f;
            skills[skill_indices[i][0]] = std::min(1.0f, skills[skill_indices[i][0]] + skill_gain);
            skills[skill_indices[i][1]] = std::min(1.0f, skills[skill_indices[i][1]] + skill_gain);
            break;
        }
    }
}

void LearningSystem::check_level_up() {
    uint32_t required_exp = learning_level * 100;

    if (experience_points >= required_exp) {
        learning_level++;
        LOG_INFO("Learning level up! New level=%u", (unsigned int)learning_level);

        // Бонус за уровень
        for (int i = 0; i < 8; ++i) {
            skills[i] = std::min(1.0f, skills[i] + 0.05f);
        }
    }
}

std::vector<std::string> LearningSystem::get_recommendations() const {
    std::vector<std::string> recommendations;

    for (int i = 0; i < 8; ++i) {
        if (skills[i] < 0.3f) {
            const char* skill_names[] = {"problem_solving", "social_interaction", "emotional_intelligence",
                                        "creativity", "adaptability", "memory", "attention", "patience"};
            recommendations.push_back(std::string("Develop skill: ") + skill_names[i]);
        } else if (skills[i] > 0.8f) {
            const char* skill_names[] = {"problem_solving", "social_interaction", "emotional_intelligence",
                                        "creativity", "adaptability", "memory", "attention", "patience"};
            recommendations.push_back(std::string("Skill ") + skill_names[i] + " is well developed");
        }
    }

    if (experience_points < 100) {
        recommendations.push_back("Experiment more");
    }

    return recommendations;
}

LearningInsights LearningSystem::get_insights() const {
    LearningInsights insights;

    if (!success_history.empty()) {
        std::unordered_map<std::string, std::pair<int, int>> action_stats;

        for (const auto& record : success_history) {
            action_stats[record.action].first++; // total
            if (record.success) action_stats[record.action].second++; // success
        }

        for (const auto& pair : action_stats) {
            float success_rate = (float)pair.second.second / pair.second.first;
            if (success_rate > 0.7f) {
                insights.best_actions.push_back(pair.first + " (" + std::to_string(success_rate) + ")");
            } else if (success_rate < 0.3f) {
                insights.worst_actions.push_back(pair.first + " (" + std::to_string(success_rate) + ")");
            }
        }
    }

    return insights;
}

void LearningSystem::get_status(uint32_t* level, uint32_t* exp, const float** skills_ptr,
                               uint32_t* total, uint32_t* successful, float* success_rate) const {
    *level = learning_level;
    *exp = experience_points;
    *skills_ptr = skills;
    *total = total_actions;
    *successful = successful_actions;
    *success_rate = total_actions > 0 ? (float)successful_actions / total_actions : 0.0f;
}

void LearningSystem::optimize_learning() {
    if (total_actions > 10) {
        float success_rate = (float)successful_actions / total_actions;

        if (success_rate < 0.3f) {
            learning_rate = std::min(0.02f, learning_rate * 1.1f);
            LOG_INFO("Increased learning rate due to low success rate=%.2f", success_rate);
        } else if (success_rate > 0.8f) {
            learning_rate = std::max(0.005f, learning_rate * 0.9f);
            LOG_INFO("Decreased learning rate due to high success rate=%.2f", success_rate);
        }
    }

    if (success_history.size() > max_history) {
        success_history.erase(success_history.begin(), success_history.end() - max_history);
    }
}

size_t LearningSystem::serialize(uint8_t* buffer, size_t buffer_size) const {
    size_t required_size = sizeof(uint32_t) * 4 + sizeof(float) * 8 +
                          success_history.size() * (sizeof(uint32_t) * 2 + 1 + 20 + sizeof(float));

    if (!buffer) {
        LOG_KHAREBENEY_ERROR(KHAREBENEY_ERROR_NULL_POINTER, "LearningSystem serialize - null buffer");
        return 0;
    }

    if (buffer_size < required_size) {
        LOG_KHAREBENEY_ERROR(KHAREBENEY_ERROR_INSUFFICIENT_BUFFER, "LearningSystem serialize - insufficient buffer size");
        return 0;
    }

    uint8_t* ptr = buffer;

    if (ptr + sizeof(uint32_t) * 4 + sizeof(float) * 8 + sizeof(uint32_t) > buffer + buffer_size) {
        LOG_KHAREBENEY_ERROR(KHAREBENEY_ERROR_BUFFER_OVERFLOW, "LearningSystem serialize - buffer overflow when writing basic data");
        return 0;
    }

    memcpy(ptr, &experience_points, sizeof(uint32_t));
    ptr += sizeof(uint32_t);
    memcpy(ptr, &learning_level, sizeof(uint32_t));
    ptr += sizeof(uint32_t);
    memcpy(ptr, &total_actions, sizeof(uint32_t));
    ptr += sizeof(uint32_t);
    memcpy(ptr, &successful_actions, sizeof(uint32_t));
    ptr += sizeof(uint32_t);

    memcpy(ptr, skills, sizeof(float) * 8);
    ptr += sizeof(float) * 8;

    uint32_t history_size = success_history.size();
    memcpy(ptr, &history_size, sizeof(uint32_t));
    ptr += sizeof(uint32_t);

    for (const auto& record : success_history) {
        if (ptr + sizeof(uint32_t) + 1 + 1 + 20 + sizeof(float) > buffer + buffer_size) {
            LOG_KHAREBENEY_ERROR(KHAREBENEY_ERROR_BUFFER_OVERFLOW, "LearningSystem serialize - buffer overflow during history serialization");
            return 0;
        }
        
        uint32_t timestamp = record.timestamp;
        uint8_t success = record.success ? 1 : 0;
        uint8_t action_len = std::min((size_t)19, record.action.length());

        memcpy(ptr, &timestamp, sizeof(uint32_t));
        ptr += sizeof(uint32_t);
        memcpy(ptr, &success, sizeof(uint8_t));
        ptr += sizeof(uint8_t);
        memcpy(ptr, &action_len, sizeof(uint8_t));
        ptr += sizeof(uint8_t);
        memcpy(ptr, record.action.c_str(), action_len);
        ptr += action_len;
        memcpy(ptr, &record.experience_gain, sizeof(float));
        ptr += sizeof(float);
    }

    return ptr - buffer;
}

bool LearningSystem::deserialize(const uint8_t* buffer, size_t buffer_size) {
    if (!buffer) {
        LOG_KHAREBENEY_ERROR(KHAREBENEY_ERROR_NULL_POINTER, "LearningSystem deserialize - null buffer");
        return false;
    }
    
    if (buffer_size < sizeof(uint32_t) * 5 + sizeof(float) * 8) {
        LOG_KHAREBENEY_ERROR(KHAREBENEY_ERROR_INSUFFICIENT_BUFFER, "LearningSystem deserialize - insufficient buffer size");
        return false;
    }

    const uint8_t* ptr = buffer;

    if (ptr + sizeof(uint32_t) * 4 + sizeof(float) * 8 + sizeof(uint32_t) > buffer + buffer_size) {
        LOG_KHAREBENEY_ERROR(KHAREBENEY_ERROR_BUFFER_UNDERFLOW, "LearningSystem deserialize - buffer underflow when reading basic data");
        return false;
    }

    memcpy(&experience_points, ptr, sizeof(uint32_t));
    ptr += sizeof(uint32_t);
    memcpy(&learning_level, ptr, sizeof(uint32_t));
    ptr += sizeof(uint32_t);
    memcpy(&total_actions, ptr, sizeof(uint32_t));
    ptr += sizeof(uint32_t);
    memcpy(&successful_actions, ptr, sizeof(uint32_t));
    ptr += sizeof(uint32_t);

    memcpy(skills, ptr, sizeof(float) * 8);
    ptr += sizeof(float) * 8;

    uint32_t history_size;
    memcpy(&history_size, ptr, sizeof(uint32_t));
    ptr += sizeof(uint32_t);

    success_history.clear();
    success_history.reserve(std::min((uint32_t)max_history, history_size));

    for (uint32_t i = 0; i < history_size && i < max_history; ++i) {
        if (ptr + sizeof(uint32_t) + 2 + sizeof(float) > buffer + buffer_size) {
            LOG_KHAREBENEY_ERROR(KHAREBENEY_ERROR_BUFFER_UNDERFLOW, "LearningSystem deserialize - buffer underflow during history deserialization");
            return false;
        }

        SuccessRecord record;
        memcpy(&record.timestamp, ptr, sizeof(uint32_t));
        ptr += sizeof(uint32_t);

        uint8_t success;
        memcpy(&success, ptr, sizeof(uint8_t));
        ptr += sizeof(uint8_t);
        record.success = success != 0;

        uint8_t action_len;
        memcpy(&action_len, ptr, sizeof(uint8_t));
        ptr += sizeof(uint8_t);

        if (ptr + action_len + sizeof(float) > buffer + buffer_size) {
            LOG_KHAREBENEY_ERROR(KHAREBENEY_ERROR_BUFFER_UNDERFLOW, "LearningSystem deserialize - buffer underflow when reading action data");
            return false;
        }

        char action_buf[20] = {0};
        memcpy(action_buf, ptr, action_len);
        ptr += action_len;
        record.action = action_buf;

        memcpy(&record.experience_gain, ptr, sizeof(float));
        ptr += sizeof(float);

        success_history.push_back(record);
    }

    return true;
}

bool LearningSystem::analyze_success(const char* action, const float* pre_states, const float* post_states) const {
    // Анализируем, улучшилось ли состояние после действия
    if (!pre_states || !post_states) return false;

    // ДОБАВЛЕННЫЙ ЛОГ: логируем анализ успеха
    LOG_DEBUG("ANALYZE SUCCESS: action=%s", action);
    LOG_DEBUG("ANALYZE SUCCESS: pre_states: hunger=%.3f, happiness=%.3f, health=%.3f, energy=%.3f, social=%.3f, curiosity=%.3f",
              pre_states[0], pre_states[1], pre_states[2], pre_states[3], pre_states[4], pre_states[5]);
    LOG_DEBUG("ANALYZE SUCCESS: post_states: hunger=%.3f, happiness=%.3f, health=%.3f, energy=%.3f, social=%.3f, curiosity=%.3f",
              post_states[0], post_states[1], post_states[2], post_states[3], post_states[4], post_states[5]);

    // Определяем ожидаемый эффект действия
    if (strcmp(action, "feed") == 0) {
        // Ожидаем улучшение голодного состояния (уменьшение Hunger)
        float hunger_change = post_states[0] - pre_states[0];
        bool success = hunger_change < -0.05f; // hunger уменьшился
        LOG_DEBUG("ANALYZE SUCCESS: feed action - hunger change=%.3f, success=%d", hunger_change, success);
        
        // ДОБАВЛЕННАЯ ПРОВЕРКА: если Hunger увеличился, это ошибка!
        if (hunger_change > 0.01f) {
            LOG_ERROR("ANALYZE SUCCESS: CRITICAL ERROR - Hunger increased after feed action! change=%.3f", hunger_change);
        }
        
        return success;
    } else if (strcmp(action, "heal") == 0) {
        // Ожидаем улучшение здоровья
        float health_change = post_states[1] - pre_states[1];
        bool success = health_change > 0.05f; // health увеличился
        LOG_DEBUG("ANALYZE SUCCESS: heal action - health change=%.3f, success=%d", health_change, success);
        return success;
    } else if (strcmp(action, "rest") == 0) {
        // Ожидаем восстановление энергии
        float energy_change = post_states[2] - pre_states[2];
        bool success = energy_change > 0.05f; // energy увеличился
        LOG_DEBUG("ANALYZE SUCCESS: rest action - energy change=%.3f, success=%d", energy_change, success);
        
        // ДОБАВЛЕННАЯ ПРОВЕРКА: если Energy увеличился слишком сильно, это может быть ошибкой
        if (energy_change > 0.15f) {
            LOG_ERROR("ANALYZE SUCCESS: CRITICAL ERROR - Energy increased too much after rest action! change=%.3f", energy_change);
        }
        
        return success;
    } else if (strcmp(action, "play") == 0) {
        // Ожидаем улучшение счастья
        float happiness_change = post_states[3] - pre_states[3];
        bool success = happiness_change > 0.05f; // happiness увеличился
        LOG_DEBUG("ANALYZE SUCCESS: play action - happiness change=%.3f, success=%d", happiness_change, success);
        return success;
    } else if (strcmp(action, "socialize") == 0) {
        // Ожидаем улучшение социального состояния
        float social_change = post_states[4] - pre_states[4];
        bool success = social_change > 0.05f; // social увеличился
        LOG_DEBUG("ANALYZE SUCCESS: socialize action - social change=%.3f, success=%d", social_change, success);
        return success;
    } else if (strcmp(action, "explore") == 0) {
        // Ожидаем улучшение любопытства
        float curiosity_change = post_states[5] - pre_states[5];
        bool success = curiosity_change > 0.05f; // curiosity увеличился
        LOG_DEBUG("ANALYZE SUCCESS: explore action - curiosity change=%.3f, success=%d", curiosity_change, success);
        return success;
    } else {
        // Для других действий анализируем общий баланс положительных изменений
        int positive_changes = 0;
        int negative_changes = 0;

        for (int i = 0; i < 6; i++) {
            float change = post_states[i] - pre_states[i];
            if (change > 0.05f) positive_changes++;
            else if (change < -0.05f) negative_changes++;
        }

        bool success = positive_changes >= negative_changes;
        LOG_DEBUG("ANALYZE SUCCESS: other action - positive=%d, negative=%d, success=%d", positive_changes, negative_changes, success);
        return success;
    }
}

bool LearningSystem::validate_state() const {
    // Проверяем целочисленные значения
    if (!validate_uint32_range(experience_points, 100000)) { // Максимум 1000 очков опыта
        printf("Validation error: experience_points out of range: %u\n", (unsigned int)experience_points);
        return false;
    }
    
    if (!validate_uint32_range(learning_level, 1000)) { // Максимум 1000 уровень
        printf("Validation error: learning_level out of range: %u\n", (unsigned int)learning_level);
        return false;
    }
    
    if (!validate_uint32_range(total_actions, 1000000)) { // Максимум 10000 действий
        printf("Validation error: total_actions out of range: %u\n", (unsigned int)total_actions);
        return false;
    }
    
    if (!validate_uint32_range(successful_actions, total_actions)) { // Успешных действий не может быть больше общего количества
        printf("Validation error: successful_actions exceeds total_actions: %u > %u\n",
               (unsigned int)successful_actions, (unsigned int)total_actions);
        return false;
    }
    
    if (!validate_uint32_range(max_history, 10000)) { // Максимум 10000 записей в истории
        printf("Validation error: max_history out of range: %u\n", (unsigned int)max_history);
        return false;
    }
    
    // Проверяем значения с плавающей точкой
    if (!validate_float_range(learning_rate, 0.0f, 1.0f)) {
        printf("Validation error: learning_rate out of range: %f\n", learning_rate);
        return false;
    }
    
    if (!validate_float_range(skill_decay_rate, 0.0f, 1.0f)) {
        printf("Validation error: skill_decay_rate out of range: %f\n", skill_decay_rate);
        return false;
    }
    
    // Проверяем навыки
    for (int i = 0; i < 8; i++) {
        if (!validate_float_range(skills[i], 0.0f, 1.0f)) {
            printf("Validation error: skill[%d] out of range: %f\n", i, skills[i]);
            return false;
        }
        
        // Проверяем, что значение не является NaN
        if (skills[i] != skills[i]) {
            printf("Validation error: skill[%d] is NaN\n", i);
            return false;
        }
    }
    
    // Проверяем историю успехов
    if (success_history.size() > max_history) {
        printf("Validation error: success_history size exceeds max_history: %zu > %u\n",
               success_history.size(), (unsigned int)max_history);
        return false;
    }
    
    // Проверяем каждую запись в истории
    for (const auto& record : success_history) {
        if (!validate_float_range(record.experience_gain, 0.0f, 100.0f)) { // Максимальный опыт за действие 100
            printf("Validation error: experience_gain in history out of range: %f\n", record.experience_gain);
            return false;
        }
        
        if (!validate_uint32_range(record.timestamp, 100000)) { // Максимальное значение времени
            printf("Validation error: timestamp in history out of range: %u\n", (unsigned int)record.timestamp);
            return false;
        }
    }
    
    return true;
}