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

/* Чтение очередного токена с возможностью остановки на границе строки */
static int read_token(FILE *in, char buf[], int buf_size, int stop_at_newline) {
    int ch, len;

    while ((ch = fgetc(in)) != EOF) {
        if (stop_at_newline && ch == '\n') {
            return 0;
        }
        if (ch != ' ' && ch != '\t' && ch != '\r' && ch != '\n') {
            break;
        }
    }
    if (ch == EOF) {
        return 0;
    }

    len = 0;
    while (ch != EOF && ch != ' ' && ch != '\t' && ch != '\r' && ch != '\n') {
        if (len < buf_size - 1) {
            buf[len] = (char)ch;
            len++;
        }
        ch = fgetc(in);
    }
    buf[len] = '\0';

    if (ch == '\n') {
        ungetc(ch, in);
    }
    return 1;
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

/* Чтение телеметрии формата В из файла с проверкой ошибок */
int load_from_file(const char filename[], float web[], float dbs[], float iop[], int max_points, FileLoadInfo *info) {
    FILE *in;
    float tmp_web[MAX_POINTS], tmp_dbs[MAX_POINTS], tmp_iop[MAX_POINTS];
    int has_web[MAX_POINTS], has_dbs[MAX_POINTS], has_iop[MAX_POINTS];
    char tok_comp[TOKEN_LEN], tok_time[TOKEN_LEN], tok_val[TOKEN_LEN];
    char pending_tok[TOKEN_LEN];
    char extra;
    int i, t, max_t, any_tokens, comp_id, has_pending, time_ok, val_ok;
    float val;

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

    for (i = 0; i < max_points; i++) {
        tmp_web[i] = 0.0f;
        tmp_dbs[i] = 0.0f;
        tmp_iop[i] = 0.0f;
        has_web[i] = 0;
        has_dbs[i] = 0;
        has_iop[i] = 0;
    }

    t = 0;
    val = 0.0f;
    comp_id = COMP_UNKNOWN;
    max_t = 0;
    any_tokens = 0;
    has_pending = 0;
    pending_tok[0] = '\0';

    while (has_pending || read_token(in, tok_comp, TOKEN_LEN, 0)) {
        if (has_pending) {
            strcpy(tok_comp, pending_tok);
            has_pending = 0;
        }
        any_tokens = 1;

        if (!read_token(in, tok_time, TOKEN_LEN, 1)) {
            info->bad_records++;
            continue;
        }

        time_ok = (sscanf(tok_time, "%d%c", &t, &extra) == 1 && t >= 1);
        if (!time_ok && get_comp_id(tok_time) != COMP_UNKNOWN) {
            strcpy(pending_tok, tok_time);
            has_pending = 1;
            info->bad_records++;
            continue;
        }

        if (!read_token(in, tok_val, TOKEN_LEN, 1)) {
            info->bad_records++;
            continue;
        }

        val_ok = (sscanf(tok_val, "%f%c", &val, &extra) == 1 && isfinite(val));
        if (!val_ok && get_comp_id(tok_val) != COMP_UNKNOWN) {
            strcpy(pending_tok, tok_val);
            has_pending = 1;
            info->bad_records++;
            continue;
        }

        if (!time_ok || !val_ok) {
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

    fclose(in);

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
