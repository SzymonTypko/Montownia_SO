#include "ipc_utils.h"
#include "error_handler.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <sys/sem.h>
#include <errno.h>
#include <time.h>

void ms_sleep_range(int time_scale, int min, int max) {
    if (min <= 0 || max < min) {
        fprintf(stderr, "Nieprawidlowy przedzial czasu w ms_sleep_range()");
        return;
    }

    int ms_delay = min + rand() % (max - min + 1);
    ms_delay /= time_scale;

    if (ms_delay <= 0 ) ms_delay = 1;

    struct timespec req;
    req.tv_sec = ms_delay / 1000;
    req.tv_nsec = (ms_delay % 1000) * 1000000L;

    while (nanosleep(&req, &req) == -1) {
        if (errno != EINTR) {
            log_sys_warning("Blad nanosleep()");
        }
    }
}

size_t calculate_shm_size(int belt_cap_K) {
    return sizeof(SharedState) + (size_t)belt_cap_K * sizeof(int);
}

void sem_init_val(int sem_id, int sem_num, int val) {
    if (semctl(sem_id, sem_num, SETVAL, val) == -1) {
        fatal_error("Blad semctl(SETVAL)");
    }
}

// -1
int sem_wait_op(int sem_id, int sem_num, int flags) {
    struct sembuf op;
    op.sem_num = sem_num;
    op.sem_op = -1;
    op.sem_flg = flags;

    while (semop(sem_id, &op, 1) == -1) {
        if (errno == EINTR) {
            continue;
        }
        if (errno == EIDRM || errno == EINVAL) {
            return -1;
        }
        fatal_error("Blad semop(wait)");
    }
    return 0;
}

// 1
int sem_signal_op(int sem_id, int sem_num, int flags) {
    struct sembuf op;
    op.sem_num = sem_num;
    op.sem_op = 1;
    op.sem_flg = flags;

    while (semop(sem_id, &op, 1) == -1) {
        if (errno == EINTR) {
            continue;
        }
        if (errno == EIDRM || errno == EINVAL) {
            return -1;
        }
        fatal_error("Blad semop(signal)");
    }
    return 0;
}

int sem_change_val(int sem_id, int sem_num, int val, int flags) {
    struct sembuf op;
    op.sem_num = sem_num;
    op.sem_op = val;
    op.sem_flg = flags;

    while (semop(sem_id, &op, 1) == -1) {
        if (errno == EINTR) {
            continue;
        }
        if (errno == EIDRM || errno == EINVAL) {
            return -1;
        }
        fatal_error("Blad semop(val)");
    }
    return 0;
}

// czeka az 3 podane czesci beda dostepne jednoczesnie
int sem_wait_parts(int sem_id, int s1, int s2, int s3) {
    struct sembuf ops[3];

    ops[0].sem_num = s1;
    ops[0].sem_op = -1;
    ops[0].sem_flg = 0;

    ops[1].sem_num = s2;
    ops[1].sem_op = -1;
    ops[1].sem_flg = 0;

    ops[2].sem_num = s3;
    ops[2].sem_op = -1;
    ops[2].sem_flg = 0;

    while (semop(sem_id, ops, 3) == -1) {
        if (errno == EINTR) {
            continue;
        }
        if (errno == EIDRM || errno == EINVAL) {
            return -1;
        }
        fatal_error("Blad semop(sem_wait_parts)");
    }
    return 0;
}

// jednoczesnie czeka az bedzie wolne miejsce jak i możliwosc polozenia ciezaru na tasmie
int sem_wait_belt(int sem_id, int mass) {
    struct sembuf ops[2];

    ops[0].sem_num = SEM_BELT_SLOTS;
    ops[0].sem_op = -1;
    ops[0].sem_flg = 0;

    ops[1].sem_num = SEM_BELT_MASS_FREE;
    ops[1].sem_op = -mass;
    ops[1].sem_flg = 0;

    while (semop(sem_id, ops, 2) == -1) {
        if (errno == EINTR) {
            continue;
        }
        if (errno == EIDRM || errno == EINVAL) {
            return -1;
        }
        fatal_error("Blad semop(sem_wait_belt)");
    }
    return 0;
}

int sem_get_val(int sem_id, int sem_num) {
    int val = semctl(sem_id, sem_num, GETVAL, 0);
    if (val == -1) {
        log_sys_warning("Blad semctl(GETVAL)");
    }
    return val;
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

    key_t sem_key = ftok(".", 'S');
    if (sem_key == -1) {
        ipc_destroy(&ctx);
        fatal_error("Blad ftok() dla semaforow");
    }

    ctx.sem_id = semget(sem_key, SEM_COUNT, IPC_CREAT | IPC_EXCL | 0600);
    if (ctx.sem_id == -1) {
        ipc_destroy(&ctx);
        fatal_error("Blad semget()");
    }

    sem_init_val(ctx.sem_id, SEM_WAREHOUSE_FREE, P);    // P wolnych miejsc w magazynie
    sem_init_val(ctx.sem_id, SEM_P1, 0);                // ilosci poszczególnych części w magazynie
    sem_init_val(ctx.sem_id, SEM_P2, 0);                // 
    sem_init_val(ctx.sem_id, SEM_P3, 0);                // 
    sem_init_val(ctx.sem_id, SEM_P4, 0);                // 
    sem_init_val(ctx.sem_id, SEM_BELT, 1);              // mozna klasc
    sem_init_val(ctx.sem_id, SEM_RAMP_FREE, 1);         // mozna parkowac
    sem_init_val(ctx.sem_id, SEM_BELT_ITEMS, 0);        // nie ma nic na tasmie
    sem_init_val(ctx.sem_id, SEM_BELT_SLOTS, K);        // jest K wolnych miejsc
    sem_init_val(ctx.sem_id, SEM_BELT_MASS_FREE, M);    // jest M wolnych jednostek masy

    return ctx;
}

IPCContext ipc_attach() {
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

    key_t sem_key = ftok(".", 'S');
    if (sem_key == -1) {
        ipc_detach(&ctx);
        fatal_error("Blad ftok() dla semaforow w ipc_attach()");
    }

    ctx.sem_id = semget(sem_key, SEM_COUNT, 0600);
    if (ctx.sem_id == -1) {
        ipc_detach(&ctx);
        fatal_error("Blad semget() w ipc_attach()");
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

    if (ctx->sem_id != -1) {
        if (semctl(ctx->sem_id, 0, IPC_RMID) == -1) {
            log_sys_warning("Blad semctl(IPC_RMID)");
        }
        ctx->sem_id = -1;
    }
}