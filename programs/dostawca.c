#include <stdio.h>
#include "config.h"
#include "logger.h"
#include "ipc_utils.h"
#include "error_handler.h"
#include <time.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/sem.h>

static int get_part_size(int typ) {
    switch (typ) {
        case 1: return SIZE_P1; // 1
        case 2: return SIZE_P2; // 2
        case 3: return SIZE_P3; // 3
        case 4: return SIZE_P4; // 3
        default: return -1;
    }
}

int main(int argc, char *argv[]) {
    int type = -1;
    if (argc > 1) type = parse_arg(argv[1], "typ dostawcy");
    int part_size = get_part_size(type);
    if (part_size == -1) {
        fprintf(stderr, "Nieznany typ podzespolu: %d\n", type);
        return 1;
    }

    srand((time(NULL) ^ getpid()));

    IPCContext ctx = ipc_attach();
    log_event(ROLE_DOSTAWCA, "Dostawca P%d zaczyna pracować", type);

    while (1) {

        int ms_delay = randrange(400, 1400);
        ms_delay /= ctx.state->time_scale;
        struct timespec req;
        req.tv_sec = ms_delay / 1000;
        req.tv_nsec = (ms_delay % 1000) * 1000000L;

        nanosleep(&req, &req);

        // wejdz do magazynu i zamknij semafor by nikt inny nie przeszkadzal
        // undo bo jak cos padnie w trakcie edycji to niech symulacja kontynuuje
        if (sem_wait_op(ctx.sem_id, SEM_WAREHOUSE, SEM_UNDO) == -1) {
            break;
        }

        // (polecenie_1 / polecenie_3)
        if (!ctx.state->warehouse_open) {
            sem_signal_op(ctx.sem_id, SEM_WAREHOUSE, SEM_UNDO);
            break;
        }

        // czy zmiesci sie dostawa
        if (ctx.state->warehouse_used + part_size <= ctx.state->warehouse_cap_P) {
            if (type == 1) ctx.state->p1++;
            else if (type == 2) ctx.state->p2++;
            else if (type == 3) ctx.state->p3++;
            else if (type == 4) ctx.state->p4++;

            ctx.state->warehouse_used += part_size;

            log_event(ROLE_DOSTAWCA, "Dostarczono P%d (zajete: %d/%d)", type, ctx.state->warehouse_used, ctx.state->warehouse_cap_P);
        } else {
            log_event(ROLE_DOSTAWCA, "Brak miejsca na P%d (zajete: %d/%d)", type, ctx.state->warehouse_used, ctx.state->warehouse_cap_P);
        }

        sem_signal_op(ctx.sem_id, SEM_WAREHOUSE, SEM_UNDO); // skonczyl robote otwiera dostep innym
    }

    log_event(ROLE_DOSTAWCA, "Dostawca P%d zakonczyl prace", type);
    ipc_detach(&ctx);
    return 0;
}
