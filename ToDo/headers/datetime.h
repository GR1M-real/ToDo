#ifndef TODO_DATETIME_H
#define TODO_DATETIME_H

#include <stdbool.h>

typedef struct {
    int year, month, day, hour, minute; /* year == 0 means unset */
} DateTime;

bool parse_datetime(const char *str, DateTime *out);
int compare_datetime(DateTime a, DateTime b);

#endif //TODO_DATETIME_H
