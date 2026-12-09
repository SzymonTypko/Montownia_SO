#include <stdio.h>
#include "config.h"
#include "error_handler.h"
#include "logger.h"

int main(int argc, char *argv[]) {
    int P = 1000;
    if (argc > 1) P = parse_arg(argv[1], "P");
    printf("Odczytany parametr: %d\n", P);

    long max_procs = get_max_user_processes();
    printf("Limit procesow dla uzytkownika na serwerze: %ld\n", max_procs);


    logger_init();
    log_event(ROLE_DYREKTOR, "Test koloru dla dyrektora (test parametru %d)", MASS_S1); // uzywa ... 
    log_event(ROLE_DOSTAWCA, "Test koloru dla dostawcy");
    log_event(ROLE_PRACOWNIK, "Test koloru dla pracownika");
    log_event(ROLE_KIEROWCA, "Test koloru dla kierowcy");
    return 0;
}