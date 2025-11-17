#include "agentTest.h"
#include "kharebeney_agent.h"
#include "prompt_systems.h"
#include <esp_timer.h>
#include <cstdio>
#include <vector>
#include <string>

// Метод для многоуровневого тестирования
void AgentTest::runMultiLevelTest(KharebeneyAgent* agent) {
    printf("\n[%s] ЗАПУСК МНОГОУРОВНЕВОГО ТЕСТИРОВАНИЯ:\n", TAG);

    if (!agent) {
        printf("[%s] ERROR: Agent is null\n", TAG);
        return;
    }

    // Уровень 1: Базовое тестирование системы промтов
    printf("\n[%s] Уровень 1: Базовое тестирование\n", TAG);
    testPromptSystem(agent);

    // Уровень 2: Тестирование влияния промтов на поведение
    printf("\n[%s] Уровень 2: Тестирование влияния на поведение\n", TAG);
    testPromptInfluenceOnBehavior(agent);

    // Уровень 3: Комплексное тестирование с логированием
    printf("\n[%s] Уровень 3: Комплексное тестирование\n", TAG);
    testLoggingSystem(agent);

    printf("\n[%s] МНОГОУРОВНЕВОЕ ТЕСТИРОВАНИЕ ЗАВЕРШЕНО\n", TAG);
}

const char* AgentTest::TAG = "AgentTest";

