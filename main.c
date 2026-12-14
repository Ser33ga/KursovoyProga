#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <locale.h>
#include <math.h>
#include "telemetry.h"

int main(void) {
    float web[MAX_POINTS], dbs[MAX_POINTS], iop[MAX_POINTS];
    float q_web[MAX_POINTS], q_dbs[MAX_POINTS], q_iop[MAX_POINTS];
    int st_web[MAX_POINTS], st_dbs[MAX_POINTS], st_iop[MAX_POINTS];
    int state_web[MAX_POINTS], state_dbs[MAX_POINTS], state_iop[MAX_POINTS];
    Incident incidents[MAX_POINTS];
    FileLoadInfo file_info;
    char filename[MAX_FILENAME];
    int n, k, has_data, is_calculated, inc_count, err_count, alarm_count;
    int choice, new_n, new_k, file_res, ch, incomplete_steps, i;
    float limit, new_l, w, d, p;

    setlocale(LC_CTYPE, "RUS");

    n = 0;
    k = DEFAULT_K;
    limit = DEFAULT_L;
    has_data = 0;
    is_calculated = 0;
    inc_count = 0;
    err_count = 0;
    alarm_count = 0;
    incomplete_steps = 0;
    choice = INVALID_CHOICE;
    new_n = 0;
    new_k = DEFAULT_K;
    file_res = 0;
    new_l = DEFAULT_L;
    ch = 0;
    i = 0;
    w = 0.0f;
    d = 0.0f;
    p = 0.0f;
    filename[0] = '\0';

    printf("Программа контроля облачной инфраструктуры (Вариант 3, КТ3).\n");
    printf("Выполняет чтение телеметрии из файла, расчет показателя Q, выявление инцидентов и статистический анализ.\n\n");

    do {
        printf("Текущий режим: отсчетов n = %d, шаг k = %d, порог L = %.2f%%\n", n, k, limit);
        printf("Меню режима работы:\n");
        printf("1 - Загрузить тестовый набор варианта 3 (5 отсчетов)\n");
        printf("2 - Ввести временной ряд вручную\n");
        printf("3 - Загрузить телеметрию из файла\n");
        printf("4 - Настроить параметры анализа (шаг k и порог L)\n");
        printf("5 - Выполнить расчет и вывести результаты анализа\n");
        printf("6 - Показать журнал инцидентов\n");
        printf("7 - Выполнить статистический анализ\n");
        printf("0 - Выход\n");
        printf("Ваш выбор: ");

        if (scanf("%d", &choice) != 1) {
            while ((ch = getchar()) != '\n' && ch != EOF);
            choice = INVALID_CHOICE;
        }

        switch (choice) {
        case MENU_LOAD_TEST:
            n = load_test_data(web, dbs, iop);
            has_data = 1;
            is_calculated = 0;
            incomplete_steps = 0;
            printf("\nЗагружен тестовый набор варианта 3 (%d отсчетов).\n", n);
            print_telemetry(web, dbs, iop, n);
            break;

        case MENU_MANUAL_INPUT:
            printf("\nВведите количество отсчетов (от 1 до %d): ", MAX_POINTS);
            if (scanf("%d", &new_n) != 1 || new_n < 1 || new_n > MAX_POINTS) {
                while ((ch = getchar()) != '\n' && ch != EOF);
                printf("Ошибка: количество отсчетов должно быть от 1 до %d.\n\n", MAX_POINTS);
                break;
            }

            i = 0;
            while (i < new_n) {
                printf("Отсчет %d (WEB DBS IOP): ", i + 1);
                if (scanf("%f %f %f", &w, &d, &p) != INPUT_TRIPLE ||
                    !isfinite(w) || !isfinite(d) || !isfinite(p)) {
                    while ((ch = getchar()) != '\n' && ch != EOF);
                    printf("Ошибка ввода. Введите три конечных числа для отсчета %d.\n", i + 1);
                } else {
                    web[i] = w;
                    dbs[i] = d;
                    iop[i] = p;
                    i++;
                }
            }

            n = new_n;
            has_data = 1;
            is_calculated = 0;
            incomplete_steps = 0;
            printf("\nВведено отсчетов: %d.\n", n);
            print_telemetry(web, dbs, iop, n);
            break;

        case MENU_LOAD_FILE:
            printf("\nВведите имя файла телеметрии (например, telemetry.txt): ");
            if (scanf("%127s", filename) != 1) {
                while ((ch = getchar()) != '\n' && ch != EOF);
                printf("Ошибка ввода имени файла.\n\n");
                break;
            }
            while ((ch = getchar()) != '\n' && ch != EOF);

            file_res = load_from_file(filename, web, dbs, iop, MAX_POINTS, &file_info);
            if (file_res == FILE_ERR_OPEN) {
                printf("Ошибка: не удалось открыть файл \"%s\".\n\n", filename);
            } else if (file_res == FILE_ERR_EMPTY) {
                printf("Ошибка: файл \"%s\" пуст.\n\n", filename);
            } else if (file_res == FILE_ERR_NO_DATA) {
                printf("Ошибка: в файле \"%s\" нет корректных записей.\n", filename);
                printf("Некорректных записей: %d, неизвестных кодов: %d, переполнений массива: %d\n\n",
                    file_info.bad_records, file_info.unknown_comp, file_info.overflow_count);
            } else {
                n = file_res;
                has_data = 1;
                is_calculated = 0;
                incomplete_steps = file_info.incomplete_steps;
                printf("\nЗагружено из файла \"%s\": отсчетов %d (записей: %d).\n",
                    filename, n, file_info.loaded_records);
                if (file_info.bad_records > 0 || file_info.unknown_comp > 0 ||
                    file_info.overflow_count > 0 || file_info.incomplete_steps > 0) {
                    printf("Предупреждения при чтении файла:\n");
                    if (file_info.bad_records > 0) {
                        printf("  Некорректных записей пропущено: %d\n", file_info.bad_records);
                    }
                    if (file_info.unknown_comp > 0) {
                        printf("  Записей с неизвестным кодом компонента: %d\n", file_info.unknown_comp);
                    }
                    if (file_info.overflow_count > 0) {
                        printf("  Пропущено из-за переполнения массива (t > %d): %d\n",
                            MAX_POINTS, file_info.overflow_count);
                    }
                    if (file_info.incomplete_steps > 0) {
                        printf("  Неполных отсчетов (нет части компонентов, подставлено 0.00): %d\n",
                            file_info.incomplete_steps);
                    }
                }
                print_telemetry(web, dbs, iop, n);
            }
            break;

        case MENU_SETTINGS:
            printf("\nТекущие параметры: шаг k = %d, порог L = %.2f%%\n", k, limit);
            printf("Введите новый шаг сравнения k (от 1 до %d): ", MAX_POINTS - 1);
            if (scanf("%d", &new_k) != 1 || new_k < 1 || new_k >= MAX_POINTS) {
                while ((ch = getchar()) != '\n' && ch != EOF);
                printf("Ошибка: шаг k должен быть целым числом от 1 до %d.\n\n", MAX_POINTS - 1);
                break;
            }
            printf("Введите новый порог L (%%, больше 0): ");
            if (scanf("%f", &new_l) != 1 || !isfinite(new_l) || new_l <= 0.0f) {
                while ((ch = getchar()) != '\n' && ch != EOF);
                printf("Ошибка: порог L должен быть положительным числом.\n\n");
                break;
            }
            k = new_k;
            limit = new_l;
            is_calculated = 0;
            printf("Параметры обновлены: k = %d, L = %.2f%%\n", k, limit);
            if (has_data && k >= n) {
                printf("Предупреждение: при k >= n (%d >= %d) для всех отсчетов не хватит предыстории.\n", k, n);
            }
            printf("\n");
            break;

        case MENU_ANALYZE:
            if (!has_data) {
                printf("\nДанные телеметрии не загружены. Выберите пункт 1, 2 или 3.\n\n");
                break;
            }
            err_count = 0;
            err_count += calc_component_series(web, q_web, st_web, n, k);
            err_count += calc_component_series(dbs, q_dbs, st_dbs, n, k);
            err_count += calc_component_series(iop, q_iop, st_iop, n, k);

            alarm_count = 0;
            alarm_count += control_component(q_web, st_web, state_web, n, limit);
            alarm_count += control_component(q_dbs, st_dbs, state_dbs, n, limit);
            alarm_count += control_component(q_iop, st_iop, state_iop, n, limit);

            inc_count = collect_incidents(state_web, state_dbs, state_iop, n, incidents);
            is_calculated = 1;

            printf("\nРезультаты анализа (отсчетов: %d, шаг k = %d, порог L = %.2f%%):\n", n, k, limit);
            print_component_report("WEB", web, q_web, st_web, state_web, n);
            print_component_report("DBS", dbs, q_dbs, st_dbs, state_dbs, n);
            print_component_report("IOP", iop, q_iop, st_iop, state_iop, n);
            printf("\nОшибок вычисления формулы: %d, тревог по компонентам: %d\n", err_count, alarm_count);
            print_incidents(incidents, inc_count);
            printf("\n");
            break;

        case MENU_INCIDENTS:
            if (!has_data) {
                printf("\nДанные телеметрии не загружены. Выберите пункт 1, 2 или 3.\n\n");
                break;
            }
            if (!is_calculated) {
                printf("\nСначала выполните расчет анализа (пункт 5).\n\n");
                break;
            }
            printf("\n");
            print_incidents(incidents, inc_count);
            printf("\n");
            break;

        case MENU_STATS:
            if (!has_data) {
                printf("\nДанные телеметрии не загружены. Выберите пункт 1, 2 или 3.\n\n");
                break;
            }
            if (!is_calculated) {
                err_count = 0;
                err_count += calc_component_series(web, q_web, st_web, n, k);
                err_count += calc_component_series(dbs, q_dbs, st_dbs, n, k);
                err_count += calc_component_series(iop, q_iop, st_iop, n, k);

                alarm_count = 0;
                alarm_count += control_component(q_web, st_web, state_web, n, limit);
                alarm_count += control_component(q_dbs, st_dbs, state_dbs, n, limit);
                alarm_count += control_component(q_iop, st_iop, state_iop, n, limit);

                inc_count = collect_incidents(state_web, state_dbs, state_iop, n, incidents);
                is_calculated = 1;
            }
            print_statistics_report(web, dbs, iop, q_web, q_dbs, q_iop,
                st_web, st_dbs, st_iop, n, k, incomplete_steps);
            break;

        case MENU_EXIT:
            printf("Завершение работы программы.\n");
            break;

        default:
            printf("\nНеверный пункт меню. Повторите выбор.\n\n");
            break;
        }
    } while (choice != MENU_EXIT);

    return 0;
}
