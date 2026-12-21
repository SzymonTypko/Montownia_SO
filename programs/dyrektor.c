#include <stdio.h>
#include "config.h"
#include "error_handler.h"
#include "logger.h"
#include "ipc_utils.h"
#include <unistd.h>
#include <errno.h>
#include <sys/wait.h>

static pid_t spawn_child(const char *program_path, const char *arg) {
    pid_t pid = fork();
    if (pid == -1) {
        log_sys_warning("Blad fork() w spawn_child()");
    }

    if (pid == 0) {
        execl(program_path, program_path, arg, (char *)NULL);
        fatal_error("Blad execl() podczas uruchamiania programu");
    }

    return pid;
}

int main(int argc, char *argv[]) {
    int P = 50;          // Pojemność magazynu
    int K = 4;           // Maksymalna liczba sztuk na taśmie
    int M = 30;          // Maksymalny udźwig taśmy 8K>M 
    int L = 25;          // Ładowność pojedynczej ciężarówki
    int N = 5;           // Liczba ciężarówek
    int time_scale = 1;  // przyspieszenie czasu

    if (argc > 1) P = parse_arg(argv[1], "P");
    if (argc > 2) K = parse_arg(argv[2], "K");
    if (argc > 3) M = parse_arg(argv[3], "M");
    if (argc > 4) L = parse_arg(argv[4], "L");
    if (argc > 5) N = parse_arg(argv[5], "N");
    if (argc > 6) time_scale = parse_arg(argv[6], "time_scale");

    if (P < 9) { // bo 1+2+3+3
        fprintf(stderr, "Pojemnosc magazynu P (%d) musi wynosic co najmniej 9\n", P);
        return 1;
    }
    if (K < 1) { // pusta tasma nie ma sensu
        fprintf(stderr, "Pojemnosc tasmy K (%d) musi byc >= 1\n", K);
        return 1;
    }
    if (M < MASS_S2) { // musza byc 2 rozne produkty 
        fprintf(stderr, "Udzwig tasmy M (%d) musi byc >= %d\n", M, MASS_S2);
        return 1;
    }
    if (8 * K <= M) { // z wytycznych
        fprintf(stderr, "Musi zachodzic warunek 8K > M (8*%d <= %d)\n", K, M);
        return 1;
    }
    if (L < MASS_S2) { // bez sensu zatka sie tasma
        fprintf(stderr, "Ladownosc ciezarowki L (%d) musi byc >= 8 (masa produktu drugiego stanowiska)\n", L);
        return 1;
    }
    if (N < 1) { // bez sensu zatka sie tasma
        fprintf(stderr, "Liczba ciezarowek N (%d) musi byc >= 1\n", N);
        return 1;
    }
    if (time_scale < 1) {
        fprintf(stderr, "Skala czasu time_scale (%d) musi byc >= 1\n", time_scale);
        return 1;
    }

    long max_procs = get_max_user_processes();
    long required_procs = 7 + (long)N; // 1 dyrektor + 4 dostawcy + 2 pracownicy + N kierowcow
    if (required_procs > max_procs - 50) { // 50 to bezpieczny zapas
        fprintf(stderr, "Liczba procesow (%ld) przekracza bezpieczny limit uzytkownika (%ld).\n", required_procs, max_procs);
        return 1;
    }

    logger_init();

    IPCContext ctx = ipc_create(P, K, M, L, N, time_scale);

    log_event(ROLE_DYREKTOR, "Start symulacji: P=%d, K=%d, M=%d, L=%d, N=%d, time_scale=%d", P, K, M, L, N, time_scale);

    char arg_buf[16];
    int total_children = 0;

    for (int i = 0; i < 4; i++) {
        snprintf(arg_buf, sizeof(arg_buf), "%d", i + 1);
        if (spawn_child("./bin/dostawca", arg_buf) > 0) total_children++;
    }

    for (int i = 0; i < 2; i++) {
        snprintf(arg_buf, sizeof(arg_buf), "%d", i + 1);
        if (spawn_child("./bin/pracownik", arg_buf) > 0) total_children++;
    }

    for (int i = 0; i < N; i++) {
        snprintf(arg_buf, sizeof(arg_buf), "%d", i + 1);
        if (spawn_child("./bin/kierowca", arg_buf) > 0) total_children++;
        else break; // jak nie ma miejsca to skoncz probowac
    }

    sleep(1);

    log_event(ROLE_DYREKTOR, "Uruchomiono wszystkie procesy potomne");

    sleep(40);
    log_event(ROLE_DYREKTOR, "Zamykam magazyn");
    ctx.state->warehouse_open = 0;
    log_event(ROLE_DYREKTOR, "Zamykam stanowiska");
    ctx.state->s1_active = 0;
    ctx.state->s2_active = 0;
    // zwalniaj czekajace procesy (na czas testowania)
    sem_change_val(ctx.sem_id, SEM_WAREHOUSE_FREE, 10, 0);
    sem_change_val(ctx.sem_id, SEM_P1, 2, 0);
    sem_change_val(ctx.sem_id, SEM_P2, 2, 0);
    sem_change_val(ctx.sem_id, SEM_P3, 2, 0);
    sem_change_val(ctx.sem_id, SEM_P4, 2, 0);
    sem_change_val(ctx.sem_id, SEM_BELT_SLOTS, 2, 0);
    sem_change_val(ctx.sem_id, SEM_BELT_MASS_FREE, 16, 0);
    sem_change_val(ctx.sem_id, SEM_BELT_ITEMS, total_children, 0);

    int finished = 0;
    while (finished < total_children) {
        pid_t ended = wait(NULL);
        if (ended == -1) {
            if (errno == EINTR) {
                continue;
            }
            log_sys_warning("Blad wait() w procesie Dyrektora");
            break;
        }
        finished++;
    }

    log_event(ROLE_DYREKTOR, "Wszystkie procesy potomne zakonczyly prace (%d/%d)", finished, total_children);

    ipc_destroy(&ctx);

    log_event(ROLE_DYREKTOR, "IPC posprzątane");

    return 0;
}