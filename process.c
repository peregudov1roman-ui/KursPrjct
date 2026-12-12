#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <math.h>
#include "process.h"

int read_x(FILE *input, double *x, int *line_number)
{
    char line[256];
    char *end;
    double value;

    while (fgets(line, sizeof(line), input) != NULL) {
        char *p = line;

        (*line_number)++;

        while (isspace((unsigned char)*p)) {
            p++;
        }

        if (*p == '\0') {
            continue;
        }

        value = strtod(p, &end);

        if (p == end) {
            return -1;
        }

        while (isspace((unsigned char)*end)) {
            end++;
        }

        if (*end != '\0') {
            return -1;
        }

        *x = value;
        return 1;
    }

    if (ferror(input)) {
        return -2;
    }

    return 0;
}

int check_input_range(double x)
{
    return x >= X_MIN && x <= X_MAX;
}

double calculate_q(double x)
{
    if (x < 2.0) {
        return (x - 2.0) * (x - 2.0) / 1.0 + 10.0;
    }

    if (x <= 5.0) {
        return 3.0 * (x - 3.5) + 50.0;
    }

    return 2.0 * sqrt(x - 5.0 + 1.0) + 60.0;
}

State check_state(double x, double q, const Settings *settings)
{
    int deviation = 0;

    if (settings->check_pressure &&
        (x < X_NORMAL_MIN || x > X_NORMAL_MAX)) {
        deviation = 1;
    }

    if (settings->check_q &&
        fabs(q - settings->q0) > settings->delta_q) {
        deviation = 1;
    }

    return deviation ? STATE_DEVIATION : STATE_NORMAL;
}

void print_result(int number, double x, double q,
                  const Settings *settings, State state)
{
    double difference = fabs(q - settings->q0);

    printf("Измерение %02d | X = %7.3f бар | Q = %9.4f | "
           "|Q - Q0| = %8.4f | ",
           number, x, q, difference);

    if (state == STATE_NORMAL) {
        printf("НОРМА\n");
    } else {
        printf("ОТКЛОНЕНИЕ");

        if (settings->check_pressure &&
            (x < X_NORMAL_MIN || x > X_NORMAL_MAX)) {
            printf(" [давление вне 2...5 бар]");
        }

        if (settings->check_q && difference > settings->delta_q) {
            printf(" [|Q - Q0| > ΔQ]");
        }

        printf("\n");
    }
}

void update_statistics(Statistics *stats, double q, int number)
{
    if (number < STATS_FIRST || number > STATS_LAST) {
        return;
    }

    if (stats->count == 0) {
        stats->minimum = q;
        stats->maximum = q;
        stats->minimum_index = number;
        stats->maximum_index = number;
        stats->count = 1;
        return;
    }

    if (q < stats->minimum) {
        stats->minimum = q;
        stats->minimum_index = number;
    }

    if (q > stats->maximum) {
        stats->maximum = q;
        stats->maximum_index = number;
    }

    stats->count++;
}

void print_statistics(const Statistics *stats)
{
    printf("\nСТАТИСТИЧЕСКИЙ АНАЛИЗ Q[11...19]\n");

    if (stats->count == 0) {
        printf("Нет данных для анализа.\n");
        return;
    }

    if (stats->count != STATS_LAST - STATS_FIRST + 1) {
        printf("Недостаточно измерений: найдено %d из 9.\n", stats->count);
    }

    printf("Минимум: Q = %.4f, номер измерения = %d\n",
           stats->minimum, stats->minimum_index);
    printf("Максимум: Q = %.4f, номер измерения = %d\n",
           stats->maximum, stats->maximum_index);
}
