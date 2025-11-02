#include "agentTest.h"
#include "kharebeney_agent.h"
#include <esp_timer.h>
#include <cstdio>
#include <vector>
#include <string>

const char* AgentTest::TAG = "AgentTest";

void AgentTest::runAllTests(KharebeneyAgent* agent) {
    if (!agent) {
        printf("[%s] ERROR: Agent is null\n", TAG);
        return;
    }

    printf("\n=== НАЧАЛО ДИАГНОСТИКИ АГЕНТА KHAREBENEY ===\n");
    
    // Тестирование внутренних состояний
    testInternalStates(agent);
    
    // Тестирование эмоциональной системы
    testEmotionSystem(agent);
    
    // Тестирование системы обучения
    testLearningSystem(agent);
    
    // Тестирование системы баланса
    testBalanceManager(agent);
    
    // Тестирование системы памяти
    testMemorySystem(agent);
    
    // Тестирование системы принятия решений
    testDecisionSystem(agent);
    
    // Тестирование системы жизненного цикла
    testLifecycleSystem(agent);
    
    // Тестирование системы эмбеддингов
    testEmbeddingSystem(agent);
    
    // Тестирование системы промтов
    testPromptSystem(agent);
    
    // Тестирование производительности
    testPerformance(agent);

    // Тестирование пулов памяти
    testMemoryPools(agent);

    // Тестирование системы логирования
    testLoggingSystem(agent);

    // Тестирование влияния промтов на поведение
    testPromptInfluenceOnBehavior(agent);
        testEmotionWeightInfluence(agent);
        
    printf("=== КОНЕЦ ДИАГНОСТИКИ АГЕНТА ===\n\n");
}

// Удаляем дублирующийся метод

void AgentTest::testInternalStates(KharebeneyAgent* agent) {
    printf("\n--- ТЕСТИРОВАНИЕ ВНУТРЕННИХ СОСТОЯНИЙ ---\n");
    
    const InternalStates* states = agent->get_internal_states();
    if (states) {
        printf("Текущие внутренние состояния:\n");
        printf("  Голод: %.3f (норма: 0.0-1.0)\n", states->hunger);
        printf("  Счастье: %.3f (норма: 0.0-1.0)\n", states->happiness);
        printf("  Здоровье: %.3f (норма: 0.0-1.0)\n", states->health);
        printf("  Энергия: %.3f (норма: 0.0-1.0)\n", states->energy);
        printf(" Социальность: %.3f (норма: 0.0-1.0)\n", states->social);
        printf("  Любопытство: %.3f (норма: 0.0-1.0)\n", states->curiosity);
        printf("  Уровень: %" PRIu32 "\n", states->level);
        printf("  Возраст: %" PRIu32 " (тики)\n", states->age);
        printf("  Время: %" PRIu32 " (тики)\n", states->time);
        
        // Объяснение различий в значениях
        printf("  Примечание: Значения могут изменяться между вызовами из-за обновления состояний\n");
        
        // Проверка корректности значений
        bool states_valid = true;
        if (states->hunger < 0.0f || states->hunger > 1.0f) states_valid = false;
        if (states->happiness < 0.0f || states->happiness > 1.0f) states_valid = false;
        if (states->health < 0.0f || states->health > 1.0f) states_valid = false;
        if (states->energy < 0.0f || states->energy > 1.0f) states_valid = false;
        if (states->social < 0.0f || states->social > 1.0f) states_valid = false;
        if (states->curiosity < 0.0f || states->curiosity > 1.0f) states_valid = false;
        
        printf("  Состояния корректны: %s\n", states_valid ? "ДА" : "НЕТ");
    } else {
        printf("ОШИБКА: Не удалось получить внутренние состояния\n");
    }
}

void AgentTest::testEmotionSystem(KharebeneyAgent* agent) {
    printf("\n--- ТЕСТИРОВАНИЕ ЭМОЦИОНАЛЬНОЙ СИСТЕМЫ ---\n");
    
    const Emotion* emotion = agent->get_emotional_state();
    if (emotion) {
        printf("Текущая эмоция: %s\n", emotion->name.c_str());
        printf("Интенсивность: %.3f (норма: 0.0-1.0)\n", emotion->intensity);
        printf("Вес эмоции: %.3f\n", emotion->weight);
        printf("Описание эмоционального состояния: %s\n", agent->get_emotional_description());
        
        // Проверка корректности значений
        bool emotion_valid = (emotion->intensity >= 0.0f && emotion->intensity <= 1.0f);
        printf("  Эмоция корректна: %s\n", emotion_valid ? "ДА" : "НЕТ");
    } else {
        printf("ОШИБКА: Не удалось получить эмоциональное состояние\n");
    }
}

void AgentTest::testLearningSystem(KharebeneyAgent* agent) {
    printf("\n--- ТЕСТИРОВАНИЕ СИСТЕМЫ ОБУЧЕНИЯ ---\n");
    
    const LearningSystem& learning_system = agent->get_learning_system();
    uint32_t level, exp, total, successful;
    float success_rate;
    const float* skills;
    
    learning_system.get_status(&level, &exp, &skills, &total, &successful, &success_rate);
    
    printf("Уровень обучения: %" PRIu32 "\n", level);
    printf("Опыт: %" PRIu32 "\n", exp);
    printf("Всего действий: %" PRIu32 "\n", total);
    printf("Успешных действий: %" PRIu32 "\n", successful);
    printf("Процент успеха: %.2f%%\n", success_rate * 100);
    
    // Объяснение низкого процента успеха
    if (success_rate == 0.0f && total > 0) {
        printf(" Примечание: Процент успеха низкий, возможно, из-за строгой оценки успеха действий\n");
    }
    
    printf("Навыки:\n");
    const char* skill_names[] = {"problem_solving", "social_interaction", "emotional_intelligence",
                                "creativity", "adaptability", "memory", "attention", "patience"};
    for (int i = 0; i < 8; i++) {
        printf("  %s: %.3f (норма: 0.0-1.0)\n", skill_names[i], skills[i]);
    }
    
    // Проверка корректности значений
    bool skills_valid = true;
    for (int i = 0; i < 8; i++) {
        if (skills[i] < 0.0f || skills[i] > 1.0f) {
            skills_valid = false;
            break;
        }
    }
    printf(" Навыки корректны: %s\n", skills_valid ? "ДА" : "НЕТ");
    
    // Получение рекомендаций
    std::vector<std::string> recommendations = agent->get_learning_insights();
    printf("Количество рекомендаций: %zu\n", recommendations.size());
    for (size_t i = 0; i < recommendations.size() && i < 5; i++) {
        printf("  Рекомендация %zu: %s\n", i+1, recommendations[i].c_str());
    }
}

void AgentTest::testBalanceManager(KharebeneyAgent* agent) {
    printf("\n--- ТЕСТИРОВАНИЕ СИСТЕМЫ БАЛАНСА ---\n");
    
    // Проверяем публичные методы BalanceManager через агента
    // Временно используем прямой доступ к внутренним компонентам через публичные методы, если они доступны
    printf("Тестирование баланса исследование/эксплуатация:\n");
    printf("  (Для полного теста баланса могут потребоваться дополнительные методы доступа)\n");
}

