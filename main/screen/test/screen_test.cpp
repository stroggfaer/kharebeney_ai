#include "screen_test.h"
#include "../../core/kharebeney_agent.h"
#include "../../core/agentTest.h"  // Подключаем файл диагностики
#include "../../fonts/icons.h"
#include "ssd1306.h"
#include "../../display.h"
#include "../../lib/utlis.h"
#include "esp_timer.h"  // Для измерения времени
#include <cstdio>       // Для snprintf
#include <vector>       // Для работы с векторами
#include <string>       // Для работы со строками
#include <inttypes.h>   // Для PRI-макросов

// Объявляем extern переменную агента (предполагаем, что она определена в другом месте)

static bool diagnostic_running = true;

void draw_screen_test(SSD1306_t* oled) {
    // Отображаем только "Test" на дисплее
    ssd1306_clear_screen(oled, false);
    ssd1306_display_text(oled, 2, "Test", 4, false);
    ssd1306_show_buffer(oled);

    // Выполняем диагностику и выводим отчет в консоль
    if (diagnostic_running && agent) {
        diagnostic_running = false;

        // Запускаем диагностику агента
        AgentTest::runAllTests(agent);

        // Также запускаем многоуровневое тестирование
        AgentTest::runMultiLevelTest(agent);

        // Отображаем базовую информацию в консоли
        const InternalStates* states = agent->get_internal_states();
        if (states) {
            // Создаем эмбеддинг из текущих состояний для отображения на экране
            Embedding embedding = EmbeddingConverter::states_to_embedding((const float*)states);
            embedding.normalize();

            // Создаем тестовый эмбеддинг для сравнения
            Embedding test_embedding;
            for (int i = 0; i < EMBEDDING_DIM; i++) {
                test_embedding.data[i] = 0.5f;
            }
            test_embedding.normalize();

            // Измеряем время для вычисления косинусного сходства
            int64_t start_time = esp_timer_get_time();
            float similarity = embedding.cosine_similarity(test_embedding);
            int64_t end_time = esp_timer_get_time();
            int64_t duration = end_time - start_time;

            // Выводим информацию в консоль
            printf("Cosine similarity: %.3f\n", similarity);
            printf("Time for cosine similarity: %lld us\n", duration);

            // Тестирование семантического поиска
            std::vector<MemoryRecord> similar_memories = agent->search_memories_by_embedding(embedding, 0.5f);
            printf("Number of similar memories: %zu\n", similar_memories.size());
        } else {
            printf("No states available\n");
        }
    }
}

void handle_test_interaction(int btnA, int btnB, int btnC) {
    // Перезапуск диагностики по кнопке C
    if (btnC == 0) {
        diagnostic_running = true;
        // Логика перезапуска диагностики
        // Можно добавить флаг для принудительного запуска тестов
    }
}