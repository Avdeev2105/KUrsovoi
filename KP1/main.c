#define _CRT_SECURE_NO_WARNINGS
#endif
#include <locale.h>
#include "process.h"

/* Запрашивает Q0, допуск и порог аварии и меняет set,
   если значения корректны. */
static void change_limits(Settings *set) {
    const char *prompt[3] = { "Q0", "Допуск, %", "Порог аварии, %" };
    double v[3];
    for (int i = 0; i < 3; i++) {
        printf("%s: ", prompt[i]);
        if (scanf("%lf", &v[i]) != 1) v[i] = -1;
        clear_input();
    }
    if (v[0] > 0 && v[1] >= 0 && v[2] > v[1] && v[2] <= 100) {
        set->q0 = v[0];
        set->tol = v[1];
        set->alarm = v[2];
    } else
        fprintf(stderr, "Нужно: Q0 > 0, 0 <= допуск < порог <= 100.\n");
}

/* Главное меню. argv[1] - имя файла (необязательно). Возвращает 0. */
int main(int argc, char *argv[]) {
    Settings set = { "", Q0, TOL * 100, ALARM * 100, MODE_FULL, 0 };
    char name[LEN];
    int cmd;
    setlocale(LC_ALL, "Russian");
    setlocale(LC_NUMERIC, "C");
    if (argc > 1) snprintf(set.file, LEN, "%s", argv[1]);

    printf("Программа контроля вязкости смеси в реакторе (вариант 12).\n"
           "Вычисляет Q по X, определяет состояние и считает статистику.\n");
    for (;;) {
        printf("\nИсточник: %s | Q0 = %.2f, допуск %.2f %%, авария > %.2f %%\n"
               "Режим: %s | пошагово: %s\n",
               set.file[0] ? set.file : "клавиатура",
               set.q0, set.tol, set.alarm,
               set.mode == MODE_FULL ? "контроль + статистика" : "только контроль",
               set.step ? "да" : "нет");
        printf("1 - запустить  2 - имя файла  3 - Q0 и пороги\n"
               "4 - режим  5 - пошагово вкл/выкл  0 - выход\n> ");
        if (scanf("%d", &cmd) != 1) {
            if (feof(stdin)) break;
            clear_input();
            fprintf(stderr, "Введите число от 0 до 5.\n");
            continue;
        }
        clear_input();
        if (cmd == 0) break;

        switch (cmd) {
        case 1: run(&set); break;
        case 2:
            printf("Имя файла (- клавиатура): ");
            if (scanf("%259s", name) == 1)  /* 259 = LEN - 1 */
                snprintf(set.file, LEN, "%s", name[0] == '-' ? "" : name);
            clear_input();
            break;
        case 3: change_limits(&set); break;
        case 4: set.mode = (set.mode == MODE_FULL) ? MODE_CONTROL : MODE_FULL; break;
        case 5: set.step = !set.step; break;
        default: fprintf(stderr, "Неизвестная команда.\n");
        }
    }
    return 0;
}
