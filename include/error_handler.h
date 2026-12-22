#ifndef ERROR_HANDLER_H
#define ERROR_HANDLER_H

#include <stdbool.h>
#include <stdarg.h>

// konczy proces
void fatal_error(const char *msg);

// nie konczy
void log_sys_warning(const char *msg);

// drobny blad bez errno
void log_error(const char *fmt, ...);

// 4.1b wytyczne
long get_max_user_processes(void);

// odrzuca puste napisy, cokolwiek z literami, za duze/male liczby
int parse_arg(const char *arg_str, const char *param_name);

#endif