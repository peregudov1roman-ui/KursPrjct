#include <stdio.h>
#include "process.h"

void show_menu(void);
void change_settings(Settings *settings, char *filename);
int process_file(char *filename, Settings *settings);

int main(void)
{
    Settings settings = {50.0, 11.0, 1, 1, 1, 0};
    char filename[256] = "data.txt";
    int choice;

    printf("==================================================\n");
    printf("  Мониторинг реактора: давление инертного газа\n");
    printf("                 Вариант 23\n");
    printf("==================================================\n");
    printf("Диапазон X: от %.0f до %.0f бар\n", X_MIN, X_MAX);
    printf("Штатный диапазон давления: от %.0f до %.0f бар\n",
           X_NORMAL_MIN, X_NORMAL_MAX);
    printf("Базовое значение Q0 = %.2f, допуск dQ = %.2f\n",
           settings.q0, settings.delta_q);

    while (1)
    {
        show_menu();
        printf("Ваш выбор: ");

        if (scanf("%d", &choice) != 1)
        {
            printf("Ошибка ввода. Введите целое число.\n");
            return 1;
        }

        if (choice == 1)
        {
            process_file(filename, &settings);
        }
        else if (choice == 2)
        {
            change_settings(&settings, filename);
        }
        else if (choice == 3)
        {
            printf("\nТекущие настройки:\n");
            printf("Файл: %s\n", filename);
            printf("Q0 = %.2f\n", settings.q0);
            printf("Допуск dQ = %.2f\n", settings.delta_q);
            printf("Контроль давления: %s\n",
                   settings.check_pressure ? "включён" : "выключен");
            printf("Контроль Q: %s\n",
                   settings.check_q ? "включён" : "выключен");
            printf("Статистика: %s\n",
                   settings.show_statistics ? "включена" : "выключена");
            printf("Пошаговый режим: %s\n",
                   settings.step_by_step ? "включён" : "выключен");
        }
        else if (choice == 0)
        {
            printf("Программа завершена.\n");
            break;
        }
        else
        {
            printf("Такого пункта нет. Выберите 0, 1, 2 или 3.\n");
        }
    }

    return 0;
}

void show_menu(void)
{
    printf("\n==================================================\n");
    printf("                   МЕНЮ ПРОГРАММЫ\n");
    printf("==================================================\n");
    printf("1 - Обработать входной файл\n");
    printf("2 - Изменить настройки программы\n");
    printf("3 - Показать текущие настройки\n");
    printf("0 - Выход из программы\n");
    printf("==================================================\n");
}

