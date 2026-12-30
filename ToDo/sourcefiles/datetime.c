#include "datetime.h"
#include <stdio.h>
#include <string.h>
#include <ctype.h>

static bool is_leap_year(int year) {
    return (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
}

static int days_in_month(int year, int month) {
    static const int days[13] = { 0, 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
    if (month < 1 || month > 12) return 0;
    if (month == 2 && is_leap_year(year)) return 29;
    return days[month];
}

bool parse_datetime(const char *str, DateTime *out) {
    if (!str || !out) return false;

    /* Enforce exact 16-character format: YYYY-MM-DD HH:MM */
    if (strlen(str) != 16) return false;
    for (int i = 0; i < 16; i++) {
        if (i == 4 || i == 7) {
            if (str[i] != '-') return false;
        } else if (i == 10) {
            if (str[i] != ' ') return false;
        } else if (i == 13) {
            if (str[i] != ':') return false;
        } else if (!isdigit((unsigned char)str[i])) {
            return false;
        }
    }

    DateTime dt = {0};
    if (sscanf(str, "%4d-%2d-%2d %2d:%2d",
               &dt.year, &dt.month, &dt.day, &dt.hour, &dt.minute) != 5) {
        return false;
               }

    if (dt.year < 1) return false;
    if (dt.month < 1 || dt.month > 12) return false;
    if (dt.day < 1 || dt.day > days_in_month(dt.year, dt.month)) return false;
    if (dt.hour < 0 || dt.hour > 23) return false;
    if (dt.minute < 0 || dt.minute > 59) return false;

    *out = dt;
    return true;
}

int compare_datetime(DateTime a, DateTime b) {
    if (a.year != b.year)     return (a.year < b.year) ? -1 : 1;
    if (a.month != b.month)   return (a.month < b.month) ? -1 : 1;
    if (a.day != b.day)       return (a.day < b.day) ? -1 : 1;
    if (a.hour != b.hour)     return (a.hour < b.hour) ? -1 : 1;
    if (a.minute != b.minute) return (a.minute < b.minute) ? -1 : 1;
    return 0;
}