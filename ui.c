#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include "telemetry.h"

/* Вывод таблицы исходных временных рядов */
void print_telemetry(const float web[], const float dbs[], const float iop[], int n) {
    int i;

    printf("\nИсходные данные телеметрии:\n");
    printf("%-7s %-10s %-10s %-10s\n", "Отсчет", "WEB", "DBS", "IOP");
    for (i = 0; i < n; i++) {
        printf("%-7d %-10.2f %-10.2f %-10.2f\n", i + 1, web[i], dbs[i], iop[i]);
    }
    printf("\n");
}

/* Вывод таблицы результатов анализа для одного компонента */
void print_component_report(const char name[], const float x[], const float q[], const int status[], const int state[], int n) {
    int i;

    printf("\nКомпонент %s:\n", name);
    printf("%-7s %-10s %-14s %-12s\n", "Отсчет", "Значение", "Q (%)", "Состояние");
    for (i = 0; i < n; i++) {
        printf("%-7d %-10.2f ", i + 1, x[i]);
        if (status[i] == STATUS_NO_HISTORY) {
            printf("%-14s ", "--- (i < k)");
        } else if (status[i] == STATUS_DIV_ZERO) {
            printf("%-14s ", "ОШИБКА (/0)");
        } else if (status[i] == STATUS_INVALID) {
            printf("%-14s ", "ОШИБКА (число)");
        } else {
            printf("%-+14.2f ", q[i]);
        }

        if (state[i] == STATE_ALARM) {
            printf("ТРЕВОГА\n");
        } else if (state[i] == STATE_ERROR) {
            printf("ОШИБКА\n");
        } else {
            printf("НОРМА\n");
        }
    }
}

/* Вывод журнала выявленных инцидентов */
void print_incidents(const Incident incidents[], int inc_count) {
    int i;

    printf("Журнал инцидентов (правило: WEB в ТРЕВОГА и хотя бы один другой в ТРЕВОГА):\n");
    if (inc_count == 0) {
        printf("Инцидентов не обнаружено.\n");
    } else {
        for (i = 0; i < inc_count; i++) {
            printf("  Отсчет %d: инцидент (тип %d, проблемных узлов: %d)\n",
                incidents[i].time, incidents[i].type, incidents[i].count);
        }
    }
}

/* Вывод строки статистик для исходного временного ряда компонента */
void print_series_stats_row(const char name[], const float a[], int n) {
    float mean, min_val, max_val, range, cv;

    mean = calc_mean(a, n);
    min_val = calc_min(a, n);
    max_val = calc_max(a, n);
    range = calc_range(a, n);
    cv = calc_coefficient_of_variation(a, n);

    printf("%-10s %-10.2f %-10.2f %-10.2f %-10.2f %-14.2f\n",
        name, mean, min_val, max_val, range, cv);
}

/* Вывод строки статистик по корректным значениям Q компонента */
void print_q_stats_row(const char name[], const float q[], const int status[], int n) {
    float valid_q[MAX_POINTS];
    int m;
    float mean, min_val, max_val, range, cv;

    m = collect_valid_q(q, status, n, valid_q);
    if (m == 0) {
        printf("%-10s %-7d --- (нет корректных значений Q)\n", name, m);
        return;
    }

    mean = calc_mean(valid_q, m);
    min_val = calc_min(valid_q, m);
    max_val = calc_max(valid_q, m);
    range = calc_range(valid_q, m);
    cv = calc_coefficient_of_variation(valid_q, m);

    printf("%-10s %-7d %-+12.2f %-+10.2f %-+10.2f %-11.2f %-14.2f\n",
        name, m, mean, min_val, max_val, range, cv);
}

