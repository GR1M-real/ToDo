#include "task.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

static void format_dt_file(DateTime dt, char *buf, size_t size) {
    if (dt.year == 0) {
        snprintf(buf, size, "-");
    } else {
        snprintf(buf, size, "%04d-%02d-%02d %02d:%02d",
                 dt.year, dt.month, dt.day, dt.hour, dt.minute);
    }
}

Status save_tasks(const TaskList *list, const char *filename) {
    if (!list || !filename) return ERR_FILE;

    FILE *fp = fopen(filename, "w");
    if (!fp) return ERR_FILE;

    for (const Task *t = list->head; t != NULL; t = t->next) {
        char deadline_str[20], start_str[20], finish_str[20];
        format_dt_file(t->deadline, deadline_str, sizeof(deadline_str));
        format_dt_file(t->actual_start, start_str, sizeof(start_str));
        format_dt_file(t->actual_finish, finish_str, sizeof(finish_str));

        fprintf(fp, "%d|%s|%s|", t->id, t->title, t->leader);

        if (t->member_count == 0) {
            fprintf(fp, "-");
        } else {
            for (int i = 0; i < t->member_count; i++) {
                fprintf(fp, "%s%s", t->members[i], (i + 1 < t->member_count) ? ";" : "");
            }
        }

        int prereq_id = t->prerequisite ? t->prerequisite->id : 0;
        fprintf(fp, "|%.2f|%s|%s|%s|%s|%s|%d\n",
                t->estimate_hours,
                deadline_str,
                start_str,
                finish_str,
                progress_name(t->progress),
                timeliness_name(t->timeliness),
                prereq_id);
    }

    fclose(fp);
    return OK;
}

/* --- Two-Pass Load Helpers --- */

static bool parse_int_strict(const char *s, int *out) {
    if (!s || s[0] == '\0') return false;
    char *end;
    long val = strtol(s, &end, 10);
    if (*end != '\0') return false;
    *out = (int)val;
    return true;
}

static bool parse_double_strict(const char *s, double *out) {
    if (!s || s[0] == '\0') return false;
    char *end;
    double val = strtod(s, &end);
    if (*end != '\0') return false;
    *out = val;
    return true;
}

static bool parse_progress(const char *s, Progress *out) {
    if (strcmp(s, "NOT_STARTED") == 0) { *out = NOT_STARTED; return true; }
    if (strcmp(s, "IN_PROGRESS") == 0) { *out = IN_PROGRESS; return true; }
    if (strcmp(s, "COMPLETED") == 0)   { *out = COMPLETED;   return true; }
    return false;
}

static bool parse_timeliness(const char *s, Timeliness *out) {
    if (strcmp(s, "PENDING") == 0) { *out = PENDING; return true; }
    if (strcmp(s, "ON_TIME") == 0) { *out = ON_TIME; return true; }
    if (strcmp(s, "LATE") == 0)    { *out = LATE;    return true; }
    return false;
}

static int split_pipes(char *line, char *fields[], int max_fields) {
    int count = 0;
    char *p = line;
    fields[count++] = p;
    while (*p && count < max_fields) {
        if (*p == '|') {
            *p = '\0';
            fields[count++] = p + 1;
        }
        p++;
    }
    /* Ensure there are no extra pipes beyond max_fields */
    while (*p) {
        if (*p == '|') return -1;
        p++;
    }
    return count;
}

typedef struct {
    Task *task;
    int prereq_id;
} PendingPrereq;