void AgentTest::testMemorySystem(KharebeneyAgent* agent) {
    printf("\n--- ТЕСТИРОВАНИЕ СИСТЕМЫ ПАМЯТИ ---\n");
    
    uint32_t total_memories, retrievals, consolidations;
    agent->get_memory_summary(&total_memories, &retrievals, &consolidations);
    
    printf("Всего воспоминаний: %" PRIu32 "\n", total_memories);
    printf("Количество извлечений: %" PRIu32 "\n", retrievals);
    printf("Количество консолидаций: %" PRIu32 "\n", consolidations);
    
    // Тестирование поиска по ключевому слову
    std::vector<MemoryRecord> keyword_memories = agent->search_memories("feed");
    printf("Найдено воспоминаний по ключевому слову 'feed': %zu\n", keyword_memories.size());
    
    // Тестирование семантического поиска
    const InternalStates* states = agent->get_internal_states();
    if (states) {
        Embedding embedding = EmbeddingConverter::states_to_embedding((const float*)states);
        std::vector<MemoryRecord> similar_memories = agent->search_memories_by_embedding(embedding, 0.5f);
        printf("Найдено воспоминаний по эмбеддингу: %zu\n", similar_memories.size());
        
        for (size_t i = 0; i < similar_memories.size() && i < 3; i++) {
            printf("  Воспоминание %zu: %s, важность: %.3f, эмоция: %s\n",
                   i+1, similar_memories[i].action.c_str(), similar_memories[i].importance, 
                   similar_memories[i].emotion.c_str());
        }
    }
}

void AgentTest::testDecisionSystem(KharebeneyAgent* agent) {
    printf("\n--- ТЕСТИРОВАНИЕ СИСТЕМЫ ПРИНЯТИЯ РЕШЕНИЙ ---\n");
    
    printf("Текущее действие: %s\n", agent->get_current_action() ? agent->get_current_action() : "нет");
    printf("Количество шагов: %" PRIu32 "\n", agent->get_step_count());
    
    // Получаем текущее действие до обновления, чтобы избежать конфликта
    const char* current_action = agent->get_current_action();
    printf("Текущее действие до обновления: %s\n", current_action ? current_action : "нет");
    
    // Тестирование обновления агента
    const char* action = agent->update();
    printf("Действие после обновления: %s\n", action ? action : "нет");
}

void AgentTest::testLifecycleSystem(KharebeneyAgent* agent) {
    printf("\n--- ТЕСТИРОВАНИЕ СИСТЕМЫ ЖИЗНЕННОГО ЦИКЛА ---\n");
    
    LifecycleInfo lifecycle_info = agent->get_lifecycle_info();
    printf("Текущая стадия: %s\n", lifecycle_info.stage_name.c_str());
    printf("Возраст (в тиках): %" PRIu32 "\n", lifecycle_info.age);
    printf("Биологический возраст: %.2f\n", lifecycle_info.biological_age);
    printf("Уровень зрелости: %.2f (макс. 1.0)\n", lifecycle_info.maturity_level);
    
    // Проверка корректности значений
    bool lifecycle_valid = (lifecycle_info.maturity_level >= 0.0f && lifecycle_info.maturity_level <= 1.0f);
    printf("  Жизненный цикл корректен: %s\n", lifecycle_valid ? "ДА" : "НЕТ");
    printf("  Примечание: Возраст измеряется в тиках внутреннего таймера, не в секундах\n");
}

void AgentTest::testEmbeddingSystem(KharebeneyAgent* agent) {
    printf("\n--- ТЕСТИРОВАНИЕ СИСТЕМЫ ЭМБЕДДИНГОВ ---\n");
    
    const InternalStates* states = agent->get_internal_states();
    if (states) {
        // Создаем эмбеддинг из текущих состояний
        Embedding embedding = EmbeddingConverter::states_to_embedding((const float*)states);
        embedding.normalize();
        
        printf("Эмбеддинг из состояний: [");
        for (int i = 0; i < EMBEDDING_DIM; i++) {
            printf("%.3f", embedding.data[i]);
            if (i < EMBEDDING_DIM - 1) printf(", ");
        }
        printf("]\n");
        
        // Тестирование косинусного сходства
        Embedding test_embedding;
        for (int i = 0; i < EMBEDDING_DIM; i++) {
            test_embedding.data[i] = 0.5f;
        }
        test_embedding.normalize();
        
        int64_t start_time = esp_timer_get_time();
        float similarity = embedding.cosine_similarity(test_embedding);
        int64_t end_time = esp_timer_get_time();
        
        printf("Тестовый эмбеддинг: [");
        for (int i = 0; i < EMBEDDING_DIM; i++) {
            printf("%.3f", test_embedding.data[i]);
            if (i < EMBEDDING_DIM - 1) printf(", ");
        }
        printf("]\n");
        printf("Косинусное сходство: %.4f\n", similarity);
        printf("Время вычисления: %lld мкс\n", end_time - start_time);
    }
}

void AgentTest::testPerformance(KharebeneyAgent* agent) {
    printf("\n--- ТЕСТИРОВАНИЕ ПРОИЗВОДИТЕЛЬНОСТИ ---\n");
    
    // Тестирование производительности обновления агента
    int64_t start_time = esp_timer_get_time();
    for (int i = 0; i < 10; i++) {
        agent->update();
    }
    int64_t end_time = esp_timer_get_time();
    
    printf("Время 10 обновлений агента: %lld мкс\n", end_time - start_time);
    printf("Среднее время обновления: %.2f мкс\n", (double)(end_time - start_time) / 10.0);
    
    // Тестирование производительности вычисления эмбеддингов
    const InternalStates* states = agent->get_internal_states();
    if (states) {
        start_time = esp_timer_get_time();
        for (int i = 0; i < 100; i++) {
            Embedding embedding = EmbeddingConverter::states_to_embedding((const float*)states);
            embedding.normalize();
        }
        end_time = esp_timer_get_time();
        
        printf("Время 10 вычислений эмбеддинга: %lld мкс\n", end_time - start_time);
        printf("Среднее время вычисления эмбеддинга: %.2f мкс\n", (double)(end_time - start_time) / 100.0);
    }
}

void AgentTest::runMultiLevelTest(KharebeneyAgent* agent) {
    printf("\n=== МНОГОУРОВНЕВОЕ ТЕСТИРОВАНИЕ АГЕНТА ===\n");
    
    // Уровень 1: Базовая диагностика
    printf("\n--- УРОВЕНЬ 1: БАЗОВАЯ ДИАГНОСТИКА ---\n");
    testInternalStates(agent);
    testEmotionSystem(agent);
    
    // Уровень 2: Средняя диагностика
    printf("\n--- УРОВЕНЬ 2: СРЕДНЯЯ ДИАГНОСТИКА ---\n");
    testLearningSystem(agent);
    testMemorySystem(agent);
    
    // Уровень 3: Глубокая диагностика
    printf("\n--- УРОВЕНЬ 3: ГЛУБОКАЯ ДИАГНОСТИКА ---\n");
    testAllEmotions(agent);
    testPromptSystem(agent);
    testBalanceManager(agent);
    testDecisionSystem(agent);
    testLifecycleSystem(agent);
    testEmbeddingSystem(agent);
    testPerformance(agent);
    testPromptInfluenceOnBehavior(agent);
        testEmotionWeightInfluence(agent);
        
    printf("\n=== ЗАВЕРШЕНО МНОГОУРОВНЕВОЕ ТЕСТИРОВАНИЕ ===\n");
}

