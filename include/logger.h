#ifndef LOGGER_H
#define LOGGER_H

#define LOG_FILENAME "raport_montownia.txt"

typedef enum {
    ROLE_DYREKTOR,
    ROLE_DOSTAWCA,
    ROLE_PRACOWNIK,
    ROLE_KIEROWCA
} LogRole;

// tworzy lub usuwa zawartosc pliku LOG_FILENAME
void logger_init(void);

// loguje w kolorze na ekran i do pliku 
void log_event(LogRole role, const char *format, ...);

#endif