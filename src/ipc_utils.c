#include "ipc_utils.h"
#include "error_handler.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <sys/sem.h>

size_t calculate_shm_size(int belt_cap_K) {
    return sizeof(SharedState) + (size_t)belt_cap_K * sizeof(int);
}

IPCContext ipc_create(int P, int K, int M, int L, int N, int time_scale) {
    IPCContext ctx;
    ctx.shm_id = -1;
    ctx.sem_id = -1;
    ctx.state = NULL;

    key_t shm_key = ftok(".", 'M');
    if (shm_key == -1) {
        fatal_error("Blad ftok() dla pamieci dzielonej");
    }

    size_t shm_size = calculate_shm_size(K);
    ctx.shm_id = shmget(shm_key, shm_size, IPC_CREAT | IPC_EXCL | 0600);
    if (ctx.shm_id == -1) {
        fatal_error("Blad shmget() podczas tworzenia pamieci dzielonej");
    }

    ctx.state = (SharedState *)shmat(ctx.shm_id, NULL, 0);
    if (ctx.state == (void *)-1) {
        shmctl(ctx.shm_id, IPC_RMID, NULL);
        fatal_error("Blad shmat() w ipc_create()");
    }

    memset(ctx.state, 0, shm_size); // zerowanie
    ctx.state->warehouse_cap_P = P;
    ctx.state->belt_cap_K = K;
    ctx.state->belt_max_M = M;
    ctx.state->truck_cap_L = L;
    ctx.state->trucks_count_N = N;
    ctx.state->time_scale = time_scale;

    ctx.state->warehouse_open = 1;
    ctx.state->s1_active = 1;
    ctx.state->s2_active = 1;

    return ctx;
}

IPCContext ipc_attach(void) {
    IPCContext ctx;
    ctx.shm_id = -1;
    ctx.sem_id = -1;
    ctx.state = NULL;

    key_t shm_key = ftok(".", 'M');
    if (shm_key == -1) {
        fatal_error("Blad ftok() w ipc_attach()");
    }

    ctx.shm_id = shmget(shm_key, 0, 0600); // 0 bo juz istnieje
    if (ctx.shm_id == -1) {
        fatal_error("Blad shmget() w ipc_attach()");
    }

    ctx.state = (SharedState *)shmat(ctx.shm_id, NULL, 0);
    if (ctx.state == (void *)-1) {
        fatal_error("Blad shmat() w ipc_attach()");
    }

    return ctx;
}

void ipc_detach(IPCContext *ctx) {
    if (ctx != NULL && ctx->state != NULL && ctx->state != (void *)-1) {
        if (shmdt(ctx->state) == -1) {
            log_sys_warning("Blad shmdt() podczas odlaczania pamieci dzielonej");
        }
        ctx->state = NULL;
    }
}

void ipc_destroy(IPCContext *ctx) {
    if (ctx == NULL) {
        return;
    }

    ipc_detach(ctx);

    if (ctx->shm_id != -1) {
        if (shmctl(ctx->shm_id, IPC_RMID, NULL) == -1) {
            log_sys_warning("Blad shmctl() podczas usuwania pamieci dzielonej");
        }
        ctx->shm_id = -1;
    }

}