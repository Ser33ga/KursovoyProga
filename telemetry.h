#ifndef TELEMETRY_H
#define TELEMETRY_H

#define MAX_POINTS 100
#define MAX_FILENAME 128
#define TOKEN_LEN 32
#define EXTRA_BUF_LEN 2
#define TEST_POINTS 5
#define DEFAULT_K 3
#define DEFAULT_L 2.0f
#define EPS 1e-6f
#define PERCENT_SCALE 100.0f
#define HALF_DIVISOR 2.0f
#define INTERVAL_PARTS 2
#define MIN_PART_POINTS 2
#define INCIDENT_TYPE_COMBO 1
#define INPUT_TRIPLE 3

#define STATUS_OK 0
#define STATUS_NO_HISTORY 1
#define STATUS_DIV_ZERO 2
#define STATUS_INVALID 3

#define STATE_NORMAL 0
#define STATE_ALARM 1
#define STATE_ERROR -1

#define COMP_UNKNOWN -1
#define COMP_WEB 0
#define COMP_DBS 1
#define COMP_IOP 2

#define FILE_ERR_OPEN -1
#define FILE_ERR_EMPTY -2
#define FILE_ERR_NO_DATA -3
#define FILE_ERR_READ -4
#define FILE_ERR_CLOSE -5

#define CMP_INVALID -2
#define CMP_LESS -1
#define CMP_EQUAL 0
#define CMP_GREATER 1

#define MENU_LOAD_TEST 1
#define MENU_MANUAL_INPUT 2
#define MENU_LOAD_FILE 3
#define MENU_SETTINGS 4
#define MENU_ANALYZE 5
#define MENU_INCIDENTS 6
#define MENU_STATS 7
#define MENU_EXIT 0
#define INVALID_CHOICE -1

typedef struct {
    int time;
    int type;
    int count;
} Incident;

typedef struct {
    int loaded_records;
    int bad_records;
    int unknown_comp;
    int overflow_count;
    int incomplete_steps;
} FileLoadInfo;

/* Загрузка и разбор телеметрии (telemetry.c) */
int load_test_data(float web[], float dbs[], float iop[]);
int load_from_file(const char filename[], float web[], float dbs[], float iop[], int max_points, FileLoadInfo *info);

/* Расчет показателя Q, контроль состояний, инциденты и статистика (analysis.c) */
float calc_derived_q(float x_curr, float x_prev, int *calc_status);
int calc_component_series(const float x[], float q[], int status[], int n, int k);
int check_state(float q, float limit, int calc_status);
int control_component(const float q[], const int status[], int state[], int n, float limit);
int collect_incidents(const int state_web[], const int state_dbs[], const int state_iop[], int n, Incident incidents[]);
float calc_mean(const float a[], int n);
float calc_min(const float a[], int n);
float calc_max(const float a[], int n);
float calc_range(const float a[], int n);
float calc_coefficient_of_variation(const float a[], int n);
int compare_interval_parts(const float a[], int n, float *mean_first, float *mean_second);
int compare_components(const float a[], const float b[], int n, float *mean_a, float *mean_b);
int collect_valid_q(const float q[], const int status[], int n, float valid_q[]);

/* Форматированный вывод результатов (ui.c) */
void print_telemetry(const float web[], const float dbs[], const float iop[], int n);
void print_component_report(const char name[], const float x[], const float q[], const int status[], const int state[], int n);
void print_incidents(const Incident incidents[], int inc_count);
void print_series_stats_row(const char name[], const float a[], int n);
void print_q_stats_row(const char name[], const float q[], const int status[], int n);
void print_part_comparison(const char name[], const float a[], int n);
void print_comp_comparison(const char name_a[], const float a[], const char name_b[], const float b[], int n);
void print_statistics_report(const float web[], const float dbs[], const float iop[],
    const float q_web[], const float q_dbs[], const float q_iop[],
    const int st_web[], const int st_dbs[], const int st_iop[],
    int n, int k, int incomplete_steps);

#endif
