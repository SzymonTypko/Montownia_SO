#include <stdio.h>
#include "config.h"
#include "logger.h"
#include "ipc_utils.h"
#include "error_handler.h"
#include <time.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/sem.h>
#include <signal.h>
#include <errno.h>

static volatile sig_atomic_t stop_station = 0;

static void handle_stop_signal() {
    stop_station = 1;
}

static void setup_worker_signal(void) {
    struct sigaction sa;
    sa.sa_handler = handle_stop_signal;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;
    if (sigaction(SIGUSR1, &sa, NULL) == -1) {
        fatal_error("Blad sigaction(SIGUSR1) w pracowniku");
    }
}

int is_active(const SharedState *state, int type) {
    if (type == 1) return state->s1_active;
    if (type == 2) return state->s2_active;
    return 0;
}

int main(int argc, char *argv[]) {
    int type = -1;
    if (argc > 1) type = parse_arg(argv[1], "typ stanowiska");

    if (type < 1 || type > 2) {
        log_error("Nieznany numer stanowiska: %d (oczekiwano 1 dla S1 lub 2 dla S2)\n", type);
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
    setup_worker_signal();
    ms_sleep_range(ctx.state->time_scale, type*1000, type*1000);
    log_event(ROLE_PRACOWNIK, "Pracownik S%d gotowy", type);

    while (is_active(ctx.state, type) && !stop_station) {
        // czekaj az 3 czesci beda dostepne
        struct sembuf ops_p[3];
        ops_p[0].sem_num = sem_a;
        ops_p[0].sem_op = -1;
        ops_p[0].sem_flg = 0;
        ops_p[1].sem_num = sem_b;
        ops_p[1].sem_op = -1;
        ops_p[1].sem_flg = 0;
        ops_p[2].sem_num = sem_c;
        ops_p[2].sem_op = -1;
        ops_p[2].sem_flg = 0;
        while (semop(ctx.sem_id, ops_p, 3) == -1) {
            if (errno == EINTR && stop_station) break;
            if (errno == EINTR) continue;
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

        ms_sleep_range(ctx.state->time_scale, STATION_PRODUCTION_MIN_MS, STATION_PRODUCTION_MAX_MS);

        //log_event(ROLE_PRACOWNIK, "S%d stworzyl produkt o masie %d", type, product_mass);

        // czekaj az bedzie miesce i doswolona waga na tasmie
        struct sembuf ops_b[2];
        ops_b[0].sem_num = SEM_BELT_SLOTS;
        ops_b[0].sem_op = -1;
        ops_b[0].sem_flg = 0;
        ops_b[1].sem_num = SEM_BELT_MASS_FREE;
        ops_b[1].sem_op = -product_mass;
        ops_b[1].sem_flg = 0;
        while (semop(ctx.sem_id, ops_b, 2) == -1) {
            if (errno == EINTR && stop_station) break;
            if (errno == EINTR) continue;
            break;
        }

        // znowu - jak czekal za dlugo to moze juz zamkneli
        if (!is_active(ctx.state, type)) {
            break;
        }

        // wez ekskluzywny dostep do tasmy aby ci drugi pracownik nie przeszkadzial
        if (sem_wait_op(ctx.sem_id, SEM_BELT, SEM_UNDO) == -1) {
            break;
        }

        ctx.state->belt_items[ctx.state->belt_tail] = type;
        ctx.state->belt_tail = (ctx.state->belt_tail + 1) % ctx.state->belt_cap_K;
        ctx.state->belt_mass += product_mass;
        ctx.state->belt_count++;

        // oddaj dostep do tasmy
        if (sem_signal_op(ctx.sem_id, SEM_BELT, SEM_UNDO) == -1) {
            break;
        }

        // zmien ilosc produktow na tasmie - aby kierowcy sie polapali ze trzeba cos odebrac
        if (sem_signal_op(ctx.sem_id, SEM_BELT_ITEMS, 0) == -1) {
            break;
        }

        log_event(ROLE_PRACOWNIK, "S%d odlozyl produkt o masie %d na tasmie (Tasma: %d/%d | masa: %02d/%d)",
                  type, product_mass,
                  ctx.state->belt_count, ctx.state->belt_cap_K,
                  ctx.state->belt_mass, ctx.state->belt_max_M);
    }

    log_event(ROLE_PRACOWNIK, "Stanowisko S%d zakonczylo prace.", type);
    ipc_detach(&ctx);
    return 0;
}