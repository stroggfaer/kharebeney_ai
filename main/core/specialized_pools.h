#ifndef SPECIALIZED_POOLS_H
#define SPECIALIZED_POOLS_H

#include <stdint.h>
#include <cstring>
#include <cstdlib>

// Структура для управления пулом памяти
class MemoryPool {
private:
    uint8_t* pool;
    size_t pool_size;
    size_t used_size;
    bool initialized;

public:
    MemoryPool() : pool(nullptr), pool_size(0), used_size(0), initialized(false) {}

    bool init(size_t size) {
        if (initialized) {
            return false; // Пул уже инициализирован
        }
        
        pool = (uint8_t*)malloc(size);
        if (!pool) {
            return false;
        }
        
        pool_size = size;
        used_size = 0;
        initialized = true;
        return true;
    }

    void* allocate(size_t size) {
        if (!initialized || size == 0) {
            return nullptr;
        }

        // Выравнивание размера по 4 байта
        size = (size + 3) & ~3;

        if (used_size + size > pool_size) {
            return nullptr; // Недостаточно памяти
        }

        void* ptr = pool + used_size;
        used_size += size;
        return ptr;
    }

    void reset() {
        if (initialized) {
            used_size = 0;
        }
    }

    size_t get_used_size() const {
        return used_size;
    }

    size_t get_total_size() const {
        return pool_size;
    }

    ~MemoryPool() {
        if (pool) {
            free(pool);
            pool = nullptr;
        }
        initialized = false;
    }
};

// Пул памяти для MemorySystem (до 50KB)
class MemorySystemPool {
private:
    static MemoryPool memory_pool;
    static const size_t POOL_SIZE = 50 * 1024; // 50KB

public:
    static bool init() {
        return memory_pool.init(POOL_SIZE);
    }

    static void* allocate(size_t size) {
        return memory_pool.allocate(size);
    }

    static void reset() {
        memory_pool.reset();
    }

    static size_t get_used_size() {
        return memory_pool.get_used_size();
    }

    static size_t get_total_size() {
        return memory_pool.get_total_size();
    }
};

// Пул памяти для EmotionSystem (до 10KB)
class EmotionSystemPool {
private:
    static MemoryPool emotion_pool;
    static const size_t POOL_SIZE = 10 * 1024; // 10KB

public:
    static bool init() {
        return emotion_pool.init(POOL_SIZE);
    }

    static void* allocate(size_t size) {
        return emotion_pool.allocate(size);
    }

    static void reset() {
        emotion_pool.reset();
    }

    static size_t get_used_size() {
        return emotion_pool.get_used_size();
    }

    static size_t get_total_size() {
        return emotion_pool.get_total_size();
    }
};

// Пул памяти для KnowledgeBase (до 20KB)
class KnowledgeBasePool {
private:
    static MemoryPool knowledge_pool;
    static const size_t POOL_SIZE = 20 * 1024; // 20KB

public:
    static bool init() {
        return knowledge_pool.init(POOL_SIZE);
    }

    static void* allocate(size_t size) {
        return knowledge_pool.allocate(size);
    }

    static void reset() {
        knowledge_pool.reset();
    }

    static size_t get_used_size() {
        return knowledge_pool.get_used_size();
    }

    static size_t get_total_size() {
        return knowledge_pool.get_total_size();
    }
};

// Макросы для удобного использования пулов
#define MEMORY_POOL_ALLOC(size) MemorySystemPool::allocate(size)
#define EMOTION_POOL_ALLOC(size) EmotionSystemPool::allocate(size)
#define KNOWLEDGE_POOL_ALLOC(size) KnowledgeBasePool::allocate(size)

#endif // SPECIALIZED_POOLS_H