void AgentTest::runAllTests(KharebeneyAgent* agent) {
    if (!agent) {
        printf("[%s] ERROR: Agent is null\n", TAG);
        return;
        testPromptSystem(agent);
        testPromptInfluenceOnBehavior(agent);
        testLoggingSystem(agent);
    
        printf("\n=== ЗАВЕРШЕНИЕ ДИАГНОСТИКИ СИСТЕМЫ ПРОМТОВ ===\n");
    }

    printf("\n=== НАЧАЛО ДИАГНОСТИКИ СИСТЕМЫ ПРОМТОВ ===\n");
    
    testPromptSystem(agent);
    testPromptInfluenceOnBehavior(agent);
    testLoggingSystem(agent);

    printf("\n=== ЗАВЕРШЕНИЕ ДИАГНОСТИКИ СИСТЕМЫ ПРОМТОВ ===\n");
}

    
void AgentTest::testPromptSystem(KharebeneyAgent* agent) {
    printf("\n[%s] ТЕСТИРОВАНИЕ СИСТЕМЫ ПРОМТОВ:\n", TAG);

    if (!agent) {
        printf("[%s] ERROR: Agent is null\n", TAG);
        return;
    }

    // Получаем ссылку на систему промтов
    PromptSystems& prompt_system = agent->get_prompt_system();

    // Тест 1: Проверка начального состояния системы промтов
    printf("[%s] Тест 1: Проверка начального состояния системы промтов\n", TAG);
    size_t initial_prompts_count = prompt_system.get_total_prompts();
    printf("[%s] Начальное количество промтов: %zu\n", TAG, initial_prompts_count);

    // Тест 2: Установка постоянного промта
    printf("[%s] Тест 2: Установка постоянного промта\n", TAG);
    prompt_system.set_prompt("test_behavior", "test,behavior,parameters", false, 3600, PROMPT_BEHAVIORAL);
    printf("[%s] Установлен постоянный промт 'test_behavior'\n", TAG);
    std::string test_prompt = prompt_system.get_prompt("test_behavior");
    printf("[%s] Полученный промт: '%s'\n", TAG, test_prompt.c_str());
    if (prompt_system.has_prompt("test_behavior")) {
        printf("[%s] OK: Постоянный промт успешно установлен и найден\n", TAG);
    } else {
        printf("[%s] ERROR: Постоянный промт не найден\n", TAG);
    }

    // Тест 3: Установка временного промта
    printf("[%s] Тест 3: Установка временного промта\n", TAG);
    prompt_system.set_prompt("temp_test", "temporary,prompt,parameters", true, 3600, PROMPT_TEMPORARY);
    printf("[%s] Установлен временный промт 'temp_test'\n", TAG);
    std::string temp_prompt = prompt_system.get_prompt("temp_test");
    printf("[%s] Полученный временный промт: '%s'\n", TAG, temp_prompt.c_str());
    if (prompt_system.has_prompt("temp_test")) {
        printf("[%s] OK: Временный промт успешно установлен и найден\n", TAG);
    } else {
        printf("[%s] ERROR: Временный промт не найден\n", TAG);
    }

    // Тест 4: Проверка параметров промта
    printf("[%s] Тест 4: Проверка параметров промта\n", TAG);
    PromptParams params = prompt_system.parse_prompt_parameters("smart,efficient,adaptive");
    printf("[%s] Параметры промта 'smart,efficient,adaptive':\n", TAG);
    printf(" hunger_change: %.3f\n", params.hunger_change);
    printf("  happiness_change: %.3f\n", params.happiness_change);
    printf(" health_change: %.3f\n", params.health_change);
    printf("  energy_change: %.3f\n", params.energy_change);
    printf(" social_change: %.3f\n", params.social_change);
    printf("  curiosity_change: %.3f\n", params.curiosity_change);
    printf(" learning_mode: %s\n", params.learning_mode ? "true" : "false");
    printf("  social_mode: %s\n", params.social_mode ? "true" : "false");
    printf("  exploratory_mode: %s\n", params.exploratory_mode ? "true" : "false");

    // Тест 5: Применение параметров промта
    printf("[%s] Тест 5: Применение параметров промта\n", TAG);
    prompt_system.apply_prompt_parameters(params);
    printf("[%s] Параметры промта успешно применены\n", TAG);

    // Тест 6: Получение активных параметров промтов
    printf("[%s] Тест 6: Получение активных параметров промтов\n", TAG);
    PromptParams active_params = prompt_system.get_active_prompt_params();
    printf("[%s] Активные параметры промтов:\n", TAG);
    printf("  hunger_change: %.3f\n", active_params.hunger_change);
    printf("  happiness_change: %.3f\n", active_params.happiness_change);
    printf("  health_change: %.3f\n", active_params.health_change);
    printf("  energy_change: %.3f\n", active_params.energy_change);
    printf(" social_change: %.3f\n", active_params.social_change);
    printf(" curiosity_change: %.3f\n", active_params.curiosity_change);
    printf("  learning_mode: %s\n", active_params.learning_mode ? "true" : "false");
    printf("  social_mode: %s\n", active_params.social_mode ? "true" : "false");
    printf("  exploratory_mode: %s\n", active_params.exploratory_mode ? "true" : "false");

    // Тест 7: Проверка иерархии приоритетов промтов
    printf("[%s] Тест 7: Проверка иерархии приоритетов промтов\n", TAG);
    prompt_system.set_prompt("system_role", "system,role,priority", false, 3600, PROMPT_SYSTEM_ROLE);
    prompt_system.set_prompt("user_input", "user,input,priority", false, 3600, PROMPT_USER_INPUT);
    printf("[%s] Установлены промты с разными типами приоритетов\n", TAG);
    size_t total_prompts = prompt_system.get_total_prompts();
    printf("[%s] Общее количество промтов после всех установок: %zu\n", TAG, total_prompts);

    // Тест 8: Обработка пользовательского ввода
    printf("[%s] Тест 8: Обработка пользовательского ввода\n", TAG);
    prompt_system.handle_user_input("feed");
    printf("[%s] Обработана команда 'feed'\n", TAG);
    prompt_system.handle_user_input("play");
    printf("[%s] Обработана команда 'play'\n", TAG);

    // Тест 9: Удаление промта
    printf("[%s] Тест 9: Удаление промта\n", TAG);
    prompt_system.unset_prompt("test_behavior");
    if (!prompt_system.has_prompt("test_behavior")) {
        printf("[%s] OK: Постоянный промт успешно удален\n", TAG);
    } else {
        printf("[%s] ERROR: Постоянный промт не удален\n", TAG);
    }

    // Тест 10: Генерация комбинированного промта
    printf("[%s] Тест 10: Генерация комбинированного промта\n", TAG);
    std::string combined_prompt = prompt_system.generate_combined_prompt(nullptr, nullptr);
    printf("[%s] Сгенерированный комбинированный промт: '%s'\n", TAG, combined_prompt.c_str());

    printf("[%s] ТЕСТИРОВАНИЕ СИСТЕМЫ ПРОМТОВ ЗАВЕРШЕНО\n", TAG);
}