/* Вывод результата сравнения первой и второй частей интервала */
void print_part_comparison(const char name[], const float a[], int n) {
    float m1, m2;
    int cmp;

    cmp = compare_interval_parts(a, n, &m1, &m2);
    if (cmp == CMP_GREATER) {
        printf("  %-4s: часть 1 = %.2f, часть 2 = %.2f (разница %+.2f) -> рост\n",
            name, m1, m2, m2 - m1);
    } else if (cmp == CMP_LESS) {
        printf("  %-4s: часть 1 = %.2f, часть 2 = %.2f (разница %+.2f) -> снижение\n",
            name, m1, m2, m2 - m1);
    } else if (cmp == CMP_EQUAL) {
        printf("  %-4s: часть 1 = %.2f, часть 2 = %.2f (разница 0.00) -> без изменений\n",
            name, m1, m2);
    }
}

/* Вывод результата сравнения двух компонентов по среднему значению */
void print_comp_comparison(const char name_a[], const float a[], const char name_b[], const float b[], int n) {
    float ma, mb;
    int cmp;

    cmp = compare_components(a, b, n, &ma, &mb);
    if (cmp == CMP_GREATER) {
        printf("  %s vs %s: %.2f vs %.2f -> %s выше на %.2f\n",
            name_a, name_b, ma, mb, name_a, ma - mb);
    } else if (cmp == CMP_LESS) {
        printf("  %s vs %s: %.2f vs %.2f -> %s выше на %.2f\n",
            name_a, name_b, ma, mb, name_b, mb - ma);
    } else if (cmp == CMP_EQUAL) {
        printf("  %s vs %s: %.2f vs %.2f -> средние значения равны\n",
            name_a, name_b, ma, mb);
    }
}

/* Вывод сводного отчета статистического анализа */
void print_statistics_report(const float web[], const float dbs[], const float iop[],
    const float q_web[], const float q_dbs[], const float q_iop[],
    const int st_web[], const int st_dbs[], const int st_iop[],
    int n, int k, int incomplete_steps) {
    int half;

    printf("\nСтатистический анализ (отсчетов n = %d, шаг k = %d):\n", n, k);
    if (incomplete_steps > 0) {
        printf("Предупреждение: в данных %d неполных отсчетов (подставлено 0.00), оценки могут быть смещены.\n",
            incomplete_steps);
    }

    printf("\n1. Статистики исходных рядов телеметрии (web[], dbs[], iop[]):\n");
    printf("%-10s %-10s %-10s %-10s %-10s %-14s\n",
        "Компонент", "Среднее", "Min", "Max", "Размах", "Коэф. вар. (%)");
    print_series_stats_row("WEB", web, n);
    print_series_stats_row("DBS", dbs, n);
    print_series_stats_row("IOP", iop, n);

    printf("\n2. Статистики производного показателя Q (q_web[], q_dbs[], q_iop[], статус OK):\n");
    printf("%-10s %-7s %-12s %-10s %-10s %-11s %-14s\n",
        "Компонент", "Кол-во", "Среднее (%)", "Min (%)", "Max (%)", "Размах (%)", "Коэф. вар. (%)");
    print_q_stats_row("WEB", q_web, st_web, n);
    print_q_stats_row("DBS", q_dbs, st_dbs, n);
    print_q_stats_row("IOP", q_iop, st_iop, n);

    printf("\n3. Сравнение частей интервала (исходные ряды):\n");
    if (n < MIN_PART_POINTS) {
        printf("  Недостаточно отсчетов (n = %d < %d) для разбиения интервала на две части.\n",
            n, MIN_PART_POINTS);
    } else {
        half = n / INTERVAL_PARTS;
        printf("  Первая часть: отсчеты 1..%d (%d шт.), вторая часть: отсчеты %d..%d (%d шт.)\n",
            half, half, half + 1, n, n - half);
        print_part_comparison("WEB", web, n);
        print_part_comparison("DBS", dbs, n);
        print_part_comparison("IOP", iop, n);
    }

    printf("\n4. Сравнение компонентов между собой (по среднему уровню):\n");
    print_comp_comparison("WEB", web, "DBS", dbs, n);
    print_comp_comparison("WEB", web, "IOP", iop, n);
    print_comp_comparison("DBS", dbs, "IOP", iop, n);
    printf("\n");
}
