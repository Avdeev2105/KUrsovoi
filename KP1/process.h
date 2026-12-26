#ifndef PROCESS_H
#define PROCESS_H
#include <stdio.h>
#define LEN 260
#define N 40
#define N_STAT 19
#define X_MIN 5.0
#define X_MAX 80.0
#define X_DEF 19.0
#define Q0 50.0
#define TOL 0.03
#define ALARM 0.10
#define K1 5.0
#define B1 19.0
#define C1 5.0
#define X1 20.0
#define K2 2.0
#define S2 32.5
#define C2 50.0
#define X2 45.0
#define K3 4.0
#define S3 43.0
#define C3 60.0


/* Состояния контроля */
typedef enum { STATE_NORM, STATE_WARN, STATE_ALARM } State;

/* Режимы работы: только контроль или контроль со статистикой */
typedef enum { MODE_CONTROL, MODE_FULL } Mode;

/* Настройки программы */
typedef struct {
    char file[LEN];     /* имя файла, пустая строка - клавиатура */
    double q0;          /* базовое значение Q */
    double tol, alarm;  /* допуск и порог аварии, % от Q0 */
    Mode mode;          /* режим работы */
    int step;           /* 1 - пауза после каждой записи */
} Settings;

/* Накопленные суммы для статистики */
typedef struct {
    double s, s2;       /* сумма Q и сумма квадратов Q */
    int n;              /* количество учтённых значений */
} Sums;

/* Результат статистики */
typedef struct {
    double mean, sd;    /* среднее и выборочное СКО */
} Stats;

/* Пропускает остаток строки во входном потоке stdin. */
void clear_input(void);

/* Читает очередное число из потока f в x. number - номер записи для
   сообщения об ошибке. Возврат: 1 - число, 0 - не число (запись
   пропущена, сообщение выведено), EOF - конец данных. */
int read_x(FILE *f, double *x, int number);

/* Вычисляет и возвращает Q по значению x из [19; 80]. */
double calc_q(double x);

/* Возвращает порог в единицах Q: percent процентов от Q0. */
double get_limit(const Settings *set, double percent);

/* Возвращает состояние для значения q по настройкам set. */
State check_state(double q, const Settings *set);

/* Возвращает название состояния state для печати. */
const char *state_name(State state);

/* По сумме s, сумме квадратов s2 и количеству n (n >= 2)
   возвращает среднее mean и выборочное СКО sd. */
Stats stats(double s, double s2, int n);

/* Печатает результат контроля записи number: X, Q, d, порог и состояние. */
void print_record(int number, double x, double q, double d, State state,
                  const Settings *set);

/* Добавляет q в суммы sm (учитываются первые N_STAT значений). */
void accumulate_stats(Sums *sm, double q);

/* Обрабатывает одну запись number со значением x: проверка диапазона,
   расчёт Q, контроль, вывод, накопление sm.
   Возврат: 1 - принята, 0 - отклонена. */
int process_record(int number, double x, const Settings *set, Sums *sm);

/* Выводит итог: причину завершения, число записей и статистику. */
void print_summary(const Sums *sm, int records, int valid, int stopped,
                   const Settings *set);

/* Спрашивает, продолжать ли в пошаговом режиме.
   Возврат: 1 - продолжить, 0 - стоп. */
int ask_continue(void);

/* Обрабатывает все записи потока f с настройками set. */
void process_stream(FILE *f, const Settings *set);

/* Открывает файл (или stdin, если имя пустое) и запускает обработку. */
void run(const Settings *set);

#endif
