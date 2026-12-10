#include "logger.h"
#include "error_handler.h"
#include <stdio.h>
#include <stdarg.h>
#include <unistd.h>
#include <time.h>

// kolory
#define ANSI_RESET   "\x1b[0m"
#define ANSI_BOLD    "\x1b[1m"
#define ANSI_MAGENTA "\x1b[35m"
#define ANSI_GREEN   "\x1b[32m"
#define ANSI_YELLOW  "\x1b[33m"
#define ANSI_CYAN    "\x1b[36m"

static const char *get_role_name(LogRole role) {
    switch (role) {
        case ROLE_DYREKTOR:  return "DYREKTOR";
        case ROLE_DOSTAWCA:  return "DOSTAWCA";
        case ROLE_PRACOWNIK: return "PRACOWNIK";
        case ROLE_KIEROWCA:  return "KIEROWCA";
        default:             return "SYSTEM";
    }
}

static const char *get_role_color(LogRole role) {
    switch (role) {
        case ROLE_DYREKTOR:  return ANSI_BOLD ANSI_MAGENTA;
        case ROLE_DOSTAWCA:  return ANSI_GREEN;
        case ROLE_PRACOWNIK: return ANSI_YELLOW;
        case ROLE_KIEROWCA:  return ANSI_CYAN;
        default:             return ANSI_RESET;
    }
}

static void get_current_time_str(char *buffer, size_t size) {
    time_t now = time(NULL);
    struct tm tm_info;
    localtime_r(&now, &tm_info);
    strftime(buffer, size, "%H:%M:%S", &tm_info);
}

void logger_init(void) {
    FILE *file = fopen(LOG_FILENAME, "w");
    if (file == NULL) {
        fatal_error("Blad fopen() w logger_init()");
    }

    char time_str[16];
    get_current_time_str(time_str, sizeof(time_str));

    fprintf(file, "jakis naglowek\n");
    if (fclose(file) != 0) {
        fatal_error("Blad fclose() w logger_init()");
    }
}

void log_event(LogRole role, const char *format, ...) {
    char msg_buf[512];
    char time_str[16];

    get_current_time_str(time_str, sizeof(time_str));

    // to jest po to abym mogl uzyc ... (zmienna liczba argumentow)
    // log_event(ROLE_DYREKTOR, "Start symulacji"); // normalnie
    // log_event(ROLE_DOSTAWCA, "Dostarczono P%d (ilosc: %d)", typ, ilosc); 
    // cos tego typu bedzie wygodne aby nie sklejac stringow potem
    va_list args; // tworzy wskaznik na te dodatkowe argumenty
    va_start(args, format); // zaczyna po argumencie format
    vsnprintf(msg_buf, sizeof(msg_buf), format, args); // wrzuca te dodatkowe do format
    va_end(args); // sprzata po sobie wskaznik

    const char *name = get_role_name(role);
    const char *color = get_role_color(role);
    pid_t pid = getpid();

    printf("[%s] %s[%-9s | PID:%d]%s %s\n", time_str, color, name, pid, ANSI_RESET, msg_buf);
    fflush(stdout);

    FILE *file = fopen(LOG_FILENAME, "a");
    if (file == NULL) {
        log_sys_warning("Blad fopen() podczas zapisu logu");
        return;
    }

    fprintf(file, "[%s] [%-9s | PID:%d] %s\n", time_str, name, pid, msg_buf);

    if (fclose(file) != 0) {
        log_sys_warning("Blad fclose() podczas zapisu logu");
    }
}