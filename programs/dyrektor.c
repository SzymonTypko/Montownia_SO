#include <stdio.h>
#include "config.h"
#include "error_handler.h"
#include "logger.h"
#include "ipc_utils.h"
#include <unistd.h>
#include <errno.h>
#include <sys/wait.h>
#include <signal.h>
#include <string.h>
#include <stdlib.h>

static volatile sig_atomic_t stop_flag = 0;

static void print_usage(const char *program_name) {
    printf("Uzycie: %s [P K M L N time_scale]\n", program_name);
    printf("       %s [--P wartosc] [--K wartosc] [--M wartosc] [--L wartosc] [--N wartosc] [--time-scale wartosc]\n", program_name);
    printf("       %s --help\n\n", program_name);
    printf("Parametry:\n");
    printf("  --P wartosc            Pojemnosc magazynu (domyslnie: 100; minimum: 9)\n");
    printf("  --K wartosc            Maksymalna liczba produktow na tasmie (domyslnie: 4; minimum: 1)\n");
    printf("  --M wartosc            Maksymalny udzwig tasmy (domyslnie: 30; minimum: %d; musi byc 8*K > M)\n", MASS_S2);
    printf("  --L wartosc            Ladownosc ciezarowki (domyslnie: 20; minimum: %d)\n", MASS_S2);
    printf("  --N wartosc            Liczba ciezarowek (domyslnie: 2; minimum: 1)\n");
    printf("  --time-scale wartosc   Skala czasu (domyslnie: 1; minimum: 1; ilu-krotnie przyspiesza symulacje)\n");
    printf("  -h, --help             Wyswietla te pomoc\n\n");
    printf("Przyklad: %s --P 120 --K 5 --M 35 --L 25 --N 3 --time-scale 10\n", program_name);
}

static void parse_options(int argc, char *argv[], int *P, int *K, int *M, int *L, int *N, int *time_scale) {
    if (argc == 1) {
        return;
    }

    if (strcmp(argv[1], "--help") == 0 || strcmp(argv[1], "-h") == 0) {
        print_usage(argv[0]);
        exit(0);
    }

    // bez -- / -
    if (argv[1][0] != '-') {
        if (argc > 7) {
            log_error("Za duzo argumentow, uzyj --help\n");
            exit(1);
        }
        if (argc > 1) *P = parse_arg(argv[1], "P");
        if (argc > 2) *K = parse_arg(argv[2], "K");
        if (argc > 3) *M = parse_arg(argv[3], "M");
        if (argc > 4) *L = parse_arg(argv[4], "L");
        if (argc > 5) *N = parse_arg(argv[5], "N");
        if (argc > 6) *time_scale = parse_arg(argv[6], "time_scale");
        return;
    }

    for (int i = 1; i < argc; i++) {
        const char *option = argv[i];
        if (strcmp(option, "--help") == 0 || strcmp(option, "-h") == 0) {
            print_usage(argv[0]);
            exit(0);
        }
        if (i + 1 >= argc) {
            log_error("Brak wartosci dla parametru %s uzyj --help\n", option);
            exit(1);
        }

        int *target = NULL;
        const char *param_name = NULL;
        if (strcmp(option, "--P") == 0) {
            target = P; param_name = "P";
        } else if (strcmp(option, "--K") == 0) {
            target = K; param_name = "K";
        } else if (strcmp(option, "--M") == 0) {
            target = M; param_name = "M";
        } else if (strcmp(option, "--L") == 0) {
            target = L; param_name = "L";
        } else if (strcmp(option, "--N") == 0) {
            target = N; param_name = "N";
        } else if (strcmp(option, "--time-scale") == 0) {
            target = time_scale; param_name = "time_scale";
        } else {
            log_error("Nieznany parametr: %s uzyj --help\n", option);
            exit(0);
        }

        *target = parse_arg(argv[++i], param_name);
    }
}

static void handle_shutdown_signal(int sig) {
    (void)sig;
    stop_flag = 1;
}

static void setup_signals(void) {
    struct sigaction sa;
    sa.sa_handler = handle_shutdown_signal;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;

    if (sigaction(SIGINT, &sa, NULL) == -1) {
        fatal_error("Blad sigaction(SIGINT)");
    }
    if (sigaction(SIGTERM, &sa, NULL) == -1) {
        fatal_error("Blad sigaction(SIGTERM)");
    }
}

