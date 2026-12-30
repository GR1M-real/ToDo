#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "task.h"

#define DATA_FILE "tasks.txt"

/* --- ANSI Console Styling (Zero external libraries) --- */
#define CLR_RESET   "\033[0m"
#define CLR_BOLD    "\033[1m"
#define CLR_DIM     "\033[2m"
#define CLR_RED     "\033[31m"
#define CLR_GREEN   "\033[32m"
#define CLR_CYAN    "\033[36m"
#define CLR_BLUE "\033[94m"
#define CLR_YELLOW  "\033[38;5;214m"

static void clear_screen(void) {
    printf("\033[2J\033[H");
}

static void pause_console(void) {
    printf("\n" CLR_DIM "Press Enter to return to menu..." CLR_RESET);
    int c;
    while ((c = getchar()) != '\n' && c != EOF) {}
}

/* --- Safe Input Helpers --- */

static void read_line(const char *prompt, char *buf, int size) {
    printf("%s", prompt);
    if (fgets(buf, size, stdin)) {
        size_t len = strlen(buf);
        if (len > 0 && buf[len - 1] != '\n') {
            int c;
            while ((c = getchar()) != '\n' && c != EOF) {} /* flush excess */
        }
        buf[strcspn(buf, "\r\n")] = '\0';
    } else {
        buf[0] = '\0';
    }
}

static bool read_int(const char *prompt, int *out) {
    char buf[64], *end;
    read_line(prompt, buf, sizeof(buf));
    if (buf[0] == '\0') return false;
    long val = strtol(buf, &end, 10);
    while (isspace((unsigned char)*end)) end++;
    if (*end != '\0') return false;
    *out = (int)val;
    return true;
}

static bool read_double(const char *prompt, double *out) {
    char buf[64], *end;
    read_line(prompt, buf, sizeof(buf));
    if (buf[0] == '\0') return false;
    double val = strtod(buf, &end);
    while (isspace((unsigned char)*end)) end++;
    if (*end != '\0') return false;
    *out = val;
    return true;
}

static const char *status_message(Status s) {
    switch (s) {
        case OK:                  return "Success.";
        case ERR_NOT_FOUND:       return "Task ID not found.";
        case ERR_DUPLICATE_ID:    return "Task ID already exists.";
        case ERR_INVALID_INPUT:   return "Invalid input value.";
        case ERR_WRONG_STATE:     return "Operation not allowed in current state.";
        case ERR_BLOCKED:         return "Task is blocked by an incomplete prerequisite.";
        case ERR_SELF_DEPENDENCY: return "A task cannot depend on itself.";
        case ERR_CYCLE:           return "Dependency cycle detected; change rejected.";
        case ERR_TIME_ORDER:      return "Timestamp violates chronological order.";
        case ERR_HAS_DEPENDENTS:  return "Cannot remove task: other tasks depend on it.";
        case ERR_FILE:            return "File read/write error.";
        case ERR_NO_MEMORY:       return "Memory allocation failed.";
        default:                  return "Unknown error.";
    }
}

static void print_ok(const char *msg)  { printf("\n" CLR_GREEN  "[OK] %s" CLR_RESET "\n", msg); }
static void print_err(const char *msg) { printf("\n" CLR_RED    "[!]  %s" CLR_RESET "\n", msg); }

static void section_banner(const char *title) {
    printf("\n" CLR_BLUE CLR_BOLD "=== %s ===" CLR_RESET "\n", title);
}

/* --- Required Menu Handlers (Section 5.5) --- */

