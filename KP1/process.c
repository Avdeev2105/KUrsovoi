#define _CRT_SECURE_NO_WARNINGS
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <math.h>
#include "process.h"
int read_line(char *buf, int size) {
    if (fgets(buf, size, stdin) == NULL) return 0;
    if (strchr(buf, '\n') == NULL) {
        int c;
        while ((c = getchar()) != '\n' && c != EOF);
    }
    buf[strcspn(buf, "\r\n")] = '\0';
    return 1;
}
int parse_number(const char *s, double *value) {
    char *end;
    *value = strtod(s, &end);
    return end != s && *end == '\0';
}
int read_x(FILE *f, double *x, char *token) {
    int c, too_long = 0;
    if (fscanf(f, "%63s", token) != 1) return EOF;
    while ((c = getc(f)) != EOF && !isspace((unsigned char)c)) too_long = 1;
    if (c != EOF) ungetc(c, f);
    if (strncmp(token, "\xEF\xBB\xBF", 3) == 0) /* метка UTF-8 */
        memmove(token, token + 3, strlen(token + 3) + 1);
    return !too_long && parse_number(token, x);
}
double calc_q(double x) {
    if (x < X1)  return K1 * sqrt(x - B1) + C1;
    if (x <= X2) return K2 * (x - S2) + C2;
    return K3 * log(x - S3) + C3;
}
State check_state(double q, const Settings *set) {
    double d = fabs(q - set->q0);
    if (d <= set->q0 * set->tol / 100.0)   return STATE_NORM;
    if (d <= set->q0 * set->alarm / 100.0) return STATE_WARN;
    return STATE_ALARM;
}
const char *state_name(State state) {
    switch (state) {
    case STATE_NORM: return "НОРМА";
    case STATE_WARN: return "ПРЕДУПРЕЖДЕНИЕ";
    default:         return "АВАРИЯ";
    }
}
void stats(double s, double s2, int n, double *mean, double *sd) {
    *mean = s / n;
    double var = (s2 - s * *mean) / (n - 1);
    *sd = sqrt(var > 0 ? var : 0);
}
void process_stream(FILE *f, const Settings *set) {
    double s = 0, s2 = 0, mean, sd;
    int n = 0;
    char token[TOKEN], answer[LEN];
    double x;
    int r, records = 0, valid = 0, stopped = 0;
    while (!stopped && (r = read_x(f, &x, token)) != EOF) {
        records++;
        if (r == 0)
            fprintf(stderr, "Запись %d: \"%s\" - не число\n", records, token);
        else if (!(x >= X_MIN && x <= X_MAX))
            fprintf(stderr, "Запись %d: X = %g вне диапазона %.0f..%.0f\n",
                    records, x, X_MIN, X_MAX);
        else if (x < X_DEF)
            fprintf(stderr, "Запись %d: X = %g, Q не определена (X < 19)\n", records, x);
        else {
            double q = calc_q(x);
            double d = fabs(q - set->q0);
            double tol = set->q0 * set->tol / 100.0;
            double alarm = set->q0 * set->alarm / 100.0;
            State state = check_state(q, set);
            printf("Запись %d: X = %.2f  Q = %.2f  d = %.2f ", records, x, q, d);
            if (state == STATE_NORM)      printf("<= %.2f", tol);
            else if (state == STATE_WARN) printf("в (%.2f; %.2f]", tol, alarm);
            else                          printf("> %.2f", alarm);
            printf(" -> %s\n", state_name(state));
            valid++;
            if (n < N_STAT) {
                s += q;
                s2 += q * q;
                n++;
            }
        }
        if (set->step && f != stdin) {
            printf("Enter - дальше, q - стоп: ");
            if (!read_line(answer, LEN) || strcmp(answer, "q") == 0) stopped = 1;
        }
    }
    if (ferror(f)) fprintf(stderr, "Ошибка чтения.\n");
    else if (stopped) printf("Остановлено пользователем.\n");
    else if (records == 0) fprintf(stderr, "Файл пуст: 0 записей.\n");
    else printf("Достигнут конец данных.\n");
    printf("Записей: %d, обработано: %d, ошибочных: %d\n",
           records, valid, records - valid);
    if (!stopped && records > 0 && valid != N)
        printf("Внимание: по варианту ожидается %d измерений.\n", N);
    if (!set->with_stats) return;
    if (n < 2) {
        fprintf(stderr, "Для статистики нужно не менее 2 значений.\n");
        return;
    }
    stats(s, s2, n, &mean, &sd);
    printf("Q[1..%d]: среднее = %.2f, СКО = %.2f\n", n, mean, sd);
}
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
