#include "chat.h"
#include <cstring>

int main() {
    Chat chat;

    // Создаём изменяемые массивы для логина и пароля
    char login1[LOGINLENGTH] = "Alice";
    char pass1[] = "pass123";  // размер вычисляется автоматически (включая '\0')
    chat.reg(login1, pass1, strlen(pass1));

    char login2[LOGINLENGTH] = "Bob";
    char pass2[] = "qwerty";
    chat.reg(login2, pass2, strlen(pass2));

    // Проверка логина
    char try_login[LOGINLENGTH] = "Alice";
    char try_pass[] = "pass123";
    bool ok = chat.login(try_login, try_pass, strlen(try_pass));
    // ok == true

    char wrong_pass[] = "wrong";
    ok = chat.login(try_login, wrong_pass, strlen(wrong_pass));
    // ok == false

    return 0;
}