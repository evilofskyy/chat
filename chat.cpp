#include "chat.h"
#include <cmath>
#include <iostream>

Chat::Chat()
    : table_size(INITIAL_SIZE), count(0), deleted_count(0) {
    table = new Node[table_size];
}

Chat::~Chat() {
    delete[] table;
}

// ------------------- Хеш-функция (метод умножения) -------------------
int Chat::hash_func(const char* login) const {
    // 1) Преобразуем строку в число (полиномиальный хеш)
    unsigned long long key = 0;
    for (int i = 0; login[i] != '\0'; ++i) {
        key = key * 31 + static_cast<unsigned char>(login[i]);
    }
    // 2) Метод умножения: h = floor( M * frac(key * A) )
    //    A = (sqrt(5)-1)/2, берём дробную часть от key * A
    double A = GOLDEN_RATIO;
    double frac = key * A - std::floor(key * A);
    return static_cast<int>(std::floor(table_size * frac));
}

// ------------------- Поиск позиции для ключа -------------------
int Chat::find_pos(const char* login) const {
    int base = hash_func(login);
    int i = 0;
    while (i < table_size) {
        int idx = (base + i * i) % table_size;   // квадратичное пробирование
        const Node& node = table[idx];
        if (node.state == EMPTY) {
            // ключ гарантированно отсутствует
            return -1;
        }
        if (node.state == OCCUPIED && strcmp(node.login, login) == 0) {
            return idx;
        }
        ++i;
    }
    return -1; // таблица заполнена (не должно случиться при корректной работе)
}

// ------------------- Вставка (с перехешированием при необходимости) -------------------
bool Chat::insert(const char* login, const uint* hash_val) {
    // Если удалённых слишком много – перестраиваем таблицу
    if ((double)deleted_count / table_size > REHASH_THRESHOLD) {
        rehash();
    }

    int base = hash_func(login);
    int i = 0;
    int first_deleted = -1;

    while (i < table_size) {
        int idx = (base + i * i) % table_size;
        Node& node = table[idx];

        if (node.state == EMPTY) {
            // Если по пути встретили DELETED – используем его (оптимизация)
            if (first_deleted != -1) {
                idx = first_deleted;
                node = table[first_deleted]; // ссылка на deleted
            }
            // Копируем данные
            strcpy(node.login, login);
            memcpy(node.hash, hash_val, sizeof(uint) * HASH_LEN);
            node.state = OCCUPIED;
            ++count;
            if (idx == first_deleted) --deleted_count; // если использовали удалённый
            return true;
        }
        else if (node.state == DELETED && first_deleted == -1) {
            first_deleted = idx; // запоминаем первую удалённую ячейку
        }
        else if (node.state == OCCUPIED && strcmp(node.login, login) == 0) {
            // Логин уже существует – обновляем хеш (по условию не требуется)
            return false;
        }
        ++i;
    }

    // Места нет – делаем рехеширование и пробуем ещё раз
    rehash();
    return insert(login, hash_val); // рекурсивный вызов (но теперь место должно быть)
}

// ------------------- Удаление -------------------
bool Chat::remove(const char* login) {
    int pos = find_pos(login);
    if (pos == -1) return false;
    table[pos].state = DELETED;
    --count;
    ++deleted_count;
    return true;
}

// ------------------- Перестройка таблицы (рехеширование) -------------------
void Chat::rehash() {
    int old_size = table_size;
    Node* old_table = table;

    // Новый размер – следующее простое число, большее чем 2 * old_size
    table_size = next_prime(old_size * 2);
    table = new Node[table_size];
    count = 0;
    deleted_count = 0;

    // Проходим по старой таблице и вставляем все OCCUPIED элементы
    for (int i = 0; i < old_size; ++i) {
        if (old_table[i].state == OCCUPIED) {
            insert(old_table[i].login, old_table[i].hash);
        }
    }
    delete[] old_table;
}

// ------------------- Проверка на простоту -------------------
bool Chat::is_prime(int n) {
    if (n < 2) return false;
    if (n == 2 || n == 3) return true;
    if (n % 2 == 0) return false;
    for (int d = 3; d * d <= n; d += 2)
        if (n % d == 0) return false;
    return true;
}

int Chat::next_prime(int n) {
    while (!is_prime(n)) ++n;
    return n;
}

// ------------------- Публичные методы -------------------

void Chat::reg(char _login[LOGINLENGTH], char _pass[], int pass_length) {
    // 1) Вычисляем хеш пароля через SHA‑1
    uint* hash = sha1(_pass, pass_length); // возвращает массив из 5 uint (нужно удалить)
    // 2) Вставляем в таблицу
    if (!insert(_login, hash)) {
        std::cerr << "Registration failed: login already exists.\n";
    }
    delete[] hash; // освобождаем память, выделенную в sha1
}

bool Chat::login(char _login[LOGINLENGTH], char _pass[], int pass_length) {
    // 1) Ищем логин в таблице
    int pos = find_pos(_login);
    if (pos == -1) {
        return false; // логин не зарегистрирован
    }
    // 2) Вычисляем хеш от присланного пароля
    uint* incoming_hash = sha1(_pass, pass_length);
    // 3) Сравниваем с сохранённым
    const uint* stored_hash = table[pos].hash;
    bool match = true;
    for (int i = 0; i < HASH_LEN; ++i) {
        if (incoming_hash[i] != stored_hash[i]) {
            match = false;
            break;
        }
    }
    delete[] incoming_hash;
    return match;
}