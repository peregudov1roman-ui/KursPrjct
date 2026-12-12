#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "process.h"

static void show_menu(void);
static void change_settings(Settings *settings, char *filename, size_t size);
static int process_file(const char *filename, const Settings *settings);

int main(int argc, char *argv[])
{
    Settings settings = {50.0, 11.0, 1, 1, 1, 0};
    char filename[256] = "data.txt";
    int choice;

    if (argc > 1) {
        if (strlen(argv[1]) >= sizeof(filename)) {
            printf("Слишком длинное имя файла.\n");
            return 1;
        }
        strcpy(filename, argv[1]);
    }

    printf("Мониторинг реактора: давление инертного газа\n");
    printf("Курсовой проект. Вариант 23\n");

    for (;;) {
        show_menu();
        printf("Выберите пункт: ");

        if (scanf("%d", &choice) != 1) {
            printf("Ошибка ввода пункта меню.\n");
            return 1;
        }

        if (choice == 1) {
            process_file(filename, &settings);
        } else if (choice == 2) {
            change_settings(&settings, filename, sizeof(filename));
        } else if (choice == 3) {
            printf("\nТекущие настройки:\n");
            printf("Файл: %s\n", filename);
            printf("Q0 = %.2f\n", settings.q0);
            printf("Допуск ΔQ = %.2f\n", settings.delta_q);
            printf("Контроль давления: %s\n",
                   settings.check_pressure ? "включён" : "выключен");
            printf("Контроль Q: %s\n",
                   settings.check_q ? "включён" : "выключен");
            printf("Статистика: %s\n",
                   settings.show_statistics ? "включена" : "выключена");
            printf("Пошаговый режим: %s\n\n",
                   settings.step_by_step ? "включён" : "выключен");
        } else if (choice == 0) {
            printf("Завершение программы.\n");
            break;
        } else {
            printf("Такого пункта нет.\n");
        }
    }

    return 0;
}

static void show_menu(void)
{
    printf("\nМЕНЮ\n");
    printf("1. Начать обработку файла\n");
    printf("2. Настройки программы\n");
    printf("3. Показать текущие настройки\n");
    printf("0. Выход\n");
}

static void change_settings(Settings *settings, char *filename, size_t size)
{
    int choice;
    int flag;
    char new_name[256];
    double value;

    for (;;) {
        printf("\nНАСТРОЙКИ\n");
        printf("1. Изменить имя входного файла\n");
        printf("2. Изменить базовое значение Q0\n");
        printf("3. Изменить допустимое отклонение ΔQ\n");
        printf("4. Включить/выключить контроль давления\n");
        printf("5. Включить/выключить контроль Q\n");
        printf("6. Включить/выключить статистику\n");
        printf("7. Включить/выключить пошаговый режим\n");
        printf("0. Вернуться в главное меню\n");
        printf("Выберите пункт: ");

        if (scanf("%d", &choice) != 1) {
            printf("Ошибка ввода.\n");
            return;
        }

        if (choice == 0) {
            return;
        }

        switch (choice) {
            case 1:
                printf("Имя файла: ");
                if (scanf("%255s", new_name) != 1) {
                    printf("Не удалось прочитать имя файла.\n");
                    return;
                }
                if (strlen(new_name) >= size) {
                    printf("Слишком длинное имя файла.\n");
                } else {
                    strcpy(filename, new_name);
                    printf("Имя файла изменено.\n");
                }
                break;

            case 2:
                printf("Новое значение Q0: ");
                if (scanf("%lf", &value) != 1 || !isfinite(value)) {
                    printf("Некорректное значение.\n");
                    return;
                }
                settings->q0 = value;
                break;

            case 3:
                printf("Новое значение ΔQ (неотрицательное): ");
                if (scanf("%lf", &value) != 1 ||
                    !isfinite(value) || value < 0.0) {
                    printf("Некорректное значение.\n");
                    return;
                }
                settings->delta_q = value;
                break;

            case 4:
                printf("Контроль штатного диапазона давления (0/1): ");
                if (scanf("%d", &flag) != 1 || (flag != 0 && flag != 1)) {
                    printf("Введите 0 или 1.\n");
                    return;
                }
                settings->check_pressure = flag;
                break;

            case 5:
                printf("Контроль отклонения Q (0/1): ");
                if (scanf("%d", &flag) != 1 || (flag != 0 && flag != 1)) {
                    printf("Введите 0 или 1.\n");
                    return;
                }
                settings->check_q = flag;
                break;

            case 6:
                printf("Статистический анализ (0/1): ");
                if (scanf("%d", &flag) != 1 || (flag != 0 && flag != 1)) {
                    printf("Введите 0 или 1.\n");
                    return;
                }
                settings->show_statistics = flag;
                break;

            case 7:
                printf("Пошаговый режим (0/1): ");
                if (scanf("%d", &flag) != 1 || (flag != 0 && flag != 1)) {
                    printf("Введите 0 или 1.\n");
                    return;
                }
                settings->step_by_step = flag;
                break;

            default:
                printf("Такого пункта нет.\n");
                break;
        }
    }
}

static int process_file(const char *filename, const Settings *settings)
{
    FILE *input;
    double x, q;
    int line_number = 0;
    int measurement_number = 0;
    int read_status;
    int invalid_count = 0;
    char pause_buffer[8];
    State state;
    Statistics stats = {0.0, 0.0, 0, 0, 0};

    input = fopen(filename, "r");
    if (input == NULL) {
        printf("Не удалось открыть файл: %s\n", filename);
        return 1;
    }

    printf("\nОбработка файла: %s\n", filename);

    for (;;) {
        read_status = read_x(input, &x, &line_number);

        if (read_status == 0) {
            break;
        }

        if (read_status == -2) {
            printf("Ошибка чтения файла.\n");
            fclose(input);
            return 1;
        }

        if (read_status == -1) {
            invalid_count++;
            printf("Некорректная запись в строке %d. Запись пропущена.\n",
                   line_number);
            continue;
        }

        if (!check_input_range(x)) {
            invalid_count++;
            printf("Строка %d: X = %.4f вне диапазона [1; 8]. "
                   "Запись пропущена.\n", line_number, x);
            continue;
        }

        measurement_number++;
        q = calculate_q(x);
        state = check_state(x, q, settings);
        print_result(measurement_number, x, q, settings, state);

        if (settings->show_statistics) {
            update_statistics(&stats, q, measurement_number);
        }

        if (settings->step_by_step) {
            printf("Нажмите Enter для следующей записи...");
            (void)fgets(pause_buffer, sizeof(pause_buffer), stdin);
            (void)fgets(pause_buffer, sizeof(pause_buffer), stdin);
        }
    }

    if (fclose(input) != 0) {
        printf("Предупреждение: ошибка закрытия файла.\n");
    }

    if (measurement_number == 0 && invalid_count == 0) {
        printf("Файл пустой.\n");
        return 1;
    }

    if (measurement_number == 0) {
        printf("Нет ни одного корректного измерения.\n");
        return 1;
    }

    printf("\nОбработка завершена.\n");
    printf("Корректных измерений: %d\n", measurement_number);
    printf("Пропущенных записей: %d\n", invalid_count);

    if (measurement_number != EXPECTED_MEASUREMENTS) {
        printf("Предупреждение: по варианту ожидается %d измерений.\n",
               EXPECTED_MEASUREMENTS);
    }

    if (settings->show_statistics) {
        print_statistics(&stats);
    }

    return 0;
}
