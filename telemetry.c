#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "telemetry.h"

/* Определение кода компонента по строковому обозначению */
static int get_comp_id(const char tok[]) {
    if (strcmp(tok, "WEB") == 0) {
        return COMP_WEB;
    }
    if (strcmp(tok, "DBS") == 0) {
        return COMP_DBS;
    }
    if (strcmp(tok, "IOP") == 0) {
        return COMP_IOP;
    }
    return COMP_UNKNOWN;
}

/* Загрузка встроенного тестового набора варианта 3 */
int load_test_data(float web[], float dbs[], float iop[]) {
    float test_web[TEST_POINTS] = { 45.5f, 46.0f, 46.5f, 47.0f, 52.9f };
    float test_dbs[TEST_POINTS] = { 55.6f, 53.6f, 57.0f, 55.0f, 53.0f };
    float test_iop[TEST_POINTS] = { 33.9f, 33.1f, 32.4f, 31.6f, 30.9f };
    int i;

    for (i = 0; i < TEST_POINTS; i++) {
        web[i] = test_web[i];
        dbs[i] = test_dbs[i];
        iop[i] = test_iop[i];
    }

    return TEST_POINTS;
}

/* Чтение телеметрии формата В из файла через fscanf с проверкой ошибок */
int load_from_file(const char filename[], float web[], float dbs[], float iop[], int max_points, FileLoadInfo *info) {
    FILE *in;
    float tmp_web[MAX_POINTS] = { 0 }, tmp_dbs[MAX_POINTS] = { 0 }, tmp_iop[MAX_POINTS] = { 0 };
    int has_web[MAX_POINTS] = { 0 }, has_dbs[MAX_POINTS] = { 0 }, has_iop[MAX_POINTS] = { 0 };
    char tok_comp[TOKEN_LEN], extra[EXTRA_BUF_LEN];
    int i, t = 0, max_t = 0, any_tokens = 0, comp_id = COMP_UNKNOWN;
    int read_res = 0, read_err = 0, close_err = 0;
    float val = 0.0f;

    if (info == NULL || filename == NULL || web == NULL || dbs == NULL || iop == NULL || max_points < 1) {
        return FILE_ERR_OPEN;
    }
    if (max_points > MAX_POINTS) {
        max_points = MAX_POINTS;
    }

    info->loaded_records = 0;
    info->bad_records = 0;
    info->unknown_comp = 0;
    info->overflow_count = 0;
    info->incomplete_steps = 0;

    in = fopen(filename, "r");
    if (in == NULL) {
        return FILE_ERR_OPEN;
    }

    while ((read_res = fscanf(in, "%31s%*[ \t]%d%*[ \t]%f", tok_comp, &t, &val)) != EOF) {
        any_tokens = 1;

        if (read_res != INPUT_TRIPLE) {
            info->bad_records++;
            fscanf(in, "%*[^\n]");
            continue;
        }

        if (fscanf(in, "%1[^ \t\r\n]", extra) == 1) {
            info->bad_records++;
            fscanf(in, "%*[^\n]");
            continue;
        }

        if (t < 1 || !isfinite(val)) {
            info->bad_records++;
            continue;
        }

        comp_id = get_comp_id(tok_comp);
        if (comp_id == COMP_UNKNOWN) {
            info->unknown_comp++;
            continue;
        }

        if (t > max_points) {
            info->overflow_count++;
            continue;
        }

        if (comp_id == COMP_WEB) {
            tmp_web[t - 1] = val;
            has_web[t - 1] = 1;
        } else if (comp_id == COMP_DBS) {
            tmp_dbs[t - 1] = val;
            has_dbs[t - 1] = 1;
        } else {
            tmp_iop[t - 1] = val;
            has_iop[t - 1] = 1;
        }

        if (t > max_t) {
            max_t = t;
        }
        info->loaded_records++;
    }

    if (ferror(in)) {
        read_err = 1;
    }
    if (fclose(in) != 0) {
        close_err = 1;
    }

    if (read_err) {
        return FILE_ERR_READ;
    }
    if (close_err) {
        return FILE_ERR_CLOSE;
    }

    if (!any_tokens) {
        return FILE_ERR_EMPTY;
    }
    if (max_t == 0) {
        return FILE_ERR_NO_DATA;
    }

    for (i = 0; i < max_t; i++) {
        web[i] = tmp_web[i];
        dbs[i] = tmp_dbs[i];
        iop[i] = tmp_iop[i];
        if (!has_web[i] || !has_dbs[i] || !has_iop[i]) {
            info->incomplete_steps++;
        }
    }

    return max_t;
}