void menu_add(TaskList *list) {
    int id, prereq_id, m_count = 0;
    double estimate;
    char title[MAX_TITLE_LEN], leader[MAX_NAME_LEN], dt_str[32];
    DateTime deadline;

    section_banner("ADD NEW TASK");

    if (!read_int("Task ID (positive integer): ", &id) || id <= 0) {
        print_err("Invalid ID. Must be a positive integer.");
        return;
    }
    if (find_task(list, id) != NULL) {
        print_err(status_message(ERR_DUPLICATE_ID));
        return;
    }

    read_line("Title (max 63 chars, no '|'): ", title, sizeof(title));
    if (title[0] == '\0' || strchr(title, '|') != NULL) {
        print_err("Title cannot be empty or contain '|'.");
        return;
    }

    read_line("Leader (max 31 chars): ", leader, sizeof(leader));
    if (leader[0] == '\0' || strchr(leader, '|') != NULL || strchr(leader, ';') != NULL) {
        print_err("Leader cannot be empty or contain '|' or ';'.");
        return;
    }

    if (!read_double("Estimated hours (> 0): ", &estimate) || estimate <= 0.0) {
        print_err("Estimate must be greater than 0.");
        return;
    }

    read_line("Deadline (YYYY-MM-DD HH:MM): ", dt_str, sizeof(dt_str));
    if (!parse_datetime(dt_str, &deadline)) {
        print_err("Invalid deadline format or impossible date.");
        return;
    }

    if (!read_int("Prerequisite ID (0 for none): ", &prereq_id) || prereq_id < 0) {
        print_err("Invalid prerequisite ID.");
        return;
    }
    if (prereq_id > 0 && find_task(list, prereq_id) == NULL) {
        printf("\n" CLR_RED "[!]  Prerequisite task %d does not exist." CLR_RESET "\n", prereq_id);
        return;
    }

    if (!read_int("Additional team members (0-5): ", &m_count) || m_count < 0 || m_count > MAX_TEAM_MEMBERS) {
        print_err("Team member count must be between 0 and 5.");
        return;
    }

    Task *t = create_task(id, title, leader, estimate, deadline);
    if (!t) {
        print_err(status_message(ERR_NO_MEMORY));
        return;
    }

    for (int i = 0; i < m_count; i++) {
        char member[MAX_NAME_LEN];
        printf("  Member %d name: ", i + 1);
        read_line("", member, sizeof(member));
        if (strchr(member, '|') || strchr(member, ';') || add_member(t, member) != OK) {
            print_err("Invalid member name.");
            free(t);
            return;
        }
    }

    if (prereq_id > 0) {
        Status st = set_prerequisite(list, t, prereq_id);
        if (st != OK) {
            print_err(status_message(st));
            free(t);
            return;
        }
    }

    append_task(list, t);
    printf("\n" CLR_GREEN "[OK] Task %d added." CLR_RESET "\n", id);
}

void menu_update(TaskList *list) {
    section_banner("UPDATE TASK");

    int id;
    if (!read_int("Task ID to update: ", &id)) {
        print_err("Invalid ID.");
        return;
    }
    Task *t = find_task(list, id);
    if (!t) {
        print_err(status_message(ERR_NOT_FOUND));
        return;
    }

    char new_title[MAX_TITLE_LEN], new_leader[MAX_NAME_LEN], dt_str[32];
    double new_est;
    DateTime new_deadline;
    int new_prereq, m_count;
    char new_members[MAX_TEAM_MEMBERS][MAX_NAME_LEN];

    read_line("New title: ", new_title, sizeof(new_title));
    if (new_title[0] == '\0' || strchr(new_title, '|')) {
        print_err("Invalid title.");
        return;
    }

    read_line("New leader: ", new_leader, sizeof(new_leader));
    if (new_leader[0] == '\0' || strchr(new_leader, '|') || strchr(new_leader, ';')) {
        print_err("Invalid leader.");
        return;
    }

    if (!read_double("New estimated hours (> 0): ", &new_est) || new_est <= 0.0) {
        print_err("Invalid estimate.");
        return;
    }

    read_line("New deadline (YYYY-MM-DD HH:MM): ", dt_str, sizeof(dt_str));
    if (!parse_datetime(dt_str, &new_deadline)) {
        print_err("Invalid deadline.");
        return;
    }

    if (!read_int("Number of team members (0-5): ", &m_count) || m_count < 0 || m_count > MAX_TEAM_MEMBERS) {
        print_err("Invalid member count.");
        return;
    }
    for (int i = 0; i < m_count; i++) {
        printf("  Member %d name: ", i + 1);
        read_line("", new_members[i], MAX_NAME_LEN);
        if (new_members[i][0] == '\0' || strchr(new_members[i], '|') || strchr(new_members[i], ';')) {
            print_err("Invalid member name.");
            return;
        }
    }

    if (!read_int("New prerequisite ID (0 for none): ", &new_prereq) || new_prereq < 0) {
        print_err("Invalid prerequisite ID.");
        return;
    }

    int old_prereq = t->prerequisite ? t->prerequisite->id : 0;
    if (new_prereq != old_prereq) {
        Status st = set_prerequisite(list, t, new_prereq);
        if (st != OK) {
            print_err(status_message(st));
            return;
        }
    }

    snprintf(t->title, sizeof(t->title), "%s", new_title);
    snprintf(t->leader, sizeof(t->leader), "%s", new_leader);
    t->estimate_hours = new_est;
    t->member_count = 0;
    for (int i = 0; i < m_count; i++) {
        add_member(t, new_members[i]);
    }
    set_deadline(t, new_deadline);
    printf("\n" CLR_GREEN "[OK] Task %d updated." CLR_RESET "\n", id);
}

