#include <stdio.h>
#include "config.h"
#include "logger.h"
#include "ipc_utils.h"
#include "error_handler.h"
#include <time.h>
#include <stdlib.h>
#include <unistd.h>

int is_active(const SharedState *state, int type) {
    if (type == 1) {
        return state->s1_active;
    }
    if (type == 2) {
        return state->s2_active;
    }
    return 0;
}

int main(int argc, char *argv[]) {
    int type = -1;
    if (argc > 1) type = parse_arg(argv[1], "typ stanowiska");

    if (type < 1 || type > 2) {
        fprintf(stderr, "Nieznany numer stanowiska: %d (oczekiwano 1 dla S1 lub 2 dla S2)\n", type);
        return 1;
    }

    int sem_a, sem_b, sem_c;
    int product_mass;
    if (type == 1) {
        sem_a = SEM_P1;
        sem_b = SEM_P2;
        sem_c = SEM_P3;
        product_mass = MASS_S1;
    } else {
        sem_a = SEM_P2;
        sem_b = SEM_P3;
        sem_c = SEM_P4;
        product_mass = MASS_S2;
    }

    srand((time(NULL) ^ getpid()));

    IPCContext ctx = ipc_attach();
    log_event(ROLE_PRACOWNIK, "Pracownik S%d gotowy", type);

    while (is_active(ctx.state, type)) {
        // czekaj az 3 czesci beda dostepne
        if (sem_wait_parts(ctx.sem_id, sem_a, sem_b, sem_c) == -1) {
            break;
        }

        // czy przy czekaniu na czesci nie zamknieto stanowiska
        if (!is_active(ctx.state, type)) {
            break;
        }

        // zmiejsz ilosc w magazynie budz przy tym dostawcow
        if (sem_change_val(ctx.sem_id, SEM_WAREHOUSE_FREE, product_mass, 0) == -1) {
            break;
        }

        log_event(ROLE_PRACOWNIK, "S%d pobral 3 czesci o masie %d", type, product_mass);

        ms_sleep_range(ctx.state->time_scale, 2000, 5000);

        log_event(ROLE_PRACOWNIK, "S%d stworzyl produkt o masie %d", type, product_mass);
    }

    log_event(ROLE_PRACOWNIK, "Stanowisko S%d zakonczylo prace.", type);
    ipc_detach(&ctx);
    return 0;
}