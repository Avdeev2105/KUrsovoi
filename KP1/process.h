#ifndef PROCESS_H
#define PROCESS_H
#include <stdio.h>
#define LEN 260
#define TOKEN 64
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
typedef enum { STATE_NORM, STATE_WARN, STATE_ALARM } State;
typedef struct {
    char file[LEN];       
    double q0;            
    double tol, alarm;    
    int with_stats;      
    int step;             
} Settings;
int read_line(char *buf, int size);
int parse_number(const char *s, double *value);
int read_x(FILE *f, double *x, char *token);
double calc_q(double x);
State check_state(double q, const Settings *set);
const char *state_name(State state);
void stats(double s, double s2, int n, double *mean, double *sd);
void process_stream(FILE *f, const Settings *set);
void run(const Settings *set);

#endif
