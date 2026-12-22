#include "error_handler.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <ctype.h>
#include <limits.h>
#include <sys/resource.h>
#include <unistd.h>

#define ANSI_RESET       "\x1b[0m"
#define ANSI_CRIT_RED    "\x1b[1;31m"
#define ANSI_WARN_ORANGE   "\x1b[1;38;5;208m"
#define ANSI_LIGHT_ORANGE "\x1b[38;5;214m"

void fatal_error(const char *msg) {
    fprintf(stderr, "%s[BLAD KRYTYCZNY] ", ANSI_CRIT_RED);
    perror(msg);
    fprintf(stderr, "%s", ANSI_RESET);
    _exit(EXIT_FAILURE);
}

void log_sys_warning(const char *msg) {
    fprintf(stderr, "%s[OSTRZEZENIE] ", ANSI_WARN_ORANGE);
    perror(msg);
    fprintf(stderr, "%s", ANSI_RESET);
}

void log_error(const char *fmt, ...) {
    // wiecej o tym w log_event
    va_list args;
    va_start(args, fmt);
    
    fprintf(stderr, "%s[BLAD] ", ANSI_LIGHT_ORANGE);
    vfprintf(stderr, fmt, args);
    fprintf(stderr, "%s\n", ANSI_RESET);
    
    va_end(args);
}

long get_max_user_processes(void) {
    struct rlimit rl;
    if (getrlimit(RLIMIT_NPROC, &rl) == -1) {
        log_sys_warning("getrlimit(RLIMIT_NPROC) nie powiodlo sie");
        return 100; // stosunkowo bezpieczna ilosc
    }
    if (rl.rlim_cur == RLIM_INFINITY) {
        return 1000;
    }
    return (long)rl.rlim_cur;
}

int parse_arg(const char *arg_str, const char *param_name) {
    char *endptr;
    errno = 0;
    long val = strtol(arg_str, &endptr, 10);

    if (errno == ERANGE || val < INT_MIN || val > INT_MAX || *arg_str == '\0' || *endptr != '\0') {
        log_error("Niepoprawna wartosc '%s' dla parametru %s\n",arg_str, param_name);
        exit(EXIT_FAILURE);
    }
    return (int)val;
}
