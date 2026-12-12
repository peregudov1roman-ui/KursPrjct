#ifndef PROCESS_H
#define PROCESS_H

#include <stdio.h>

#define EXPECTED_MEASUREMENTS 70
#define STATS_FIRST 11
#define STATS_LAST 19
#define X_MIN 1.0
#define X_MAX 8.0
#define X_NORMAL_MIN 2.0
#define X_NORMAL_MAX 5.0

typedef enum {
    STATE_NORMAL,
    STATE_WARNING,
    STATE_DEVIATION
} State;

typedef struct {
    double q0;
    double delta_q;
    int check_pressure;
    int check_q;
    int show_statistics;
    int step_by_step;
} Settings;

typedef struct {
    double minimum;
    double maximum;
    int minimum_index;
    int maximum_index;
    int count;
} Statistics;

int read_x(FILE *input, double *x, int *line_number);
int check_input_range(double x);
double calculate_q(double x);
State check_state(double x, double q, const Settings *settings);
void print_result(int number, double x, double q,
                  const Settings *settings, State state);
void update_statistics(Statistics *stats, double q, int number);
void print_statistics(const Statistics *stats);

#endif
