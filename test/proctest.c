#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "proclaunch.h"

#ifdef _WIN32
#include <windows.h>
#else
#include <unistd.h>
#endif

void sleep_ms(int ms) {
#ifdef _WIN32
    Sleep(ms);
#else
    usleep(ms * 1000);
#endif
}

int main(int argc, char* argv[]) {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif

    if (argc >= 4 && strcmp(argv[1], "--child") == 0) {
        sleep_ms(atoi(argv[3]));
        return atoi(argv[2]);
    }

    int passed = 1;
    printf("=== Тестирование библиотеки proclaunch ===\n");

    printf("Тест 1: Запуск в фоне (1000 мс, код 42)...\n");
    const char* args1[] = { argv[0], "--child", "42", "1000", NULL };
    pl_process p1;
    if (pl_start(args1, &p1) != 0) {
        printf("[FAIL] Ошибка запуска\n");
        passed = 0;
    }
    else {
        int iterations = 0;
        int code = 0;
        while (pl_poll(&p1, &code) == 0) {
            sleep_ms(100);
            iterations++;
        }
        if (code == 42 && iterations >= 3) {
            printf("[ OK ] Код 42, итераций: %d\n", iterations);
        }
        else {
            printf("[FAIL] Код: %d, итераций: %d\n", code, iterations);
            passed = 0;
        }
    }

    printf("Тест 2: Ожидание (300 мс, код 7)...\n");
    const char* args2[] = { argv[0], "--child", "7", "300", NULL };
    pl_process p2;
    if (pl_start(args2, &p2) != 0) {
        printf("[FAIL] Ошибка запуска\n");
        passed = 0;
    }
    else {
        int code = 0;
        if (pl_wait(&p2, &code) == 0 && code == 7) {
            printf("[ OK ] Код возврата 7\n");
        }
        else {
            printf("[FAIL] Код: %d\n", code);
            passed = 0;
        }
    }

    printf("Тест 3: Запуск несуществующей программы...\n");
    const char* args3[] = { "no_such_program_12345", NULL };
    pl_process p3;
    if (pl_start(args3, &p3) == -1) {
        printf("[ OK ] Ошибка при запуске\n");
    }
    else {
        printf("[FAIL] Удалось запустить\n");
        passed = 0;
    }

    printf("Тест 4: Код возврата 300...\n");
    const char* args4[] = { argv[0], "--child", "300", "0", NULL };
    pl_process p4;
    if (pl_start(args4, &p4) != 0) {
        printf("[FAIL] Ошибка запуска\n");
        passed = 0;
    }
    else {
        int code = 0;
        pl_wait(&p4, &code);
#ifdef _WIN32
        if (code == 300) printf("[ OK ] Windows: код 300\n");
        else { printf("[FAIL] Windows: код %d\n", code); passed = 0; }
#else
        if (code == 44) printf("[ OK ] Linux: код 44\n");
        else { printf("[FAIL] Linux: код %d\n", code); passed = 0; }
#endif
    }

    if (passed) {
        printf("--- ВСЕ ТЕСТЫ ПРОЙДЕНЫ ---\n");
        return 0;
    }
    else {
        printf("--- ТЕСТЫ НЕ ПРОЙДЕНЫ ---\n");
        return 1;
    }
}