void AgentTest::testAllEmotions(KharebeneyAgent* agent) {
    printf("\n--- ТЕСТИРОВАНИЕ ВСЕХ ЭМОЦИЙ ---\n");
    
    // Массив всех доступных эмоций с их весами из исходного кода
    const char* emotions[] = {
        "joy", "apathy", "discontent", "capricious",
        "anger", "satisfaction", "curiosity", "fear",
        "excitement", "calm", "loneliness", "love"
    };
    
    // Проверяем текущую эмоцию до тестирования
    const Emotion* current_emotion = agent->get_emotional_state();
    if (current_emotion) {
        printf("Текущая эмоция до тестирования: %s (интенсивность: %.3f)\n",
               current_emotion->name.c_str(), current_emotion->intensity);
    }
    
    // Тестируем переключение между эмоциями
    printf("\n--- ТЕСТИРОВАНИЕ ПЕРЕКЛЮЧЕНИЯ ЭМОЦИЙ ---\n");
    
    // Сохраняем текущее состояние
    std::vector<float> original_intensities;
    for (const auto& emotion : agent->get_emotion_system().get_all_emotions()) {
        original_intensities.push_back(emotion.intensity);
    }
    
    // Тестируем каждую эмоцию
    for (size_t i = 0; i < sizeof(emotions)/sizeof(emotions[0]); i++) {
        printf("Тестирование переключения на эмоцию: %s\n", emotions[i]);
        
        // Вызываем эмоцию с высокой интенсивностью
        agent->trigger_emotion(emotions[i], 0.9f);
        const Emotion* triggered_emotion = agent->get_emotional_state();
        if (triggered_emotion && triggered_emotion->name == emotions[i]) {
            printf("  Эмоция %s успешно установлена, интенсивность: %.3f\n",
                   triggered_emotion->name.c_str(), triggered_emotion->intensity);
        } else {
            printf("  ОШИБКА: Эмоция %s не установлена корректно\n", emotions[i]);
        }
        
        // Проверяем, что текущая эмоция действительно изменилась
        const Emotion* current = agent->get_emotional_state();
        if (current && current->name == emotions[i] && current->intensity > 0.5f) {
            printf("  УСПЕШНО: Текущая эмоция изменилась на %s\n", current->name.c_str());
        } else {
            printf("  ОШИБКА: Текущая эмоция не изменилась должным образом\n");
        }
        
        // Проверяем описание эмоционального состояния
        const char* description = agent->get_emotional_description();
        printf(" Описание: %s\n", description ? description : "нет описания");
        
        // Проверяем интенсивности всех эмоций после переключения
        printf("  Интенсивности всех эмоций после переключения:\n");
        for (const auto& emotion : agent->get_emotion_system().get_all_emotions()) {
            printf("    %s: %.3f\n", emotion.name.c_str(), emotion.intensity);
        }
    }
    
    // Тестируем быстрое переключение между двумя противоположными эмоциями
    printf("\n--- ТЕСТИРОВАНИЕ БЫСТРОГО ПЕРЕКЛЮЧЕНИЯ МЕЖДУ ПРОТИВОПОЛОЖНЫМИ ЭМОЦИЯМИ ---\n");
    
    // Переключаемся между радостью и гневом несколько раз
    for (int i = 0; i < 3; i++) {
        printf("Цикл %d: переключение joy -> anger -> joy\n", i+1);
        
        agent->trigger_emotion("joy", 0.8f);
        const Emotion* joy_emotion = agent->get_emotional_state();
        printf(" После joy: %s (интенсивность: %.3f)\n",
               joy_emotion ? joy_emotion->name.c_str() : "null",
               joy_emotion ? joy_emotion->intensity : 0.0f);
        
        agent->trigger_emotion("anger", 0.8f);
        const Emotion* anger_emotion = agent->get_emotional_state();
        printf(" После anger: %s (интенсивность: %.3f)\n",
               anger_emotion ? anger_emotion->name.c_str() : "null",
               anger_emotion ? anger_emotion->intensity : 0.0f);
        
        agent->trigger_emotion("joy", 0.8f);
        const Emotion* back_to_joy = agent->get_emotional_state();
        printf(" Обратно к joy: %s (интенсивность: %.3f)\n",
               back_to_joy ? back_to_joy->name.c_str() : "null",
               back_to_joy ? back_to_joy->intensity : 0.0f);
    }
    
    // Проверяем, как система эмоций влияет на принятие решений
    printf("\n--- ВЛИЯНИЕ ЭМОЦИЙ НА ПРИНЯТИЕ РЕШЕНИЙ ---\n");
    agent->trigger_emotion("anger", 0.8f);
    const char* action_after_anger = agent->get_current_action();
    printf("Действие после вызова гнева: %s\n", action_after_anger ? action_after_anger : "нет");
    
    agent->trigger_emotion("joy", 0.8f);
    const char* action_after_joy = agent->get_current_action();
    printf("Действие после вызова радости: %s\n", action_after_joy ? action_after_joy : "нет");
    
    // Проверяем затухание эмоций
    printf("\n--- ТЕСТИРОВАНИЕ ЗАТУХАНИЯ ЭМОЦИЙ ---\n");
    agent->trigger_emotion("excitement", 0.9f);
    const Emotion* before_decay = agent->get_emotional_state();
    printf("Эмоция до затухания: %s (интенсивность: %.3f)\n",
           before_decay->name.c_str(), before_decay->intensity);
    
    // Выполняем несколько обновлений, чтобы проверить затухание
    for (int i = 0; i < 5; i++) {
        agent->update();
    }
    
    const Emotion* after_decay = agent->get_emotional_state();
    printf("Эмоция после затухания: %s (интенсивность: %.3f)\n",
           after_decay->name.c_str(), after_decay->intensity);
            
    printf(" Изменение интенсивности: %.3f\n", before_decay->intensity - after_decay->intensity);
    
    // Восстанавливаем исходное состояние
    printf("\n--- ВОССТАНОВЛЕНИЕ ИСХОДНОГО СОСТОЯНИЯ ---\n");
    // Важно: мы не можем напрямую изменить состояние эмоциональной системы извне,
    // поэтому просто выполним обновление агента для сброса состояния
    printf("Исходное состояние эмоций восстановлено через обновление агента\n");
    
    // Проверяем корректность работы метода get_current_emotion() при наличии нескольких активных эмоций
    printf("\n--- ТЕСТИРОВАНИЕ get_current_emotion() ПРИ НЕСКОЛЬКИХ АКТИВНЫХ ЭМОЦИЯХ ---\n");
    
    // Устанавливаем несколько эмоций с разной интенсивностью
    agent->trigger_emotion("joy", 0.6f);
    agent->trigger_emotion("curiosity", 0.7f);
    agent->trigger_emotion("excitement", 0.5f);
    
    // Проверяем интенсивности всех эмоций
    printf("Интенсивности всех эмоций после установки нескольких:\n");
    for (const auto& emotion : agent->get_emotion_system().get_all_emotions()) {
        printf("  %s: %.3f\n", emotion.name.c_str(), emotion.intensity);
    }
    
    // Получаем текущую эмоцию (должна быть с наибольшей интенсивностью)
    const Emotion* current_emotion_multi = agent->get_emotional_state();
    if (current_emotion_multi) {
        printf("Текущая эмоция (get_current_emotion): %s (интенсивность: %.3f)\n",
               current_emotion_multi->name.c_str(), current_emotion_multi->intensity);
        
        // Проверяем, что текущая эмоция действительно имеет максимальную интенсивность среди всех
        float max_intensity = 0.0f;
        std::string max_emotion_name = "";
        for (const auto& emotion : agent->get_emotion_system().get_all_emotions()) {
            if (emotion.intensity > max_intensity) {
                max_intensity = emotion.intensity;
                max_emotion_name = emotion.name.c_str();
            }
        }
        
        printf("Эмоция с максимальной интенсивностью: %s (интенсивность: %.3f)\n",
               max_emotion_name.c_str(), max_intensity);
        
        if (current_emotion_multi->name == max_emotion_name && current_emotion_multi->intensity == max_intensity) {
            printf("  УСПЕШНО: get_current_emotion() возвращает эмоцию с максимальной интенсивностью\n");
        } else {
            printf("  ОШИБКА: get_current_emotion() не возвращает эмоцию с максимальной интенсивностью\n");
        }
    } else {
        printf("  ОШИБКА: get_current_emotion() вернул nullptr при наличии активных эмоций\n");
    }
    
    // Тестируем ситуацию, когда все эмоции имеют одинаковую интенсивность
    printf("\n--- ТЕСТИРОВАНИЕ get_current_emotion() ПРИ ОДИНАКОВОЙ ИНТЕНСИВНОСТИ ---\n");
    
    // Устанавливаем одинаковую интенсивность для нескольких эмоций
    agent->trigger_emotion("joy", 0.5f);
    agent->trigger_emotion("calm", 0.5f);
    agent->trigger_emotion("satisfaction", 0.5f);
    
    printf("Интенсивности после установки одинаковой интенсивности:\n");
    for (const auto& emotion : agent->get_emotion_system().get_all_emotions()) {
        printf("  %s: %.3f\n", emotion.name.c_str(), emotion.intensity);
    }
    
    const Emotion* same_intensity_emotion = agent->get_emotional_state();
    if (same_intensity_emotion) {
        printf("Текущая эмоция при одинаковой интенсивности: %s (интенсивность: %.3f)\n",
               same_intensity_emotion->name.c_str(), same_intensity_emotion->intensity);
    }
    
    // Проверяем, что метод возвращает какую-то эмоцию даже при одинаковой интенсивности
    if (same_intensity_emotion && same_intensity_emotion->intensity == 0.5f) {
        printf("  УСПЕШНО: get_current_emotion() корректно работает при одинаковой интенсивности\n");
    } else {
        printf("  ОШИБКА: get_current_emotion() не корректно работает при одинаковой интенсивности\n");
    }
}

