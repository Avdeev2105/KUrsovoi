#define _CRT_SECURE_NO_WARNINGS
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <math.h>
#include "process.h"
#endif
/* Пропускает остаток строки во входном потоке stdin. */
void clear_input(void) {
    int c;
    while ((c = getchar()) != '\n' && c != EOF);
}

/* Читает очередное число из потока f в x. number - номер записи для
   сообщения об ошибке. Возврат: 1 - число, 0 - не число (запись
   пропущена, сообщение выведено), EOF - конец данных. */
int read_x(FILE *f, double *x, int number) {
    int r = fscanf(f, "%lf", x);
    if (r == 0) {
        fscanf(f, "%*s"); /* пропустить некорректную запись */
        fprintf(stderr, "Запись %d: не число, пропущена\n", number);
    }
    return r;
}

/* Вычисляет и возвращает Q по значению x из [19; 80]. */
double calc_q(double x) {
    if (x < X1)  return K1 * sqrt(x - B1) + C1;
    if (x <= X2) return K2 * (x - S2) + C2;
    return K3 * log(x - S3) + C3;
}

/* Возвращает порог в единицах Q: percent процентов от Q0. */
double get_limit(const Settings *set, double percent) {
    return set->q0 * percent / 100.0;
}

/* Возвращает состояние для значения q по настройкам set. */
State check_state(double q, const Settings *set) {
    double d = fabs(q - set->q0);
    if (d <= get_limit(set, set->tol))   return STATE_NORM;
    if (d <= get_limit(set, set->alarm)) return STATE_WARN;
    return STATE_ALARM;
}

/* Возвращает название состояния state для печати. */
const char *state_name(State state) {
    switch (state) {
    case STATE_NORM: return "НОРМА";
    case STATE_WARN: return "ПРЕДУПРЕЖДЕНИЕ";
    default:         return "АВАРИЯ";
    }
}

/* По сумме s, сумме квадратов s2 и количеству n (n >= 2)
   возвращает среднее mean и выборочное СКО sd. */
Stats stats(double s, double s2, int n) {
    Stats r;
    r.mean = s / n;
    double var = (s2 - s * r.mean) / (n - 1);
    r.sd = sqrt(var > 0 ? var : 0);
    return r;
}

/* Печатает результат контроля записи number: X, Q, d, порог и состояние. */
void print_record(int number, double x, double q, double d, State state,
                  const Settings *set) {
    printf("Запись %d: X = %.2f  Q = %.2f  d = %.2f ", number, x, q, d);
    if (state == STATE_NORM)
        printf("<= %.2f", get_limit(set, set->tol));
    else if (state == STATE_WARN)
        printf("в (%.2f; %.2f]", get_limit(set, set->tol),
               get_limit(set, set->alarm));
    else
        printf("> %.2f", get_limit(set, set->alarm));
    printf(" -> %s\n", state_name(state));
}

/* Добавляет q в суммы sm (учитываются первые N_STAT значений). */
void accumulate_stats(Sums *sm, double q) {
    if (sm->n >= N_STAT) return;
    sm->s += q;
    sm->s2 += q * q;
    sm->n++;
}

/* Обрабатывает одну запись number со значением x: проверка диапазона,
   расчёт Q, контроль, вывод, накопление sm.
   Возврат: 1 - принята, 0 - отклонена. */
int process_record(int number, double x, const Settings *set, Sums *sm) {
    if (!(x >= X_MIN && x <= X_MAX)) {
        fprintf(stderr, "Запись %d: X = %g вне диапазона %.0f..%.0f\n",
                number, x, X_MIN, X_MAX);
        return 0;
    }
    if (x < X_DEF) {
        fprintf(stderr, "Запись %d: X = %g, Q не определена (X < %.0f)\n",
                number, x, X_DEF);
        return 0;
    }
    double q = calc_q(x);
    print_record(number, x, q, fabs(q - set->q0), check_state(q, set), set);
    accumulate_stats(sm, q);
    return 1;
}

/* Выводит итог: причину завершения, число записей и статистику. */
void print_summary(const Sums *sm, int records, int valid, int stopped,
                   const Settings *set) {
    if (stopped) printf("Остановлено пользователем.\n");
    else if (records == 0) fprintf(stderr, "Файл пуст: 0 записей.\n");
    else printf("Достигнут конец данных.\n");
    printf("Записей: %d, обработано: %d, ошибочных: %d\n",
           records, valid, records - valid);
    if (!stopped && records > 0 && valid != N)
        printf("Внимание: по варианту ожидается %d измерений.\n", N);

    if (set->mode != MODE_FULL) return;
    if (sm->n < 2) {
        fprintf(stderr, "Для статистики нужно не менее 2 значений.\n");
        return;
    }
    Stats st = stats(sm->s, sm->s2, sm->n);
    printf("Q[1..%d]: среднее = %.2f, СКО = %.2f\n", sm->n, st.mean, st.sd);
}

/* Спрашивает, продолжать ли в пошаговом режиме.
   Возврат: 1 - продолжить, 0 - стоп. */
int ask_continue(void) {
    printf("Enter - дальше, q - стоп: ");
    int c = getchar();
    if (c != '\n' && c != EOF) clear_input();
    return c != 'q' && c != EOF;
}

/* Обрабатывает все записи потока f с настройками set. */
void process_stream(FILE *f, const Settings *set) {
    Sums sm = { 0.0, 0.0, 0 };
    double x;
    int r, records = 0, valid = 0, stopped = 0;

    while (!stopped && (r = read_x(f, &x, records + 1)) != EOF) {
        records++;
        if (r == 1)
            valid += process_record(records, x, set, &sm);
        if (set->step && f != stdin)
            stopped = !ask_continue();
    }
    if (ferror(f)) fprintf(stderr, "Ошибка чтения.\n");
    print_summary(&sm, records, valid, stopped, set);
}

/* Открывает файл (или stdin, если имя пустое) и запускает обработку. */
void run(const Settings *set) {
    if (set->file[0] == '\0') {
        printf("Вводите X. Конец ввода: Ctrl+Z, затем Enter.\n");
        process_stream(stdin, set);
        clearerr(stdin);
        return;
    }
    FILE *f = fopen(set->file, "r");
    if (f == NULL) {
        fprintf(stderr, "Не удалось открыть файл %s\n", set->file);
        return;
    }
    process_stream(f, set);
    fclose(f);
}
