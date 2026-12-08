#include "error_handler.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <ctype.h>
#include <limits.h>
#include <sys/resource.h>

void fatal_error(const char *msg) {
    perror(msg);
    exit(EXIT_FAILURE);
}

void log_sys_warning(const char *msg) {
    perror(msg);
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
        fprintf(stderr, "Blad: Niepoprawna wartosc '%s' dla parametru %s.\n", arg_str, param_name);
        exit(EXIT_FAILURE);
    }
    return (int)val;
}