void change_settings(Settings *settings, char *filename)
{
    int choice;
    int flag;
    double value;

    while (1)
    {
        printf("\n---------------- НАСТРОЙКИ ----------------\n");
        printf("1 - Изменить имя входного файла\n");
        printf("2 - Изменить Q0 (сейчас %.2f)\n", settings->q0);
        printf("3 - Изменить допуск dQ (сейчас %.2f)\n", settings->delta_q);
        printf("4 - Включить/выключить контроль давления\n");
        printf("5 - Включить/выключить контроль Q\n");
        printf("6 - Включить/выключить статистику\n");
        printf("7 - Включить/выключить пошаговый режим\n");
        printf("0 - Назад\n");
        printf("Ваш выбор: ");

        if (scanf("%d", &choice) != 1)
        {
            printf("Ошибка ввода.\n");
            return;
        }

        if (choice == 0)
        {
            return;
        }
        else if (choice == 1)
        {
            printf("Введите имя файла: ");
            if (scanf("%255s", filename) != 1)
            {
                printf("Не удалось прочитать имя файла.\n");
                return;
            }
            printf("Имя файла изменено на %s\n", filename);
        }
        else if (choice == 2)
        {
            printf("Введите новое значение Q0: ");
            if (scanf("%lf", &value) != 1)
            {
                printf("Ошибка ввода числа.\n");
                return;
            }
            settings->q0 = value;
            printf("Новое Q0 = %.2f\n", settings->q0);
        }
        else if (choice == 3)
        {
            printf("Введите новое значение допуска dQ: ");
            if (scanf("%lf", &value) != 1 || value < 0)
            {
                printf("Ошибка. Допуск должен быть неотрицательным числом.\n");
                return;
            }
            settings->delta_q = value;
            printf("Новый допуск dQ = %.2f\n", settings->delta_q);
        }
        else if (choice == 4)
        {
            printf("Контроль давления (1 - включить, 0 - выключить): ");
            if (scanf("%d", &flag) != 1 || (flag != 0 && flag != 1))
            {
                printf("Введите 0 или 1.\n");
                return;
            }
            settings->check_pressure = flag;
        }
        else if (choice == 5)
        {
            printf("Контроль Q (1 - включить, 0 - выключить): ");
            if (scanf("%d", &flag) != 1 || (flag != 0 && flag != 1))
            {
                printf("Введите 0 или 1.\n");
                return;
            }
            settings->check_q = flag;
        }
        else if (choice == 6)
        {
            printf("Статистика (1 - включить, 0 - выключить): ");
            if (scanf("%d", &flag) != 1 || (flag != 0 && flag != 1))
            {
                printf("Введите 0 или 1.\n");
                return;
            }
            settings->show_statistics = flag;
        }
        else if (choice == 7)
        {
            printf("Пошаговый режим (1 - включить, 0 - выключить): ");
            if (scanf("%d", &flag) != 1 || (flag != 0 && flag != 1))
            {
                printf("Введите 0 или 1.\n");
                return;
            }
            settings->step_by_step = flag;
        }
        else
        {
            printf("Такого пункта нет.\n");
        }
    }
}

int process_file(char *filename, Settings *settings)
{
    FILE *input;
    double x, q;
    int line_number = 0;
    int measurement_number = 0;
    int read_status;
    int invalid_count = 0;
    int key;
    State state;
    Statistics stats = {0.0, 0.0, 0, 0, 0};

    input = fopen(filename, "r");

    if (input == NULL)
    {
        printf("Не удалось открыть файл %s\n", filename);
        return 1;
    }

    printf("\nНачата обработка файла: %s\n", filename);

    /* Убираем Enter, оставшийся после ввода пункта меню. */
    if (settings->step_by_step)
    {
        getchar();
    }

    while (1)
    {
        read_status = read_x(input, &x, &line_number);

        if (read_status == 0)
        {
            break;
        }

        if (read_status == -2)
        {
            printf("Ошибка чтения файла.\n");
            fclose(input);
            return 1;
        }

        if (read_status == -1)
        {
            invalid_count++;
            printf("Строка %d: неправильная запись. Пропускаем её.\n",
                   line_number);
            continue;
        }

        if (check_input_range(x) == 0)
        {
            invalid_count++;
            printf("Строка %d: X = %.3f вне диапазона [1; 8].\n",
                   line_number, x);
            continue;
        }

        measurement_number++;
        q = calculate_q(x);
        state = check_state(x, q, settings);

        print_result(measurement_number, x, q, settings, state);

        if (settings->show_statistics == 1)
        {
            update_statistics(&stats, q, measurement_number);
        }

        if (settings->step_by_step == 1)
        {
            printf("Нажмите Enter для следующего измерения...");
            key = getchar();
            while (key != '\n' && key != EOF)
            {
                key = getchar();
            }
        }
    }

    fclose(input);

    printf("\nОбработка завершена.\n");
    printf("Корректных измерений: %d\n", measurement_number);
    printf("Пропущенных записей: %d\n", invalid_count);

    if (measurement_number != EXPECTED_MEASUREMENTS)
    {
        printf("Внимание: ожидалось %d измерений.\n",
               EXPECTED_MEASUREMENTS);
    }

    if (settings->show_statistics == 1)
    {
        print_statistics(&stats);
    }

    return 0;
}
