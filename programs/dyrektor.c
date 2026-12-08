#include <stdio.h>
#include "config.h"
#include "error_handler.h"

int main(int argc, char *argv[]) {
    int P = 1000;
    if (argc > 1) P = parse_arg(argv[1], "P");
    printf("Odczytany parametr: %d\n", P);

    long max_procs = get_max_user_processes();
    printf("Limit procesow dla uzytkownika na serwerze: %ld\n", max_procs);

    return 0;
}