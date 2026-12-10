#define _CRT_SECURE_NO_WARNINGS
#include <string.h>
#include <locale.h>
#include "process.h"
static void change_limits(Settings *set) {
    const char *prompt[3] = { "Q0", "Допуск, %", "Порог аварии, %" };
    double v[3];
    char line[LEN];
    for (int i = 0; i < 3; i++) {
        printf("%s: ", prompt[i]);
        if (!read_line(line, LEN) || !parse_number(line, &v[i])) v[i] = -1;
    }
    if (v[0] > 0 && v[1] >= 0 && v[2] > v[1] && v[2] <= 100) {
        set->q0 = v[0];
        set->tol = v[1];
        set->alarm = v[2];
    } else
        fprintf(stderr, "Нужно: Q0 > 0, 0 <= допуск < порог <= 100.\n");
}
int main(int argc, char *argv[]) {
    Settings set = { "", Q0, TOL * 100, ALARM * 100, 1, 0 };
    char cmd[LEN];
    setlocale(LC_ALL, "Russian");
    setlocale(LC_NUMERIC, "C");
    if (argc > 1) strncpy(set.file, argv[1], LEN - 1);
    printf("Программа контроля вязкости смеси в реакторе (вариант 12).\n"
           "Вычисляет Q по X, определяет состояние и считает статистику.\n");
    for (;;) {
        printf("\nИсточник: %s | Q0 = %.2f, допуск %.2f %%, авария > %.2f %%\n"
               "Режим: %s | пошагово: %s\n",
               set.file[0] ? set.file : "клавиатура (stdin)",
               set.q0, set.tol, set.alarm,
               set.with_stats ? "контроль + статистика" : "только контроль",
               set.step ? "да" : "нет");
        printf("1 - запустить  2 - имя файла  3 - Q0 и пороги\n"
               "4 - режим  5 - пошагово вкл/выкл  0 - выход\n> ");
        if (!read_line(cmd, LEN) || strcmp(cmd, "0") == 0) break;

        if (strcmp(cmd, "1") == 0) run(&set);
        else if (strcmp(cmd, "2") == 0) {
            printf("Имя файла (пусто - клавиатура): ");
            if (read_line(cmd, LEN)) strcpy(set.file, cmd);
        }
        else if (strcmp(cmd, "3") == 0) change_limits(&set);
        else if (strcmp(cmd, "4") == 0) set.with_stats = !set.with_stats;
        else if (strcmp(cmd, "5") == 0) set.step = !set.step;
        else fprintf(stderr, "Неизвестная команда.\n");
    }
    return 0;
}