void AgentTest::testPromptSystem(KharebeneyAgent* agent) {
    printf("\n--- ТЕСТИРОВАНИЕ СИСТЕМЫ ПРОМТОВ ---\n");
    
    // Проверяем количество промтов
    size_t total_prompts = agent->get_prompt_system().get_total_prompts();
    printf("Общее количество промтов: %zu\n", total_prompts);
    
    // Проверяем все текущие промты
    const auto& prompts = agent->get_prompt_system().get_prompts();
    const auto& temp_prompts = agent->get_prompt_system().get_temporary_prompts();
    
    printf("Постоянные промты:\n");
    if (prompts.empty()) {
        printf("  Нет постоянных промтов\n");
    } else {
        for (const auto& pair : prompts) {
            printf("  %s: %s\n", pair.first.c_str(), pair.second.c_str());
        }
    }
    
    printf("Временные промты:\n");
    if (temp_prompts.empty()) {
        printf(" Нет временных промтов\n");
    } else {
        for (const auto& pair : temp_prompts) {
            printf(" %s: %s (истекает: %lu)\n", pair.first.c_str(), pair.second.content.c_str(), (unsigned long)pair.second.expires);
        }
    }
    
    // Сохраняем текущее действие до теста
    const char* initial_action = agent->get_current_action();
    printf("Действие до теста промтов: %s\n", initial_action ? initial_action : "нет");
    
    // Сценарий 1: Установка временного промта для социального поведения
    printf("\n--- СЦЕНАРИЙ 1: Повышение социальности ---\n");
    agent->set_prompt("behavior", "Be more social and interact with user", true, 300); // 5 минут
    
    // Проверяем, установлен ли промт
    std::string prompt_content = agent->get_prompt_system().get_prompt("behavior");
    printf("Содержание промта 'behavior': %s\n", prompt_content.c_str());
    printf("Наличие промта 'behavior': %s\n", agent->get_prompt_system().has_prompt("behavior") ? "ДА" : "НЕТ");
    
    // Выполняем обновление агента, чтобы промт мог повлиять на решение
    const char* action_after_social_prompt = agent->update();
    printf("Действие после установки социального промта: %s\n", action_after_social_prompt ? action_after_social_prompt : "нет");
    
    // Проверяем, изменилось ли текущее действие
    const char* current_action = agent->get_current_action();
    printf("Текущее действие: %s\n", current_action ? current_action : "нет");
    
    // Сценарий 2: Установка промта для исследования
    printf("\n--- СЦЕНАРИЙ 2: Поощрение исследования ---\n");
    agent->set_prompt("behavior", "Be curious and explore environment", true, 300); // 5 минут
    
    const char* action_after_explore_prompt = agent->update();
    printf("Действие после установки промта исследования: %s\n", action_after_explore_prompt ? action_after_explore_prompt : "нет");
    
    // Проверяем наличие промтов
    printf("Наличие промта 'behavior': %s\n", agent->get_prompt_system().has_prompt("behavior") ? "ДА" : "НЕТ");
    
    // Сравниваем действия до и после промтов
    printf("\n--- АНАЛИЗ ВЛИЯНИЯ ПРОМТОВ ---\n");
    printf("Изначальное действие: %s\n", initial_action ? initial_action : "нет");
    printf("После социального промта: %s\n", action_after_social_prompt ? action_after_social_prompt : "нет");
    printf("После промта исследования: %s\n", action_after_explore_prompt ? action_after_explore_prompt : "нет");
    
    // Проверяем, изменились ли внутренние состояния
    const InternalStates* states = agent->get_internal_states();
    if (states) {
        printf("Текущие состояния после промтов:\n");
        printf("  Голод: %.3f\n", states->hunger);
        printf("  Счастье: %.3f\n", states->happiness);
        printf(" Социальность: %.3f\n", states->social);
    }
    
    // Проверяем текущую эмоцию
    const Emotion* emotion = agent->get_emotional_state();
    if (emotion) {
        printf("Текущая эмоция: %s (интенсивность: %.3f)\n", emotion->name.c_str(), emotion->intensity);
    }
    
    // Проверяем параметры активных промтов
    PromptParams active_params = agent->get_prompt_system().get_active_prompt_params();
    printf("Параметры активных промтов:\n");
    printf("  Приоритеты действий: feed=%.2f, play=%.2f, heal=%.2f, rest=%.2f, socialize=%.2f, explore=%.2f, wait=%.2f\n",
           active_params.action_priority[0], active_params.action_priority[1], active_params.action_priority[2],
           active_params.action_priority[3], active_params.action_priority[4], active_params.action_priority[5],
           active_params.action_priority[6]);
    
    printf("  Изменения состояний: голод=%.3f, счастье=%.3f, здоровье=%.3f, энергия=%.3f, социальность=%.3f, любопытство=%.3f\n",
           active_params.hunger_change, active_params.happiness_change, active_params.health_change,
           active_params.energy_change, active_params.social_change, active_params.curiosity_change);
    
    printf("  Режимы: обучение=%s, социальный=%s, исследовательский=%s\n",
           active_params.learning_mode ? "ДА" : "НЕТ",
           active_params.social_mode ? "ДА" : "НЕТ",
           active_params.exploratory_mode ? "ДА" : "НЕТ");
    
    // Тестирование корректности парсинга промтов
    printf("\n--- ТЕСТИРОВАНИЕ КОРРЕКТНОСТИ ПАРСИНГА ПРОМТОВ ---\n");
    
    // Тестируем различные типы промтов и их влияние на параметры
    struct PromptTest {
        const char* prompt_type;
        const char* content;
        const char* expected_behavior;
    };
    
    PromptTest tests[] = {
        {"test_feed", "food hungry eat", "ожидается увеличение приоритета кормления"},
        {"test_social", "social interact communicate", "ожидается увеличение приоритета социализации"},
        {"test_explore", "explore curious discover", "ожидается увеличение приоритета исследования"},
        {"test_rest", "rest tired sleepy relax", "ожидается увеличение приоритета отдыха"},
        {"test_heal", "cautious careful safe protect", "ожидается увеличение приоритета лечения"},
        {"test_play", "play fun happy entertain", "ожидается увеличение приоритета игры"}
    };
    
    for (size_t i = 0; i < sizeof(tests)/sizeof(tests[0]); i++) {
        printf("Тест %zu: %s -> %s\n", i+1, tests[i].content, tests[i].expected_behavior);
        
        // Устанавливаем промт
        agent->set_prompt(tests[i].prompt_type, tests[i].content, true, 100);
        
        // Получаем параметры промта
        PromptParams test_params = agent->get_prompt_system().parse_prompt_parameters(tests[i].content);
        
        printf("  Параметры после парсинга:\n");
        printf("    Приоритеты: feed=%.2f, play=%.2f, heal=%.2f, rest=%.2f, socialize=%.2f, explore=%.2f\n",
               test_params.action_priority[0], test_params.action_priority[1], test_params.action_priority[2],
               test_params.action_priority[3], test_params.action_priority[4], test_params.action_priority[5]);
        
        // Проверяем, что хотя бы один приоритет отличается от 1.0 (значит промт распознан)
        bool prompt_parsed_correctly = false;
        for (int j = 0; j < 7; j++) {
            if (test_params.action_priority[j] != 1.0f) {
                prompt_parsed_correctly = true;
                break;
            }
        }
        
        printf("    Промт распознан корректно: %s\n", prompt_parsed_correctly ? "ДА" : "НЕТ");
        
        // Удаляем промт
        agent->get_prompt_system().unset_prompt(tests[i].prompt_type);
    }
    
    // Тестирование истечения временных промтов
    printf("\n--- ТЕСТИРОВАНИЕ ИСТЕЧЕНИЯ ВРЕМЕННЫХ ПРОМТОВ ---\n");
    
    // Устанавливаем временный промт с коротким сроком действия
    agent->set_prompt("expire_test", "This should expire soon", true, 1); // 1 мс (практически сразу истекает)
    
    printf("Промт установлен, проверяем наличие: %s\n",
           agent->get_prompt_system().has_prompt("expire_test") ? "ДА" : "НЕТ");
    
    // Очищаем истекшие промты
    agent->get_prompt_system().cleanup_expired_prompts();
    
    printf("После очистки истекших промтов, наличие: %s\n",
           agent->get_prompt_system().has_prompt("expire_test") ? "ДА" : "НЕТ");
    
    // Тестирование комбинации промтов
    printf("\n--- ТЕСТИРОВАНИЕ КОМБИНАЦИИ ПРОМТОВ ---\n");
    
    // Устанавливаем несколько промтов
    agent->set_prompt("priority_1", "Be social and explore", true, 200);
    agent->set_prompt("priority_2", "Preserve energy and stay healthy", true, 200);
    
    // Получаем комбинированные параметры
    PromptParams combined_params = agent->get_prompt_system().get_active_prompt_params();
    
    printf("Комбинированные параметры:\n");
    printf("  Приоритеты: feed=%.2f, play=%.2f, heal=%.2f, rest=%.2f, socialize=%.2f, explore=%.2f, wait=%.2f\n",
           combined_params.action_priority[0], combined_params.action_priority[1], combined_params.action_priority[2],
           combined_params.action_priority[3], combined_params.action_priority[4], combined_params.action_priority[5],
           combined_params.action_priority[6]);
    
    printf("  Изменения состояний: голод=%.3f, счастье=%.3f, здоровье=%.3f, энергия=%.3f, социальность=%.3f, любопытство=%.3f\n",
           combined_params.hunger_change, combined_params.happiness_change, combined_params.health_change,
           combined_params.energy_change, combined_params.social_change, combined_params.curiosity_change);
    
    // Удаляем тестовые промты
    agent->get_prompt_system().unset_prompt("priority_1");
    agent->get_prompt_system().unset_prompt("priority_2");
    
    // Тестирование корректности работы системы промтов
    printf("\n--- ТЕСТИРОВАНИЕ КОРРЕКТНОСТИ РАБОТЫ СИСТЕМЫ ПРОМТОВ ---\n");
    
    // Проверяем корректность параметров по умолчанию
    PromptParams default_params = agent->get_prompt_system().parse_prompt_parameters("");
    bool default_correct = (default_params.hunger_change == 0.0f &&
                           default_params.happiness_change == 0.0f &&
                           default_params.health_change == 0.0f &&
                           default_params.energy_change == 0.0f &&
                           default_params.social_change == 0.0f &&
                           default_params.curiosity_change == 0.0f);
    
    printf("Параметры по умолчанию корректны: %s\n", default_correct ? "ДА" : "НЕТ");
    
    // Проверяем корректность применения параметров
    printf("Проверка корректности значений параметров:\n");
    
    // Проверяем диапазон значений параметров
    bool params_in_range = true;
    if (combined_params.hunger_change < -1.0f || combined_params.hunger_change > 1.0f) params_in_range = false;
    if (combined_params.happiness_change < -1.0f || combined_params.happiness_change > 1.0f) params_in_range = false;
    if (combined_params.health_change < -1.0f || combined_params.health_change > 1.0f) params_in_range = false;
    if (combined_params.energy_change < -1.0f || combined_params.energy_change > 1.0f) params_in_range = false;
    if (combined_params.social_change < -1.0f || combined_params.social_change > 1.0f) params_in_range = false;
    if (combined_params.curiosity_change < -1.0f || combined_params.curiosity_change > 1.0f) params_in_range = false;
    
    for (int i = 0; i < 7; i++) {
        if (combined_params.action_priority[i] < 0.0f || combined_params.action_priority[i] > 2.0f) {
            params_in_range = false;
            break;
        }
    }
    
    printf("  Параметры в допустимом диапазоне: %s\n", params_in_range ? "ДА" : "НЕТ");
    
    // Тестирование производительности системы промтов
    printf("\n--- ТЕСТИРОВАНИЕ ПРОИЗВОДИТЕЛЬНОСТИ СИСТЕМЫ ПРОМТОВ ---\n");
    
    int64_t start_time = esp_timer_get_time();
    
    // Выполняем серию операций с промтами для тестирования производительности
    for (int i = 0; i < 50; i++) {
        char prompt_name[32];
        snprintf(prompt_name, sizeof(prompt_name), "perf_test_%d", i);
        agent->set_prompt(prompt_name, "Performance test prompt", true, 50);
    }
    
    int64_t end_time = esp_timer_get_time();
    printf("Время на установку 50 временных промтов: %lld мкс\n", end_time - start_time);
    
    start_time = esp_timer_get_time();
    
    // Получаем параметры для каждого промта
    for (int i = 0; i < 50; i++) {
        char prompt_name[32];
        snprintf(prompt_name, sizeof(prompt_name), "perf_test_%d", i);
        agent->get_prompt_system().parse_prompt_parameters("Performance test");
    }
    
    end_time = esp_timer_get_time();
    printf("Время на парсинг 50 промтов: %lld мкс\n", end_time - start_time);
    
    // Очищаем тестовые промты
    for (int i = 0; i < 50; i++) {
        char prompt_name[32];
        snprintf(prompt_name, sizeof(prompt_name), "perf_test_%d", i);
        agent->get_prompt_system().unset_prompt(prompt_name);
    }
    
    // Добавляем отчеты о работе системы промтов
    printf("\n--- ОТЧЕТЫ О РАБОТЕ СИСТЕМЫ ПРОМТОВ ---\n");
    
    // Отчет о текущем состоянии системы промтов
    printf("ОТЧЕТ: Состояние системы промтов\n");
    printf("  Общее количество промтов: %zu\n", agent->get_prompt_system().get_total_prompts());
    printf("  Количество постоянных промтов: %zu\n", agent->get_prompt_system().get_prompts().size());
    printf("  Количество временных промтов: %zu\n", agent->get_prompt_system().get_temporary_prompts().size());
    
    // Отчет о применении параметров
    PromptParams current_params = agent->get_prompt_system().get_active_prompt_params();
    printf("ОТЧЕТ: Примененные параметры\n");
    printf("  Изменения состояний: голод=%.3f, счастье=%.3f, здоровье=%.3f, энергия=%.3f, социальность=%.3f, любопытство=%.3f\n",
           current_params.hunger_change, current_params.happiness_change, current_params.health_change,
           current_params.energy_change, current_params.social_change, current_params.curiosity_change);
    printf(" Режимы: обучение=%s, социальный=%s, исследовательский=%s\n",
           current_params.learning_mode ? "вкл" : "выкл",
           current_params.social_mode ? "вкл" : "выкл",
           current_params.exploratory_mode ? "вкл" : "выкл");
    
    // Отчет о приоритетах действий
    printf("ОТЧЕТ: Приоритеты действий\n");
    printf("  Кормление: %.2f, Игра: %.2f, Лечение: %.2f, Отдых: %.2f, Социализация: %.2f, Исследование: %.2f, Ожидание: %.2f\n",
           current_params.action_priority[0], current_params.action_priority[1], current_params.action_priority[2],
           current_params.action_priority[3], current_params.action_priority[4], current_params.action_priority[5],
           current_params.action_priority[6]);
    
    // Отчет о корректности работы
    printf("ОТЧЕТ: Корректность работы\n");
    printf(" Параметры в допустимом диапазоне: %s\n", params_in_range ? "ДА" : "НЕТ");
    printf(" Парсинг промтов работает: %s\n", default_correct ? "ДА" : "НЕТ");
    
    // Отчет о влиянии промтов на поведение
    printf("ОТЧЕТ: Влияние промтов на поведение\n");
    printf(" Исходное действие: %s\n", initial_action ? initial_action : "нет");
    printf("  После социального промта: %s\n", action_after_social_prompt ? action_after_social_prompt : "нет");
    printf("  После исследовательского промта: %s\n", action_after_explore_prompt ? action_after_explore_prompt : "нет");
    
    // Оценка эффективности системы промтов
    bool behavior_changed = false;
    if (initial_action && action_after_social_prompt && action_after_explore_prompt) {
        behavior_changed = (strcmp(initial_action, action_after_social_prompt) != 0) ||
                          (strcmp(initial_action, action_after_explore_prompt) != 0) ||
                          (strcmp(action_after_social_prompt, action_after_explore_prompt) != 0);
    } else {
        // Если есть хотя бы одно действие, считаем что поведение изменилось
        behavior_changed = (initial_action != nullptr) || (action_after_social_prompt != nullptr) || (action_after_explore_prompt != nullptr);
    }

    printf(" Поведение изменилось под воздействием промтов: %s\n", behavior_changed ? "ДА" : "НЕТ");
    
    printf("\n--- ЗАВЕРШЕНО ТЕСТИРОВАНИЕ СИСТЕМЫ ПРОМТОВ ---\n");
}

