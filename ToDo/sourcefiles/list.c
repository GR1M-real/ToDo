#include "task.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

/* --- 5.1 List Management --- */

void list_init(TaskList *list) {
    if (!list) return;
    list->head = NULL;
    list->tail = NULL;
    list->count = 0;
}

Task *create_task(int id, const char *title, const char *leader, double estimate_hours, DateTime deadline) {
    Task *t = (Task *)calloc(1, sizeof(Task));
    if (!t) return NULL;

    t->id = id;
    snprintf(t->title, sizeof(t->title), "%s", title ? title : "");
    snprintf(t->leader, sizeof(t->leader), "%s", leader ? leader : "");
    t->member_count = 0;
    t->estimate_hours = estimate_hours;

    t->deadline = deadline;
    t->actual_start = (DateTime){0};
    t->actual_finish = (DateTime){0};

    t->progress = NOT_STARTED;
    t->timeliness = PENDING;

    t->prev = NULL;
    t->next = NULL;
    t->prerequisite = NULL;

    return t;
}

Status add_member(Task *task, const char *name) {
    if (!task || !name || name[0] == '\0' || task->member_count >= MAX_TEAM_MEMBERS) {
        return ERR_INVALID_INPUT;
    }
    snprintf(task->members[task->member_count], MAX_NAME_LEN, "%s", name);
    task->member_count++;
    return OK;
}

void append_task(TaskList *list, Task *task) {
    if (!list || !task) return;

    task->next = NULL;
    task->prev = list->tail;

    if (list->tail) {
        list->tail->next = task;
    } else {
        list->head = task;
    }
    list->tail = task;
    list->count++;
}

Task *find_task(const TaskList *list, int id) {
    if (!list) return NULL;
    for (Task *cur = list->head; cur != NULL; cur = cur->next) {
        if (cur->id == id) return cur;
    }
    return NULL;
}

int count_dependents(const TaskList *list, int id) {
    if (!list) return 0;
    int dependents = 0;
    for (const Task *cur = list->head; cur != NULL; cur = cur->next) {
        if (cur->prerequisite && cur->prerequisite->id == id) {
            dependents++;
        }
    }
    return dependents;
}

Status remove_task(TaskList *list, int id) {
    if (!list) return ERR_NOT_FOUND;

    Task *target = find_task(list, id);
    if (!target) return ERR_NOT_FOUND;

    if (count_dependents(list, id) > 0) {
        return ERR_HAS_DEPENDENTS;
    }

    if (target->prev) {
        target->prev->next = target->next;
    } else {
        list->head = target->next;
    }

    if (target->next) {
        target->next->prev = target->prev;
    } else {
        list->tail = target->prev;
    }

    list->count--;
    free(target);
    return OK;
}

void free_list(TaskList *list) {
    if (!list) return;
    Task *cur = list->head;
    while (cur) {
        Task *next = cur->next;
        free(cur);
        cur = next;
    }
    list_init(list);
}

bool creates_cycle(const Task *task, const Task *candidate_prereq) {
    if (!task || !candidate_prereq) return false;
    for (const Task *cur = candidate_prereq; cur != NULL; cur = cur->prerequisite) {
        if (cur == task) return true;
    }
    return false;
}

Status set_prerequisite(TaskList *list, Task *task, int prereq_id) {
    if (!list || !task) return ERR_NOT_FOUND;

    if (task->progress != NOT_STARTED) {
        return ERR_WRONG_STATE;
    }

    if (prereq_id == 0) {
        task->prerequisite = NULL;
        return OK;
    }

    Task *prereq = find_task(list, prereq_id);
    if (!prereq) {
        return ERR_NOT_FOUND;
    }

    if (prereq == task) {
        return ERR_SELF_DEPENDENCY;
    }

    if (creates_cycle(task, prereq)) {
        return ERR_CYCLE;
    }

    task->prerequisite = prereq;
    return OK;
}

/* --- 5.2 Status Changes --- */

Status start_task(Task *task, DateTime start) {
    if (!task) return ERR_NOT_FOUND;

    if (task->progress != NOT_STARTED) {
        return ERR_WRONG_STATE;
    }

    if (task->prerequisite) {
        if (task->prerequisite->progress != COMPLETED) {
            return ERR_BLOCKED;
        }
        if (compare_datetime(start, task->prerequisite->actual_finish) < 0) {
            return ERR_TIME_ORDER;
        }
    }

    task->actual_start = start;
    task->progress = IN_PROGRESS;
    return OK;
}

Timeliness evaluate_timeliness(DateTime finish, DateTime deadline) {
    return (compare_datetime(finish, deadline) <= 0) ? ON_TIME : LATE;
}

Status complete_task(Task *task, DateTime finish) {
    if (!task) return ERR_NOT_FOUND;

    if (task->progress != IN_PROGRESS) {
        return ERR_WRONG_STATE;
    }

    if (compare_datetime(finish, task->actual_start) < 0) {
        return ERR_TIME_ORDER;
    }

    task->actual_finish = finish;
    task->progress = COMPLETED;
    task->timeliness = evaluate_timeliness(finish, task->deadline);
    return OK;
}

void set_deadline(Task *task, DateTime deadline) {
    if (!task) return;
    task->deadline = deadline;
    if (task->progress == COMPLETED) {
        task->timeliness = evaluate_timeliness(task->actual_finish, task->deadline);
    }
}