void AgentTest::testPromptInfluenceOnBehavior(KharebeneyAgent* agent) {
    printf("\n[%s] ТЕСТИРОВАНИЕ ВЛИЯНИЯ ПРОМТОВ НА ПОВЕДЕНИЕ:\n", TAG);

    if (!agent) {
        printf("[%s] ERROR: Agent is null\n", TAG);
        return;
    }

    // Получаем ссылку на систему промтов
    PromptSystems& prompt_system = agent->get_prompt_system();

    // Тест 1: Установка промта, влияющего на поведение
    printf("[%s] Тест 1: Установка промта, влияющего на поведение\n", TAG);
    prompt_system.set_prompt("behavior_test", "smart,efficient,adaptive", false, 3600, PROMPT_BEHAVIORAL);
    printf("[%s] Установлен промт 'behavior_test' с параметрами 'smart,efficient,adaptive'\n", TAG);

    // Получаем параметры и проверяем их влияние
    PromptParams behavior_params = prompt_system.parse_prompt_parameters("smart,efficient,adaptive");
    printf("[%s] Параметры поведенческого промта:\n", TAG);
    printf("  curiosity_change: %.3f\n", behavior_params.curiosity_change);
    printf("  happiness_change: %.3f\n", behavior_params.happiness_change);
    printf("  action_priority[5] (explore): %.3f\n", behavior_params.action_priority[5]);

    // Тест 2: Установка промта, влияющего на приоритеты действий
    printf("[%s] Тест 2: Установка промта, влияющего на приоритеты действий\n", TAG);
    prompt_system.set_prompt("priority_test", "explore,curious,discover", false, 3600, PROMPT_BEHAVIORAL);
    printf("[%s] Установлен промт 'priority_test' с параметрами 'explore,curious,discover'\n", TAG);

    PromptParams priority_params = prompt_system.parse_prompt_parameters("explore,curious,discover");
    printf("[%s] Параметры приоритетного промта:\n", TAG);
    printf("  curiosity_change: %.3f\n", priority_params.curiosity_change);
    printf("  action_priority[5] (explore): %.3f\n", priority_params.action_priority[5]);

    // Тест 3: Проверка комбинации промтов
    printf("[%s] Тест 3: Проверка комбинации промтов\n", TAG);
    PromptParams combined_active_params = prompt_system.get_active_prompt_params();
    printf("[%s] Комбинированные активные параметры:\n", TAG);
    printf("  curiosity_change: %.3f\n", combined_active_params.curiosity_change);
    printf("  action_priority[5] (explore): %.3f\n", combined_active_params.action_priority[5]);

    // Тест 4: Временные промты с высоким приоритетом
    printf("[%s] Тест 4: Временные промты с высоким приоритетом\n", TAG);
    prompt_system.set_prompt("temporary_behavior", "rest,tired,sleepy", true, 10000, PROMPT_TEMPORARY);
    printf("[%s] Установлен временный промт 'temporary_behavior' с параметрами 'rest,tired,sleepy'\n", TAG);

    PromptParams temp_params = prompt_system.parse_prompt_parameters("rest,tired,sleepy");
    printf("[%s] Параметры временного промта:\n", TAG);
    printf("  energy_change: %.3f\n", temp_params.energy_change);
    printf("  action_priority[3] (rest): %.3f\n", temp_params.action_priority[3]);

    // Тест 5: Проверка влияния на принятие решений
    printf("[%s] Тест 5: Проверка влияния на принятие решений\n", TAG);
    PromptParams final_active_params = prompt_system.get_active_prompt_params();
    printf("[%s] Финальные активные параметры после всех изменений:\n", TAG);
    printf("  curiosity_change: %.3f\n", final_active_params.curiosity_change);
    printf("  happiness_change: %.3f\n", final_active_params.happiness_change);
    printf("  energy_change: %.3f\n", final_active_params.energy_change);
    printf(" action_priority[0] (feed): %.3f\n", final_active_params.action_priority[0]);
    printf("  action_priority[1] (play): %.3f\n", final_active_params.action_priority[1]);
    printf("  action_priority[2] (heal): %.3f\n", final_active_params.action_priority[2]);
    printf("  action_priority[3] (rest): %.3f\n", final_active_params.action_priority[3]);
    printf("  action_priority[4] (socialize): %.3f\n", final_active_params.action_priority[4]);
    printf("  action_priority[5] (explore): %.3f\n", final_active_params.action_priority[5]);
    printf("  action_priority[6] (wait): %.3f\n", final_active_params.action_priority[6]);

    printf("[%s] ТЕСТИРОВАНИЕ ВЛИЯНИЯ ПРОМТОВ НА ПОВЕДЕНИЕ ЗАВЕРШЕНО\n", TAG);
}