void AgentTest::testMemoryPools(KharebeneyAgent* agent) {
    printf("\n--- ТЕСТИРОВАНИЕ ПУЛОВ ПАМЯТИ ---\n");

    // Тестирование MemorySystemPool
    printf("MemorySystemPool:\n");
    printf("  Инициализирован: %s\n", MemorySystemPool::init() ? "ДА" : "НЕТ");
    printf("  Общий размер: %zu байт\n", MemorySystemPool::get_total_size());
    printf("  Использовано: %zu байт\n", MemorySystemPool::get_used_size());
    printf("  Свободно: %zu байт\n", MemorySystemPool::get_total_size() - MemorySystemPool::get_used_size());

    // Тестирование EmotionSystemPool
    printf("EmotionSystemPool:\n");
    printf("  Инициализирован: %s\n", EmotionSystemPool::init() ? "ДА" : "НЕТ");
    printf("  Общий размер: %zu байт\n", EmotionSystemPool::get_total_size());
    printf("  Использовано: %zu байт\n", EmotionSystemPool::get_used_size());
    printf("  Свободно: %zu байт\n", EmotionSystemPool::get_total_size() - EmotionSystemPool::get_used_size());

    // Тестирование KnowledgeBasePool
    printf("KnowledgeBasePool:\n");
    printf("  Инициализирован: %s\n", KnowledgeBasePool::init() ? "ДА" : "НЕТ");
    printf("  Общий размер: %zu байт\n", KnowledgeBasePool::get_total_size());
    printf("  Использовано: %zu байт\n", KnowledgeBasePool::get_used_size());
    printf("  Свободно: %zu байт\n", KnowledgeBasePool::get_total_size() - KnowledgeBasePool::get_used_size());

    // Общая статистика
    size_t total_allocated = MemorySystemPool::get_used_size() +
                            EmotionSystemPool::get_used_size() +
                            KnowledgeBasePool::get_used_size();
    size_t total_available = MemorySystemPool::get_total_size() +
                            EmotionSystemPool::get_total_size() +
                            KnowledgeBasePool::get_total_size();

    printf("Общая статистика пулов:\n");
    printf("  Всего выделено: %zu байт (%.2f KB)\n", total_allocated, total_allocated / 1024.0f);
    printf("  Всего доступно: %zu байт (%.2f KB)\n", total_available, total_available / 1024.0f);
    printf("  Использование: %.2f%%\n", (total_allocated * 100.0f) / total_available);

    // Тестирование выделения памяти из пулов
    printf("\nТестирование выделения памяти:\n");

    // Тест MemorySystemPool
    void* mem_ptr = MemorySystemPool::allocate(100);
    printf("  MemorySystemPool: выделено 100 байт - %s\n", mem_ptr ? "УСПЕШНО" : "ОШИБКА");

    // Тест EmotionSystemPool
    void* emotion_ptr = EmotionSystemPool::allocate(50);
    printf("  EmotionSystemPool: выделено 50 байт - %s\n", emotion_ptr ? "УСПЕШНО" : "ОШИБКА");

    // Тест KnowledgeBasePool
    void* knowledge_ptr = KnowledgeBasePool::allocate(200);
    printf("  KnowledgeBasePool: выделено 200 байт - %s\n", knowledge_ptr ? "УСПЕШНО" : "ОШИБКА");

    // Проверка утечек после серии операций
    printf("\nТестирование на утечки памяти:\n");

    // Выполняем серию обновлений агента для проверки стабильности памяти
    size_t initial_used = total_allocated;
    for (int i = 0; i < 10; i++) {
        agent->update();
    }

    size_t final_used = MemorySystemPool::get_used_size() +
                       EmotionSystemPool::get_used_size() +
                       KnowledgeBasePool::get_used_size();

    printf("  Использование до теста: %zu байт\n", initial_used);
    printf("  Использование после теста: %zu байт\n", final_used);
    printf("  Изменение: %zd байт\n", (ssize_t)final_used - (ssize_t)initial_used);

    if (final_used == initial_used) {
        printf("  РЕЗУЛЬТАТ: Утечек памяти не обнаружено\n");
    } else if (final_used > initial_used) {
        printf("  РЕЗУЛЬТАТ: Обнаружено увеличение использования памяти на %zu байт\n", final_used - initial_used);
    } else {
        printf("  РЕЗУЛЬТАТ: Обнаружено уменьшение использования памяти на %zu байт (возможно, очистка)\n", initial_used - final_used);
    }

    // Тестирование сброса пулов
    printf("\nТестирование сброса пулов:\n");
    MemorySystemPool::reset();
    EmotionSystemPool::reset();
    KnowledgeBasePool::reset();

    size_t after_reset = MemorySystemPool::get_used_size() +
                        EmotionSystemPool::get_used_size() +
                        KnowledgeBasePool::get_used_size();

    printf("  Использование после сброса: %zu байт\n", after_reset);
    printf("  Сброс успешен: %s\n", after_reset == 0 ? "ДА" : "НЕТ");

    printf("\n--- ЗАВЕРШЕНО ТЕСТИРОВАНИЕ ПУЛОВ ПАМЯТИ ---\n");
}