Status load_tasks(TaskList *list, const char *filename) {
    if (!list || !filename) return ERR_FILE;

    FILE *fp = fopen(filename, "r");
    if (!fp) {
        /* Section 5.3: missing file is not an error */
        return OK;
    }

    size_t cap = 32, pending_count = 0;
    PendingPrereq *pending = (PendingPrereq *)malloc(cap * sizeof(PendingPrereq));
    if (!pending) {
        fclose(fp);
        return ERR_NO_MEMORY;
    }

    char line[512];
    int line_num = 0;

    /* PASS 1: Build doubly linked list and validate fields */
    while (fgets(line, sizeof(line), fp)) {
        line_num++;
        line[strcspn(line, "\r\n")] = '\0';
        if (line[0] == '\0') continue;

        /* Skip header row if present */
        if (line_num == 1 && strncmp(line, "id|title|", 9) == 0) continue;

        char *f[11];
        if (split_pipes(line, f, 11) != 11) {
            fprintf(stderr, "[Load line %d] Malformed line (expected 11 fields).\n", line_num);
            continue;
        }

        int id, prereq_id;
        double est;
        DateTime deadline, start = {0}, finish = {0};
        Progress prog;
        Timeliness time_status;

        if (!parse_int_strict(f[0], &id) || id <= 0) {
            fprintf(stderr, "[Load line %d] Invalid task ID.\n", line_num);
            continue;
        }
        if (find_task(list, id) != NULL) {
            fprintf(stderr, "[Load line %d] Duplicate task ID %d.\n", line_num, id);
            continue;
        }
        if (f[1][0] == '\0' || strlen(f[1]) >= MAX_TITLE_LEN ||
            f[2][0] == '\0' || strlen(f[2]) >= MAX_NAME_LEN) {
            fprintf(stderr, "[Load line %d] Invalid title or leader length.\n", line_num);
            continue;
        }
        if (!parse_double_strict(f[4], &est) || est <= 0.0) {
            fprintf(stderr, "[Load line %d] Invalid estimate.\n", line_num);
            continue;
        }
        if (!parse_datetime(f[5], &deadline)) {
            fprintf(stderr, "[Load line %d] Invalid deadline.\n", line_num);
            continue;
        }
        if (strcmp(f[6], "-") != 0 && !parse_datetime(f[6], &start)) {
            fprintf(stderr, "[Load line %d] Invalid start timestamp.\n", line_num);
            continue;
        }
        if (strcmp(f[7], "-") != 0 && !parse_datetime(f[7], &finish)) {
            fprintf(stderr, "[Load line %d] Invalid finish timestamp.\n", line_num);
            continue;
        }
        if (!parse_progress(f[8], &prog) || !parse_timeliness(f[9], &time_status)) {
            fprintf(stderr, "[Load line %d] Invalid progress or timeliness enum.\n", line_num);
            continue;
        }
        if (!parse_int_strict(f[10], &prereq_id) || prereq_id < 0) {
            fprintf(stderr, "[Load line %d] Invalid prerequisite ID.\n", line_num);
            continue;
        }

        /* State-timestamp consistency checks */
        bool valid_state = true;
        if (prog == NOT_STARTED && (start.year != 0 || finish.year != 0 || time_status != PENDING)) {
            valid_state = false;
        } else if (prog == IN_PROGRESS && (start.year == 0 || finish.year != 0 || time_status != PENDING)) {
            valid_state = false;
        } else if (prog == COMPLETED && (start.year == 0 || finish.year == 0 ||
                   compare_datetime(finish, start) < 0 || time_status == PENDING)) {
            valid_state = false;
        }
        if (!valid_state) {
            fprintf(stderr, "[Load line %d] Inconsistent status/timestamps for task %d.\n", line_num, id);
            continue;
        }

        Task *t = create_task(id, f[1], f[2], est, deadline);
        if (!t) {
            free(pending);
            fclose(fp);
            return ERR_NO_MEMORY;
        }

        /* Parse semicolon-separated members */
        bool bad_members = false;
        if (strcmp(f[3], "-") != 0) {
            char *m_tok = strtok(f[3], ";");
            while (m_tok) {
                if (strlen(m_tok) >= MAX_NAME_LEN || add_member(t, m_tok) != OK) {
                    bad_members = true;
                    break;
                }
                m_tok = strtok(NULL, ";");
            }
        }
        if (bad_members) {
            fprintf(stderr, "[Load line %d] Invalid team members for task %d.\n", line_num, id);
            free(t);
            continue;
        }

        t->actual_start = start;
        t->actual_finish = finish;
        t->progress = prog;
        t->timeliness = time_status;

        append_task(list, t);

        if (prereq_id > 0) {
            if (pending_count == cap) {
                cap *= 2;
                PendingPrereq *tmp = (PendingPrereq *)realloc(pending, cap * sizeof(PendingPrereq));
                if (!tmp) {
                    free(pending);
                    fclose(fp);
                    return ERR_NO_MEMORY;
                }
                pending = tmp;
            }
            pending[pending_count].task = t;
            pending[pending_count].prereq_id = prereq_id;
            pending_count++;
        }
    }

    fclose(fp);

    /* PASS 2: Link prerequisites and detect missing IDs / cycles */
    for (size_t i = 0; i < pending_count; i++) {
        Task *t = pending[i].task;
        int pid = pending[i].prereq_id;
        Task *prereq = find_task(list, pid);

        if (!prereq) {
            fprintf(stderr, "[Load] Task %d references unknown prerequisite %d (cleared).\n", t->id, pid);
        } else if (prereq == t) {
            fprintf(stderr, "[Load] Task %d cannot depend on itself (cleared).\n", t->id);
        } else if (creates_cycle(t, prereq)) {
            fprintf(stderr, "[Load] Task %d -> %d would create a cycle (cleared).\n", t->id, pid);
        } else {
            t->prerequisite = prereq;
        }
    }

    free(pending);
    return OK;
}