// zamknij wszystko, obudz procesy
static void shutdown_factory(IPCContext *ctx, int total_children) {
    ctx->state->warehouse_open = 0;
    ctx->state->s1_active = 0;
    ctx->state->s2_active = 0;

    // obudz dostawcow czekajacych az sie zwolni miejsce w magazynie
    sem_change_val(ctx->sem_id, SEM_WAREHOUSE_FREE, 12, 0);

    // obudz pracownikow czekajacych na czesci
    sem_change_val(ctx->sem_id, SEM_P1, 2, 0);
    sem_change_val(ctx->sem_id, SEM_P2, 2, 0);
    sem_change_val(ctx->sem_id, SEM_P3, 2, 0);
    sem_change_val(ctx->sem_id, SEM_P4, 2, 0);

    // obudz pracownikow przy pelnej tasmie
    sem_change_val(ctx->sem_id, SEM_BELT_SLOTS, 2, 0);
    sem_change_val(ctx->sem_id, SEM_BELT_MASS_FREE, 16, 0);

    // obudz kierowcow przy pustej tasmie
    sem_change_val(ctx->sem_id, SEM_BELT_ITEMS, total_children, 0);
}

static pid_t spawn_child(const char *program_path, const char *arg) {
    pid_t pid = fork();
    if (pid == -1) {
        char msg[256];
        snprintf(msg, sizeof(msg), "Blad fork() w spawn_child() dla %s %s", program_path, arg);
        log_sys_warning(msg);
    }

    if (pid == 0) {
        signal(SIGINT, SIG_IGN); // dzieci ignoruja ctrl+c
        execl(program_path, program_path, arg, (char *)NULL);
        fatal_error("Blad execl() podczas uruchamiania programu");
    }

    return pid;
}

int main(int argc, char *argv[]) {
    int P = 100;          // Pojemność magazynu
    int K = 4;           // Maksymalna liczba sztuk na taśmie
    int M = 30;          // Maksymalny udźwig taśmy 8K>M 
    int L = 20;          // Ładowność pojedynczej ciężarówki
    int N = 2;           // Liczba ciężarówek
    int time_scale = 10;  // przyspieszenie czasu

    parse_options(argc, argv, &P, &K, &M, &L, &N, &time_scale);

    if (P < 9) { // bo 1+2+3+3
        log_error("Pojemnosc magazynu P (%d) musi wynosic co najmniej 9\n", P);
        return 1;
    }
    if (K < 1) { // pusta tasma nie ma sensu
        log_error("Pojemnosc tasmy K (%d) musi byc >= 1\n", K);
        return 1;
    }
    if (M < MASS_S2) { // musza byc 2 rozne produkty 
        log_error("Udzwig tasmy M (%d) musi byc >= %d\n", M, MASS_S2);
        return 1;
    }
    if (8 * K <= M) { // z wytycznych
        log_error("Musi zachodzic warunek 8K > M (8*%d <= %d)\n", K, M);
        return 1;
    }
    if (L < MASS_S2) { // bez sensu zatka sie tasma
        log_error("Ladownosc ciezarowki L (%d) musi byc >= 8 (masa produktu drugiego stanowiska)\n", L);
        return 1;
    }
    if (N < 1) { // bez sensu zatka sie tasma
        log_error("Liczba ciezarowek N (%d) musi byc >= 1\n", N);
        return 1;
    }
    if (time_scale < 1) {
        log_error("Skala czasu time_scale (%d) musi byc >= 1\n", time_scale);
        return 1;
    }

    long max_procs = get_max_user_processes();
    long required_procs = 7 + (long)N; // 1 dyrektor + 4 dostawcy + 2 pracownicy + N kierowcow
    if (required_procs > max_procs - 50) { // 50 to bezpieczny zapas
        log_error("Liczba procesow (%ld) przekracza bezpieczny limit uzytkownika (%ld).\n", required_procs, max_procs - 50);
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

    setup_signals();
    log_event(ROLE_DYREKTOR, "Nacisnij Ctrl+C aby zakonczyc symulacje");

    while (!stop_flag) {
        pause(); // czekaj na sygnal
    }

    log_event(ROLE_DYREKTOR, "Koncze symulacje\nStan magazynu:\nP1: %d\nP2: %d\nP3: %d\nP4: %d\n",
        sem_get_val(ctx.sem_id, SEM_P1),sem_get_val(ctx.sem_id, SEM_P2),sem_get_val(ctx.sem_id, SEM_P3),sem_get_val(ctx.sem_id, SEM_P4)
    );
    
    shutdown_factory(&ctx, total_children);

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