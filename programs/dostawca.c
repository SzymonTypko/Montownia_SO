#include <stdio.h>
#include "config.h"
#include "logger.h"
#include "ipc_utils.h"
#include "error_handler.h"
#include <time.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/sem.h>

static int get_part_sem(int typ) {
    switch (typ) {
        case 1: return SEM_P1;
        case 2: return SEM_P2;
        case 3: return SEM_P3;
        case 4: return SEM_P4;
        default: return -1;
    }
}

int main(int argc, char *argv[]) {
    int type = -1;
    if (argc > 1) type = parse_arg(argv[1], "typ dostawcy");
    int part_size = type;
    int part_sem = get_part_sem(type);
    if (part_size < 1 || part_size > 4 || part_sem == -1) {
        log_error("Nieznany typ podzespolu: %d\n", type);
        return 1;
    }
    if (part_size == 4) part_size = 3;

    srand((time(NULL) ^ getpid()));

    IPCContext ctx = ipc_attach();
    ms_sleep_range(ctx.state->time_scale, type*1000, type*1000); // spij drobny czas na start dla lepszego efektu
    log_event(ROLE_DOSTAWCA, "Dostawca P%d zaczyna pracować", type);

    while (1) {
        ms_sleep_range(ctx.state->time_scale, SUPPLIER_DELIVERY_MIN_MS, SUPPLIER_DELIVERY_MAX_MS);

        // odejmij od SEM_WAREHOUSE_FREE rozmiar czesci, jak sie nie da to czekaj
        if (sem_change_val(ctx.sem_id, SEM_WAREHOUSE_FREE, -part_size, 0) == -1) break;

        // (polecenie_1 / polecenie_3)
        if (!ctx.state->warehouse_open) {
            sem_signal_op(ctx.sem_id, SEM_WAREHOUSE_FREE, 0);
            break;
        }

        // zwieksz semafor danej czesci o 1
        if (sem_signal_op(ctx.sem_id, part_sem, 0) == -1) {
            log_sys_warning("Cos poszlo nie tak w dostawcy z dodawaniem czesci w magazynie");
            break;
        }

        log_event(ROLE_DOSTAWCA, "Dostarczono P%d (zajete: %02d/%d)", type, ctx.state->warehouse_cap_P - sem_get_val(ctx.sem_id, SEM_WAREHOUSE_FREE), ctx.state->warehouse_cap_P);  
    }

    log_event(ROLE_DOSTAWCA, "Dostawca P%d zakonczyl prace", type);
    ipc_detach(&ctx);
    return 0;
}
