#pragma once

#include "sha1.h"
#include <cstring>

#define LOGINLENGTH 10
#define HASH_LEN    SHA1HASHLENGTHUINTS   // 5 uint

class Chat {
public:
    Chat();
    ~Chat();

    void reg(char _login[LOGINLENGTH], char _pass[], int pass_length);
    bool login(char _login[LOGINLENGTH], char _pass[], int pass_length);

private:
    // Состояние ячейки таблицы
    enum State { EMPTY, OCCUPIED, DELETED };

    // Узел хеш‑таблицы: ключ (логин) + значение (хеш пароля)
    struct Node {
        char login[LOGINLENGTH];
        uint hash[HASH_LEN];
        State state;

        Node() : state(EMPTY) {
            login[0] = '\0';
            memset(hash, 0, sizeof(hash));
        }
    };

    // Хеш‑функция методом умножения (для строки)
    int hash_func(const char* login) const;

    // Поиск позиции для ключа (возвращает индекс, если найден, иначе -1)
    int find_pos(const char* login) const;

    // Вставка пары (ключ, значение)
    bool insert(const char* login, const uint* hash_val);

    // Удаление по ключу
    bool remove(const char* login);

    // Перестройка таблицы (рехеширование)
    void rehash();

    // Вспомогательная: проверка, является ли число простым
    static bool is_prime(int n);
    static int next_prime(int n);

    // Поля
    Node* table;          // массив узлов
    int   table_size;     // размер таблицы (всегда простое число)
    int   count;          // количество занятых (OCCUPIED) узлов
    int   deleted_count;  // количество удалённых (DELETED) узлов

    static constexpr double GOLDEN_RATIO = 0.6180339887498949;
    static constexpr int INITIAL_SIZE = 101;
    static constexpr double REHASH_THRESHOLD = 0.3; // если deleted / table_size > порога
};