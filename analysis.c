#define _CRT_SECURE_NO_WARNINGS
#include <stddef.h>
#include <math.h>
#include "telemetry.h"

/* Расчет симметрированного относительного изменения Q для пары отсчетов */
float calc_derived_q(float x_curr, float x_prev, int *calc_status) {
    float denom, q;

    if (calc_status == NULL) {
        return 0.0f;
    }

    if (!isfinite(x_curr) || !isfinite(x_prev)) {
        *calc_status = STATUS_INVALID;
        return 0.0f;
    }

    denom = (fabsf(x_curr) + fabsf(x_prev)) / HALF_DIVISOR;
    if (denom < EPS) {
        *calc_status = STATUS_DIV_ZERO;
        return 0.0f;
    }

    q = PERCENT_SCALE * (x_curr - x_prev) / denom;
    if (!isfinite(q)) {
        *calc_status = STATUS_INVALID;
        return 0.0f;
    }

    *calc_status = STATUS_OK;
    return q;
}

/* Расчет ряда производных показателей Q для одного компонента */
int calc_component_series(const float x[], float q[], int status[], int n, int k) {
    int i, err_count;

    err_count = 0;

    for (i = 0; i < n; i++) {
        if (i < k) {
            status[i] = STATUS_NO_HISTORY;
            q[i] = 0.0f;
        } else {
            q[i] = calc_derived_q(x[i], x[i - k], &status[i]);
            if (status[i] == STATUS_DIV_ZERO || status[i] == STATUS_INVALID) {
                err_count++;
            }
        }
    }

    return err_count;
}

/* Определение состояния компонента по значению Q и статусу расчета */
int check_state(float q, float limit, int calc_status) {
    if (calc_status == STATUS_NO_HISTORY) {
        return STATE_NORMAL;
    }
    if (calc_status != STATUS_OK) {
        return STATE_ERROR;
    }
    if (q < -limit || q > limit) {
        return STATE_ALARM;
    }
    return STATE_NORMAL;
}

/* Контроль состояний всех отсчетов одного компонента */
int control_component(const float q[], const int status[], int state[], int n, float limit) {
    int i, alarm_count;

    alarm_count = 0;

    for (i = 0; i < n; i++) {
        state[i] = check_state(q[i], limit, status[i]);
        if (state[i] == STATE_ALARM) {
            alarm_count++;
        }
    }

    return alarm_count;
}

/* Выявление инцидентов по логическому правилу варианта 3 */
int collect_incidents(const int state_web[], const int state_dbs[], const int state_iop[], int n, Incident incidents[]) {
    int i, inc_count;

    inc_count = 0;

    for (i = 0; i < n; i++) {
        if (state_web[i] == STATE_ALARM &&
            (state_dbs[i] == STATE_ALARM || state_iop[i] == STATE_ALARM)) {
            incidents[inc_count].time = i + 1;
            incidents[inc_count].type = INCIDENT_TYPE_COMBO;
            incidents[inc_count].count =
                (state_web[i] == STATE_ALARM) +
                (state_dbs[i] == STATE_ALARM) +
                (state_iop[i] == STATE_ALARM);
            inc_count++;
        }
    }

    return inc_count;
}

/* Среднее арифметическое элементов массива */
float calc_mean(const float a[], int n) {
    int i;
    float sum;

    if (a == NULL || n <= 0) {
        return 0.0f;
    }

    sum = 0.0f;
    for (i = 0; i < n; i++) {
        sum += a[i];
    }

    return sum / (float)n;
}

/* Минимальное значение в массиве */
float calc_min(const float a[], int n) {
    int i;
    float min_val;

    if (a == NULL || n <= 0) {
        return 0.0f;
    }

    min_val = a[0];
    for (i = 1; i < n; i++) {
        if (a[i] < min_val) {
            min_val = a[i];
        }
    }

    return min_val;
}

/* Максимальное значение в массиве */
float calc_max(const float a[], int n) {
    int i;
    float max_val;

    if (a == NULL || n <= 0) {
        return 0.0f;
    }

    max_val = a[0];
    for (i = 1; i < n; i++) {
        if (a[i] > max_val) {
            max_val = a[i];
        }
    }

    return max_val;
}

/* Размах выборки (max - min) */
float calc_range(const float a[], int n) {
    if (a == NULL || n <= 0) {
        return 0.0f;
    }

    return calc_max(a, n) - calc_min(a, n);
}

/* Коэффициент вариации в процентах (0 при mean == 0 или пустом массиве) */
float calc_coefficient_of_variation(const float a[], int n) {
    int i;
    float mean, diff, sq_sum, std_dev;

    if (a == NULL || n <= 0) {
        return 0.0f;
    }

    mean = calc_mean(a, n);
    if (fabsf(mean) < EPS) {
        return 0.0f;
    }

    sq_sum = 0.0f;
    for (i = 0; i < n; i++) {
        diff = a[i] - mean;
        sq_sum += diff * diff;
    }

    std_dev = sqrtf(sq_sum / (float)n);
    return PERCENT_SCALE * std_dev / fabsf(mean);
}

/* Сравнение средних первой [0..n/2-1] и второй [n/2..n-1] частей интервала */
int compare_interval_parts(const float a[], int n, float *mean_first, float *mean_second) {
    int half;
    float m1, m2;

    if (mean_first != NULL) {
        *mean_first = 0.0f;
    }
    if (mean_second != NULL) {
        *mean_second = 0.0f;
    }
    if (a == NULL || n < MIN_PART_POINTS || mean_first == NULL || mean_second == NULL) {
        return CMP_INVALID;
    }

    half = n / INTERVAL_PARTS;
    m1 = calc_mean(a, half);
    m2 = calc_mean(a + half, n - half);

    *mean_first = m1;
    *mean_second = m2;

    if (m2 - m1 > EPS) {
        return CMP_GREATER;
    }
    if (m1 - m2 > EPS) {
        return CMP_LESS;
    }
    return CMP_EQUAL;
}

/* Сравнение двух компонентов по среднему значению ряда */
int compare_components(const float a[], const float b[], int n, float *mean_a, float *mean_b) {
    float ma, mb;

    if (mean_a != NULL) {
        *mean_a = 0.0f;
    }
    if (mean_b != NULL) {
        *mean_b = 0.0f;
    }
    if (a == NULL || b == NULL || n <= 0 || mean_a == NULL || mean_b == NULL) {
        return CMP_INVALID;
    }

    ma = calc_mean(a, n);
    mb = calc_mean(b, n);

    *mean_a = ma;
    *mean_b = mb;

    if (ma - mb > EPS) {
        return CMP_GREATER;
    }
    if (mb - ma > EPS) {
        return CMP_LESS;
    }
    return CMP_EQUAL;
}

/* Отбор корректно вычисленных значений Q со статусом STATUS_OK */
int collect_valid_q(const float q[], const int status[], int n, float valid_q[]) {
    int i, count;

    if (q == NULL || status == NULL || valid_q == NULL || n <= 0) {
        return 0;
    }

    count = 0;
    for (i = 0; i < n; i++) {
        if (status[i] == STATUS_OK) {
            valid_q[count] = q[i];
            count++;
        }
    }

    return count;
}
