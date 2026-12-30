#ifndef TODO_TASK_H
#define TODO_TASK_H

#include <stdbool.h>
#include "datetime.h"

/* Field limits (including space for null terminator '\0') */
#define MAX_TITLE_LEN    64  /* At most 63 characters */
#define MAX_NAME_LEN     32  /* At most 31 characters */
#define MAX_TEAM_MEMBERS 5   /* 0 to 5 additional members */

/* --- Enums --- */

typedef enum { NOT_STARTED, IN_PROGRESS, COMPLETED } Progress;
typedef enum { PENDING, ON_TIME, LATE } Timeliness;

typedef enum {
    OK, ERR_NOT_FOUND, ERR_DUPLICATE_ID, ERR_INVALID_INPUT,
    ERR_WRONG_STATE, ERR_BLOCKED, ERR_SELF_DEPENDENCY, ERR_CYCLE,
    ERR_TIME_ORDER, ERR_HAS_DEPENDENTS, ERR_FILE, ERR_NO_MEMORY
} Status;

typedef struct Task {
    int id;
    char title[MAX_TITLE_LEN];
    char leader[MAX_NAME_LEN];
    char members[MAX_TEAM_MEMBERS][MAX_NAME_LEN];
    int member_count;
    double estimate_hours;

    DateTime deadline;
    DateTime actual_start;
    DateTime actual_finish;

    Progress progress;
    Timeliness timeliness;

    struct Task *prev;
    struct Task *next;
    struct Task *prerequisite;
} Task;

typedef struct {
    Task *head;
    Task *tail;
    int count;
} TaskList;

/* List management */
void list_init(TaskList *list);
Task *create_task(int id, const char *title, const char *leader, double estimate_hours, DateTime deadline);
Status add_member(Task *task, const char *name);
void append_task(TaskList *list, Task *task);
Task *find_task(const TaskList *list, int id);
Status remove_task(TaskList *list, int id);
void free_list(TaskList *list);
Status set_prerequisite(TaskList *list, Task *task, int prereq_id);
int count_dependents(const TaskList *list, int id);
bool creates_cycle(const Task *task, const Task *candidate_prereq);

/* Status changes */
Status start_task(Task *task, DateTime start);
Status complete_task(Task *task, DateTime finish);
Timeliness evaluate_timeliness(DateTime finish, DateTime deadline);
void set_deadline(Task *task, DateTime deadline);

/* Persistence & Output */
Status save_tasks(const TaskList *list, const char *filename);
Status load_tasks(TaskList *list, const char *filename);
void print_task(const Task *task);
void display_forward(const TaskList *list);
void display_reverse(const TaskList *list);
const char *progress_name(Progress p);
const char *timeliness_name(Timeliness t);

#endif //TODO_TASK_H
