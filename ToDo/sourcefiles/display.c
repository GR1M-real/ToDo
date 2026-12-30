#include "task.h"
#include <stdio.h>

#define CLR_RESET   "\033[0m"
#define CLR_BOLD    "\033[1m"
#define CLR_DIM     "\033[2m"
#define CLR_RED     "\033[31m"
#define CLR_GREEN   "\033[32m"
#define CLR_YELLOW  "\033[38;5;214m"
#define CLR_CYAN    "\033[36m"
#define CLR_BLUE "\033[94m"

const char *progress_name(Progress p) {
    switch (p) {
        case NOT_STARTED: return "NOT_STARTED";
        case IN_PROGRESS: return "IN_PROGRESS";
        case COMPLETED:   return "COMPLETED";
        default:          return "UNKNOWN";
    }
}

const char *timeliness_name(Timeliness t) {
    switch (t) {
        case PENDING: return "PENDING";
        case ON_TIME: return "ON_TIME";
        case LATE:    return "LATE";
        default:      return "UNKNOWN";
    }
}

static void format_dt(DateTime dt, char *buf, size_t size) {
    if (dt.year == 0) {
        snprintf(buf, size, "-");
    } else {
        snprintf(buf, size, "%04d-%02d-%02d %02d:%02d",
                 dt.year, dt.month, dt.day, dt.hour, dt.minute);
    }
}

static const char *progress_color(Progress p) {
    if (p == COMPLETED) return CLR_GREEN;
    if (p == IN_PROGRESS) return CLR_YELLOW;
    return CLR_DIM;
}

static const char *timeliness_color(Timeliness t) {
    if (t == ON_TIME) return CLR_GREEN;
    if (t == LATE) return CLR_RED;
    if (t == PENDING) return CLR_YELLOW;
    return CLR_DIM;
}

void print_task(const Task *task) {
    if (!task) return;

    char deadline_str[20], start_str[20], finish_str[20];
    format_dt(task->deadline, deadline_str, sizeof(deadline_str));
    format_dt(task->actual_start, start_str, sizeof(start_str));
    format_dt(task->actual_finish, finish_str, sizeof(finish_str));

    printf(CLR_BLUE "--------------------------------------------------\n" CLR_RESET);
    printf(CLR_BOLD "Task #%d: %s\n" CLR_RESET, task->id, task->title);
    printf("  Leader      : %s\n", task->leader);
    printf("  Members     : ");
    if (task->member_count == 0) {
        printf("none\n");
    } else {
        for (int i = 0; i < task->member_count; i++) {
            printf("%s%s", task->members[i], (i + 1 < task->member_count) ? ", " : "\n");
        }
    }
    printf("  Estimate    : %.2f hrs\n", task->estimate_hours);
    printf("  Deadline    : %s\n", deadline_str);
    printf("  Start       : %s\n", start_str);
    printf("  Finish      : %s\n", finish_str);
    printf("  Progress    : %s%s" CLR_RESET "\n", progress_color(task->progress), progress_name(task->progress));
    printf("  Timeliness  : %s%s" CLR_RESET "\n", timeliness_color(task->timeliness), timeliness_name(task->timeliness));
    if (task->prerequisite) {
        printf("  Prerequisite: %d (%s)\n", task->prerequisite->id, task->prerequisite->title);
    } else {
        printf("  Prerequisite: none\n");
    }
}

static void print_table_header(void) {
    printf(CLR_BOLD "%-5s | %-24s | %-12s | %-16s | %-11s | %-7s | %-6s\n" CLR_RESET,
           "ID", "Title", "Leader", "Deadline", "Progress", "Time", "Prereq");
    printf("------+--------------------------+--------------+------------------+-------------+---------+-------\n");
}

static void print_table_row(const Task *t) {
    char deadline_str[20];
    format_dt(t->deadline, deadline_str, sizeof(deadline_str));

    char prereq_str[12];
    if (t->prerequisite) {
        snprintf(prereq_str, sizeof(prereq_str), "%d", t->prerequisite->id);
    } else {
        snprintf(prereq_str, sizeof(prereq_str), "none");
    }

    printf("%-5d | %-24.24s | %-12.12s | %-16s | %s%-11s" CLR_RESET " | %s%-7s" CLR_RESET " | %-6s\n",
           t->id,
           t->title,
           t->leader,
           deadline_str,
           progress_color(t->progress), progress_name(t->progress),
           timeliness_color(t->timeliness), timeliness_name(t->timeliness),
           prereq_str);
}

void display_forward(const TaskList *list) {
    if (!list || !list->head) {
        printf("The list is empty.\n");
        return;
    }
    print_table_header();
    for (const Task *cur = list->head; cur != NULL; cur = cur->next) {
        print_table_row(cur);
    }
}

void display_reverse(const TaskList *list) {
    if (!list || !list->tail) {
        printf("The list is empty.\n");
        return;
    }
    print_table_header();
    for (const Task *cur = list->tail; cur != NULL; cur = cur->prev) {
        print_table_row(cur);
    }
}
