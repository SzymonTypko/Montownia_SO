#include <stdio.h>
#include "config.h"
#include "error_handler.h"
#include "logger.h"
#include "ipc_utils.h"
#include <unistd.h>

int main(int argc, char *argv[]) {
    int P = 50;
    if (argc > 1) P = parse_arg(argv[1], "P");
    printf("Odczytany parametr: %d\n", P);

    long max_procs = get_max_user_processes();
    printf("Limit procesow dla uzytkownika na serwerze: %ld\n", max_procs);

    logger_init();
    log_event(ROLE_DYREKTOR, "Test koloru dla dyrektora (test parametru %d)", MASS_S1);
    log_event(ROLE_DOSTAWCA, "Test koloru dla dostawcy");
    log_event(ROLE_PRACOWNIK, "Test koloru dla pracownika");
    log_event(ROLE_KIEROWCA, "Test koloru dla kierowcy");

    IPCContext ctx = ipc_create(P, 5, 35, 10, 3, 1);

    log_event(ROLE_DYREKTOR, "Utworzono pamiec dzielona (shm_id=%d, sem_id=%d): P=%d, K=%d, M=%d, L=%d, N=%d",
              ctx.shm_id, ctx.sem_id, ctx.state->warehouse_cap_P, ctx.state->belt_cap_K,
              ctx.state->belt_max_M, ctx.state->truck_cap_L, ctx.state->trucks_count_N);

    sem_wait_op(ctx.sem_id, SEM_WAREHOUSE, 0);
    ctx.state->p1 += 1;
    sem_signal_op(ctx.sem_id, SEM_WAREHOUSE, 0);

    sleep(15);

    ipc_destroy(&ctx);
    log_event(ROLE_DYREKTOR, "Pamiec dzielona i semafory zostaly usuniete");
    return 0;
}