void AgentTest::testLoggingSystem(KharebeneyAgent* agent) {
    printf("\n[%s] ТЕСТИРОВАНИЕ СИСТЕМЫ ЛОГИРОВАНИЯ:\n", TAG);

    if (!agent) {
        printf("[%s] ERROR: Agent is null\n", TAG);
        return;
    }

    // Тест 1: Проверка логирования в системе промтов
    printf("[%s] Тест 1: Проверка логирования в системе промтов\n", TAG);
    PromptSystems& prompt_system = agent->get_prompt_system();
    prompt_system.set_prompt("log_test", "test,logging,parameters", false, 3600, PROMPT_BEHAVIORAL);
    printf("[%s] Установлен промт 'log_test' для проверки логирования\n", TAG);

    // Получаем параметры для проверки логирования
    PromptParams log_params = prompt_system.parse_prompt_parameters("test,logging,parameters");
    printf("[%s] Параметры для логирования:\n", TAG);
    printf("  hunger_change: %.3f\n", log_params.hunger_change);
    printf("  happiness_change: %.3f\n", log_params.happiness_change);
    printf("  health_change: %.3f\n", log_params.health_change);
    printf("  energy_change: %.3f\n", log_params.energy_change);
    printf(" social_change: %.3f\n", log_params.social_change);
    printf(" curiosity_change: %.3f\n", log_params.curiosity_change);

    // Применяем параметры и проверяем логирование
    prompt_system.apply_prompt_parameters(log_params);
    printf("[%s] Параметры успешно применены, проверьте вывод выше для логов\n", TAG);

    // Тест 2: Проверка логирования активных параметров
    printf("[%s] Тест 2: Проверка логирования активных параметров\n", TAG);
    PromptParams active_params = prompt_system.get_active_prompt_params();
    printf("[%s] Активные параметры (уже залогированы в предыдущем вызове):\n", TAG);
    printf("  hunger_change: %.3f\n", active_params.hunger_change);
    printf("  happiness_change: %.3f\n", active_params.happiness_change);
    printf("  health_change: %.3f\n", active_params.health_change);
    printf("  energy_change: %.3f\n", active_params.energy_change);
    printf("  social_change: %.3f\n", active_params.social_change);
    printf(" curiosity_change: %.3f\n", active_params.curiosity_change);

    // Тест 3: Логирование комбинации параметров
    printf("[%s] Тест 3: Логирование комбинации параметров\n", TAG);
    std::vector<std::pair<PromptParams, float>> params_with_weights;
    params_with_weights.push_back(std::make_pair(log_params, 0.7f));
    params_with_weights.push_back(std::make_pair(active_params, 0.3f));

    PromptParams combined_params = prompt_system.combine_params_with_priority(params_with_weights);
    printf("[%s] Комбинированные параметры с весами:\n", TAG);
    printf("  hunger_change: %.3f\n", combined_params.hunger_change);
    printf("  happiness_change: %.3f\n", combined_params.happiness_change);
    printf("  health_change: %.3f\n", combined_params.health_change);
    printf("  energy_change: %.3f\n", combined_params.energy_change);
    printf(" social_change: %.3f\n", combined_params.social_change);
    printf(" curiosity_change: %.3f\n", combined_params.curiosity_change);

    printf("[%s] ТЕСТИРОВАНИЕ СИСТЕМЫ ЛОГИРОВАНИЯ ЗАВЕРШЕНО\n", TAG);
}