void menu_remove(TaskList *list) {
    section_banner("REMOVE TASK");

    int id;
    if (!read_int("Task ID to remove: ", &id)) {
        print_err("Invalid ID.");
        return;
    }
    Status st = remove_task(list, id);
    if (st == ERR_HAS_DEPENDENTS) {
        printf("\n" CLR_RED "[!]  Cannot remove task %d. Dependent task IDs:", id);
        for (Task *cur = list->head; cur; cur = cur->next) {
            if (cur->prerequisite && cur->prerequisite->id == id) {
                printf(" %d", cur->id);
            }
        }
        printf(CLR_RESET "\n");
    } else if (st != OK) {
        print_err(status_message(st));
    } else {
        printf("\n" CLR_GREEN "[OK] Task %d removed." CLR_RESET "\n", id);
    }
}

void menu_start(TaskList *list) {
    section_banner("START TASK");

    int id;
    char dt_str[32];
    DateTime start_dt;

    if (!read_int("Task ID to start: ", &id)) {
        print_err("Invalid ID.");
        return;
    }
    Task *t = find_task(list, id);
    if (!t) {
        print_err(status_message(ERR_NOT_FOUND));
        return;
    }

    read_line("Actual start (YYYY-MM-DD HH:MM): ", dt_str, sizeof(dt_str));
    if (!parse_datetime(dt_str, &start_dt)) {
        print_err("Invalid start date/time.");
        return;
    }

    Status st = start_task(t, start_dt);
    if (st == ERR_BLOCKED && t->prerequisite) {
        printf("\n" CLR_RED "[!]  Task %d is blocked by task %d (%s)." CLR_RESET "\n",
               t->id, t->prerequisite->id, progress_name(t->prerequisite->progress));
    } else if (st != OK) {
        print_err(status_message(st));
    } else {
        printf("\n" CLR_GREEN "[OK] Task %d started." CLR_RESET "\n", id);
    }
}

void menu_complete(TaskList *list) {
    section_banner("COMPLETE TASK");

    int id;
    char dt_str[32];
    DateTime finish_dt;

    if (!read_int("Task ID to complete: ", &id)) {
        print_err("Invalid ID.");
        return;
    }
    Task *t = find_task(list, id);
    if (!t) {
        print_err(status_message(ERR_NOT_FOUND));
        return;
    }

    read_line("Actual finish (YYYY-MM-DD HH:MM): ", dt_str, sizeof(dt_str));
    if (!parse_datetime(dt_str, &finish_dt)) {
        print_err("Invalid finish date/time.");
        return;
    }

    Status st = complete_task(t, finish_dt);
    if (st != OK) {
        print_err(status_message(st));
    } else {
        const char *clr = (t->timeliness == ON_TIME) ? CLR_GREEN : CLR_YELLOW;
        printf("\n%s[OK] Task %d completed (%s)." CLR_RESET "\n",
               clr, id, timeliness_name(t->timeliness));
    }
}