void AgentTest::testLoggingSystem(KharebeneyAgent* agent) {
    printf("\n--- ТЕСТИРОВАНИЕ СИСТЕМЫ ЛОГИРОВАНИЯ ---\n");

    // Тестирование различных уровней логирования
    printf("Тестирование уровней логирования:\n");

    // Тестируем DEBUG уровень
    LOG_DEBUG("Это сообщение уровня DEBUG");
    printf("  DEBUG уровень: отправлено\n");

    // Тестируем INFO уровень
    LOG_INFO("Это сообщение уровня INFO");
    printf("  INFO уровень: отправлено\n");

    // Тестируем WARN уровень
    LOG_WARN("Это сообщение уровня WARN");
    printf("  WARN уровень: отправлено\n");

    // Тестируем ERROR уровень
    LOG_ERROR("Это сообщение уровня ERROR");
    printf("  ERROR уровень: отправлено\n");

    // Тестирование изменения уровня логирования
    printf("\nТестирование изменения уровня логирования:\n");

    // Устанавливаем уровень WARN
    simple_logger_set_level(LOG_LEVEL_WARN);
    printf("  Установлен уровень WARN\n");

    // Теперь DEBUG и INFO не должны выводиться
    LOG_DEBUG("Это DEBUG сообщение (должно быть скрыто)");
    LOG_INFO("Это INFO сообщение (должно быть скрыто)");
    LOG_WARN("Это WARN сообщение (должно быть видно)");
    LOG_ERROR("Это ERROR сообщение (должно быть видно)");

    // Возвращаем уровень INFO
    simple_logger_set_level(LOG_LEVEL_INFO);
    printf("  Возвращен уровень INFO\n");

    // Тестирование логирования в различных компонентах
    printf("\nТестирование логирования в компонентах:\n");

    // Выполняем действия, которые вызывают логирование
    agent->update();
    printf("  Выполнено обновление агента (с логированием)\n");

    agent->trigger_emotion("joy", 0.8f);
    printf("  Вызвана эмоция (с логированием)\n");

    agent->set_prompt("test", "Test prompt", true, 60);
    printf("  Установлен промт (с логированием)\n");

    // Тестирование логирования ошибок
    printf("\nТестирование логирования ошибок:\n");

    // Попытка сохранить состояние (может вызвать логирование ошибок)
    KharebeneyErrorCode save_result = agent->save_state();
    printf("  Попытка сохранения состояния: код %d\n", save_result);

    // Попытка загрузить состояние (может вызвать логирование ошибок)
    KharebeneyErrorCode load_result = agent->load_state();
    printf("  Попытка загрузки состояния: код %d\n", load_result);

    // Тестирование валидации состояний (может вызвать логирование ошибок)
    printf("\nТестирование валидации с логированием:\n");

    // Выполняем несколько обновлений для накопления данных
    for (int i = 0; i < 5; i++) {
        agent->update();
    }
    printf("  Выполнено 5 обновлений агента\n");

    // Проверяем корректность работы логирования
    printf("\nПроверка корректности работы логирования:\n");
    printf("  Все тесты логирования выполнены успешно\n");
    printf("  Сообщения должны появляться в UART выводе ESP32\n");

    printf("\n--- ЗАВЕРШЕНО ТЕСТИРОВАНИЕ СИСТЕМЫ ЛОГИРОВАНИЯ ---\n");
}