void menu_find(TaskList *list) {
    section_banner("FIND TASK");

    if (!list->head) {
        print_err("The list is empty.");
        return;
    }
    int id;
    if (!read_int("Task ID to find: ", &id)) {
        print_err("Invalid ID.");
        return;
    }
    Task *t = find_task(list, id);
    if (!t) {
        print_err(status_message(ERR_NOT_FOUND));
        return;
    }
    print_task(t);
}

/* --- Console UI Dashboard --- */

static void draw_dashboard(const TaskList *list) {
    int not_started = 0, in_progress = 0, completed = 0;
    for (const Task *cur = list->head; cur; cur = cur->next) {
        if (cur->progress == NOT_STARTED) not_started++;
        else if (cur->progress == IN_PROGRESS) in_progress++;
        else completed++;
    }

    clear_screen();
    printf(CLR_BLUE CLR_BOLD);
    printf("+------------------------------------------------------+\n");
    printf("|                  TO-DO LIST MANAGER                  |\n");
    printf("+------------------------------------------------------+\n" CLR_RESET);
    printf(CLR_BLUE"| " CLR_RESET"Total: %-3d" CLR_BLUE " | " CLR_RESET CLR_DIM "Todo: %-2d" CLR_RESET CLR_BLUE
           " | " CLR_YELLOW "Active: %-2d" CLR_BLUE
           " | " CLR_GREEN "Done: %-2d" CLR_BLUE "        |\n",
           list->count, not_started, in_progress, completed);
    printf(CLR_BLUE "+------------------------------------------------------+\n" CLR_RESET);
    printf(CLR_BLUE"|  " CLR_RESET CLR_BOLD "[1]" CLR_RESET " Add Task            " CLR_BOLD "[5]" CLR_RESET " Complete Task" CLR_BLUE"           |\n");
    printf(CLR_BLUE"|  " CLR_RESET CLR_BOLD "[2]" CLR_RESET " Update Task         " CLR_BOLD "[6]" CLR_RESET " Find Task" CLR_BLUE"               |\n");
    printf(CLR_BLUE"|  " CLR_RESET CLR_BOLD "[3]" CLR_RESET " Remove Task         " CLR_BOLD "[7]" CLR_RESET " Display Forward" CLR_BLUE"         |\n");
    printf(CLR_BLUE"|  " CLR_RESET CLR_BOLD "[4]" CLR_RESET " Start Task          " CLR_BOLD "[8]" CLR_RESET " Display Reverse" CLR_BLUE"         |\n");
    printf(CLR_BLUE"|  " CLR_RESET CLR_BOLD "[0]" CLR_RESET " Save & Exit" CLR_BLUE "                                     |\n");
    printf(CLR_BLUE "+------------------------------------------------------+\n" CLR_RESET);
}

int main(void) {
    TaskList list;
    list_init(&list);

    if (load_tasks(&list, DATA_FILE) != OK) {
        printf(CLR_YELLOW "[!] Warning: Could not read %s.\n" CLR_RESET, DATA_FILE);
    }

    int choice;
    while (1) {
        draw_dashboard(&list);
        if (!read_int(CLR_BOLD "Select option > " CLR_RESET, &choice)) {
            print_err("Please enter a valid number (0-8).");
            pause_console();
            continue;
        }

        switch (choice) {
            case 1: menu_add(&list);        pause_console(); break;
            case 2: menu_update(&list);     pause_console(); break;
            case 3: menu_remove(&list);     pause_console(); break;
            case 4: menu_start(&list);      pause_console(); break;
            case 5: menu_complete(&list);   pause_console(); break;
            case 6: menu_find(&list);       pause_console(); break;
            case 7:
                section_banner("TASK LIST (FORWARD)");
                display_forward(&list);
                pause_console();
                break;
            case 8:
                section_banner("TASK LIST (REVERSE)");
                display_reverse(&list);
                pause_console();
                break;
            case 0:
                if (save_tasks(&list, DATA_FILE) == OK) {
                    print_ok("Tasks saved to " DATA_FILE ".");
                } else {
                    print_err("Error saving to " DATA_FILE ".");
                }
                free_list(&list);
                return 0;
            default:
                print_err("Invalid choice. Enter 0-8.");
                pause_console();
                break;
        }
    }
}