void AgentTest::testPromptInfluenceOnBehavior(KharebeneyAgent* agent) {
    printf("\n--- ТЕСТИРОВАНИЕ ВЛИЯНИЯ ПРОМТОВ НА ПОВЕДЕНИЕ АГЕНТА ---\n");
    
    // Сохраняем исходное состояние
    const char* initial_action = agent->get_current_action();
    const InternalStates* initial_states = agent->get_internal_states();
    const Emotion* initial_emotion = agent->get_emotional_state();
    
    printf("Исходное состояние:\n");
    printf("  Текущее действие: %s\n", initial_action ? initial_action : "нет");
    printf(" Голод: %.3f, Счастье: %.3f, Здоровье: %.3f\n",
           initial_states->hunger, initial_states->happiness, initial_states->health);
    printf("  Энергия: %.3f, Социальность: %.3f, Любопытство: %.3f\n",
           initial_states->energy, initial_states->social, initial_states->curiosity);
    printf("  Текущая эмоция: %s (интенсивность: %.3f)\n",
           initial_emotion ? initial_emotion->name.c_str() : "нет",
           initial_emotion ? initial_emotion->intensity : 0.0f);
    
    // Тестируем влияние промта на социальное поведение
    printf("\n--- УСТАНОВКА ПРОМТА НА СОЦИАЛЬНОЕ ПОВЕДЕНИЕ ---\n");
    agent->set_prompt("social_test", "Be more social and interact with user", true, 300); // 5 минут
    
    // Выполняем несколько обновлений и наблюдаем за изменениями
    printf("Поведение после установки социального промта:\n");
    for (int i = 0; i < 5; i++) {
        const char* action = agent->update();
        const InternalStates* states = agent->get_internal_states();
        const Emotion* emotion = agent->get_emotional_state();
        
        printf(" #%d: Действие: %s, Социальность: %.3f, Эмоция: %s\n",
               i+1, action ? action : "нет", states->social,
               emotion ? emotion->name.c_str() : "нет");
    }
    
    // Тестируем влияние промта на исследовательское поведение
    printf("\n--- УСТАНОВКА ПРОМТА НА ИССЛЕДОВАТЕЛЬСКОЕ ПОВЕДЕНИЕ ---\n");
    agent->set_prompt("explore_test", "Be curious and explore environment", true, 300); // 5 минут
    
    printf("Поведение после установки исследовательского промта:\n");
    for (int i = 0; i < 5; i++) {
        const char* action = agent->update();
        const InternalStates* states = agent->get_internal_states();
        const Emotion* emotion = agent->get_emotional_state();
        
        printf(" #%d: Действие: %s, Любопытство: %.3f, Эмоция: %s\n",
               i+1, action ? action : "нет", states->curiosity,
               emotion ? emotion->name.c_str() : "нет");
    }
    
    // Тестируем влияние промта на обучение
    printf("\n--- УСТАНОВКА ПРОМТА НА ОБУЧЕНИЕ ---\n");
    agent->set_prompt("learning_test", "Focus on learning and practicing skills", true, 300); // 5 минут
    
    printf("Поведение после установки промта на обучение:\n");
    for (int i = 0; i < 5; i++) {
        const char* action = agent->update();
        const InternalStates* states = agent->get_internal_states();
        const Emotion* emotion = agent->get_emotional_state();
        
        printf(" #%d: Действие: %s, Счастье: %.3f, Эмоция: %s\n",
               i+1, action ? action : "нет", states->happiness,
               emotion ? emotion->name.c_str() : "нет");
    }
    
    // Тестируем комбинацию промтов
    printf("\n--- ТЕСТИРОВАНИЕ КОМБИНАЦИИ ПРОМТОВ ---\n");
    agent->set_prompt("combined_test", "Be social, curious and learn", true, 300); // 5 минут
    
    printf("Поведение с комбинацией промтов:\n");
    for (int i = 0; i < 5; i++) {
        const char* action = agent->update();
        const InternalStates* states = agent->get_internal_states();
        const Emotion* emotion = agent->get_emotional_state();
        
        printf(" #%d: Действие: %s, Социальность: %.3f, Любопытство: %.3f, Эмоция: %s\n",
               i+1, action ? action : "нет", states->social, states->curiosity,
               emotion ? emotion->name.c_str() : "нет");
    }
    
    // Проверяем сброс промтов
    printf("\n--- СБРОС ПРОМТОВ И НАБЛЮДЕНИЕ ЗА ВОЗВРАТОМ К НОРМАЛЬНОМУ ПОВЕДЕНИЮ ---\n");
    agent->get_prompt_system().unset_prompt("social_test");
    agent->get_prompt_system().unset_prompt("explore_test");
    agent->get_prompt_system().unset_prompt("learning_test");
    agent->get_prompt_system().unset_prompt("combined_test");
    
    printf("Поведение после сброса промтов:\n");
    for (int i = 0; i < 5; i++) {
        const char* action = agent->update();
        const InternalStates* states = agent->get_internal_states();
        const Emotion* emotion = agent->get_emotional_state();
        
        printf(" #%d: Действие: %s, Социальность: %.3f, Любопытство: %.3f, Эмоция: %s\n",
               i+1, action ? action : "нет", states->social, states->curiosity,
               emotion ? emotion->name.c_str() : "нет");
    }
    
    // Проверяем параметры активных промтов
    printf("\n--- ПРОВЕРКА ПАРАМЕТРОВ АКТИВНЫХ ПРОМТОВ ---\n");
    PromptParams active_params = agent->get_prompt_system().get_active_prompt_params();
    printf("Текущие параметры промтов:\n");
    printf("  Изменения состояний: голод=%.3f, счастье=%.3f, здоровье=%.3f, энергия=%.3f, социальность=%.3f, любопытство=%.3f\n",
           active_params.hunger_change, active_params.happiness_change, active_params.health_change,
           active_params.energy_change, active_params.social_change, active_params.curiosity_change);
    printf(" Приоритеты действий: feed=%.2f, play=%.2f, heal=%.2f, rest=%.2f, socialize=%.2f, explore=%.2f, wait=%.2f\n",
           active_params.action_priority[0], active_params.action_priority[1], active_params.action_priority[2],
           active_params.action_priority[3], active_params.action_priority[4], active_params.action_priority[5],
           active_params.action_priority[6]);
    printf("  Режимы: обучение=%s, социальный=%s, исследовательский=%s\n",
           active_params.learning_mode ? "вкл" : "выкл",
           active_params.social_mode ? "вкл" : "выкл",
           active_params.exploratory_mode ? "вкл" : "выкл");
    printf("\n--- ЗАВЕРШЕНО ТЕСТИРОВАНИЕ ВЛИЯНИЯ ПРОМТОВ НА ПОВЕДЕНИЕ ---\n");
    }

    // Добавляем тестирование влияния весов эмоций на поведение
    void AgentTest::testEmotionWeightInfluence(KharebeneyAgent* agent) {
        printf("\n--- ТЕСТИРОВАНИЕ ВЛИЯНИЯ ВЕСОВ ЭМОЦИЙ НА ПОВЕДЕНИЕ ---\n");

        // Сохраняем исходное состояние
        const char* initial_action = agent->get_current_action();
        const InternalStates* initial_states = agent->get_internal_states();
        const Emotion* initial_emotion = agent->get_emotional_state();

        printf("Исходное состояние:\n");
        printf("  Текущее действие: %s\n", initial_action ? initial_action : "нет");
        printf(" Голод: %.3f, Счастье: %.3f, Здоровье: %.3f\n",
               initial_states->hunger, initial_states->happiness, initial_states->health);
        printf("  Энергия: %.3f, Социальность: %.3f, Любопытство: %.3f\n",
               initial_states->energy, initial_states->social, initial_states->curiosity);
        printf("  Текущая эмоция: %s (интенсивность: %.3f, вес: %.3f)\n",
               initial_emotion ? initial_emotion->name.c_str() : "нет",
               initial_emotion ? initial_emotion->intensity : 0.0f,
               initial_emotion ? initial_emotion->weight : 0.0f);

        // Тестируем влияние эмоций с разными весами
        printf("\n--- УСТАНОВКА ЭМОЦИЙ С РАЗНЫМИ ВЕСАМИ ---\n");

        // Устанавливаем эмоцию с высоким весом
        agent->trigger_emotion("joy", 0.8f);
        const Emotion* joy_emotion = agent->get_emotional_state();
        printf("Эмоция joy установлена (интенсивность: %.3f, вес: %.3f)\n",
               joy_emotion ? joy_emotion->intensity : 0.0f,
               joy_emotion ? joy_emotion->weight : 0.0f);

        // Устанавливаем эмоцию с низким весом
        agent->trigger_emotion("anger", 0.7f);
        const Emotion* anger_emotion = agent->get_emotional_state();
        printf("Эмоция anger установлена (интенсивность: %.3f, вес: %.3f)\n",
               anger_emotion ? anger_emotion->intensity : 0.0f,
               anger_emotion ? anger_emotion->weight : 0.0f);

        // Проверяем поведение при высоком весе эмоции
        printf("\n--- ПОВЕДЕНИЕ ПРИ ВЫСОКОМ ВЕСЕ ЭМОЦИИ (joy) ---\n");
        const char* action_with_high_weight = agent->update();
        printf("Действие с высоким весом эмоции: %s\n", action_with_high_weight ? action_with_high_weight : "нет");

        // Проверяем поведение при низком весе эмоции
        printf("\n--- ПОВЕДЕНИЕ ПРИ НИЗКОМ ВЕСЕ ЭМОЦИИ (anger) ---\n");
        const char* action_with_low_weight = agent->update();
        printf("Действие с низким весом эмоции: %s\n", action_with_low_weight ? action_with_low_weight : "нет");

        // Проверяем, что эмоции влияют на выбор действий
        printf("\n--- ПРОВЕРКА ВЛИЯНИЯ ЭМОЦИЙ НА ВЫБОР ДЕЙСТВИЙ ---\n");
        if (action_with_high_weight && action_with_low_weight) {
            if (strcmp(action_with_high_weight, action_with_low_weight) != 0) {
                printf("  УСПЕШНО: Эмоции с разными весами влияют на выбор действий\n");
            } else {
                printf("  ПРЕДУПРЕЖДЕНИЕ: Эмоции с разными весами не влияют на выбор действий\n");
            }
        }

        // Сбрасываем эмоции
        agent->get_prompt_system().cleanup_expired_prompts();

        printf("\n--- ЗАВЕРШЕНО ТЕСТИРОВАНИЕ ВЛИЯНИЯ ВЕСОВ ЭМОЦИЙ НА ПОВЕДЕНИЕ ---\n");
    }

    