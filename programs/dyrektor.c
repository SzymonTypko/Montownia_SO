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

// pomoc wypisywana przy -h i --help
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

// obsługuje nazwane argumenty podane dyrektorowi
static void parse_options(int argc, char *argv[], int *P, int *K, int *M, int *L, int *N, int *time_scale) {
    if (argc == 1) return;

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

static volatile sig_atomic_t stop_flag = 0;            // SIGINT / SIGTERM
static volatile sig_atomic_t polecenie_1_flag = 0;     // SIGUSR1 (10)
static volatile sig_atomic_t polecenie_2_flag = 0;     // SIGUSR2 (12)
static volatile sig_atomic_t polecenie_3_flag = 0;     // SIGRTMIN (34)
static volatile sig_atomic_t polecenie_4_flag = 0;     // SIGRTMIN+1 (35)
static volatile sig_atomic_t polecenie_5_S1_flag = 0;  // SIGRTMIN+2 (36)
static volatile sig_atomic_t polecenie_5_S2_flag = 0;  // SIGRTMIN+3 (37)

// obsluguje poszczegolne sygnaly
static void handle_signal(int sig) {
    if (sig == SIGINT || sig == SIGTERM) {
        stop_flag = 1;
    } else if (sig == SIGUSR1) {
        polecenie_1_flag = 1;
    } else if (sig == SIGUSR2) {
        polecenie_2_flag = 1;
    } else if (sig == SIGRTMIN) {
        polecenie_3_flag = 1;
    } else if (sig == SIGRTMIN + 1) {
        polecenie_4_flag = 1;
    } else if (sig == SIGRTMIN + 2) {
        polecenie_5_S1_flag = 1;
    } else if (sig == SIGRTMIN + 3) {
        polecenie_5_S2_flag = 1;
    }
}

// definiuje ktore sygnaly beda obslugiwane
static void setup_signals(void) {
    struct sigaction sa;
    sa.sa_handler = handle_signal;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;

    if (sigaction(SIGINT, &sa, NULL) == -1) fatal_error("Blad sigaction(SIGINT)");
    if (sigaction(SIGTERM, &sa, NULL) == -1) fatal_error("Blad sigaction(SIGTERM)");
    if (sigaction(SIGUSR1, &sa, NULL) == -1) fatal_error("Blad sigaction(SIGUSR1)");
    if (sigaction(SIGUSR2, &sa, NULL) == -1) fatal_error("Blad sigaction(SIGUSR2)");
    if (sigaction(SIGRTMIN, &sa, NULL) == -1) fatal_error("Blad sigaction(SIGRTMIN)");
    if (sigaction(SIGRTMIN + 1, &sa, NULL) == -1) fatal_error("Blad sigaction(SIGRTMIN + 1)");
    if (sigaction(SIGRTMIN + 2, &sa, NULL) == -1) fatal_error("Blad sigaction(SIGRTMIN + 2)");
    if (sigaction(SIGRTMIN + 3, &sa, NULL) == -1) fatal_error("Blad sigaction(SIGRTMIN + 3)");
}

// zamyka magazyn i budzi dostawcow ktorzy ewentualnie tam sa lub przyjada
static void close_warehouse(IPCContext *ctx) {
    if (!ctx->state->warehouse_open) return;
    ctx->state->warehouse_open = 0;
    sem_change_val(ctx->sem_id, SEM_WAREHOUSE_FREE, 12, 0);
}

// zamyka dane stanowisko i wysyla do niego sygnal aby zakonczyl prace
static void close_station(IPCContext *ctx, int station, pid_t station_pids[2]) {
    if (station == 1) {
        if (!ctx->state->s1_active) return;
        ctx->state->s1_active = 0;
    } else if (station == 2) {
        if (!ctx->state->s2_active) return;
        ctx->state->s2_active = 0;
    } 
    else return;

    pid_t spid = station_pids[station - 1];
    if (spid > 0) kill(spid, SIGUSR1);
}

// budzi kierowncow na tasmie
static void wake_drivers(IPCContext *ctx, int total_children) {
    sem_change_val(ctx->sem_id, SEM_BELT_ITEMS, total_children, 0);
}

// zamyka magazyn i montownie - polecenie_3 / CTRL + C
static void shutdown_factory(IPCContext *ctx, int total_children, pid_t station_pids[2]) {
    close_warehouse(ctx);
    close_station(ctx, 1, station_pids);
    close_station(ctx, 2, station_pids);
    wake_drivers(ctx, total_children);
}

// tworzy proces potomny, podmienia mu kod i przekazuje argument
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

// zapisuje stan magazynu do pliku
static void save_warehouse_state(IPCContext *ctx) {
    int p1 = sem_get_val(ctx->sem_id, SEM_P1);
    int p2 = sem_get_val(ctx->sem_id, SEM_P2);
    int p3 = sem_get_val(ctx->sem_id, SEM_P3);
    int p4 = sem_get_val(ctx->sem_id, SEM_P4);

    FILE *f = fopen(WAREHOUSE_STATE_FILE, "w");
    if (f == NULL) {
        log_sys_warning("Nie udalo sie otworzyc pliku do zapisu stanu magazynu");
        return;
    }

    fprintf(f, "%d %d %d %d\n", p1, p2, p3, p4);
    fclose(f);

    log_event(ROLE_DYREKTOR, "Zapisano stan magazynu P1=%d P2=%d P3=%d P4=%d", p1, p2, p3, p4);
}

// odtwarza stan magazynu z pliku
static void load_warehouse_state(IPCContext *ctx) {
    FILE *f = fopen(WAREHOUSE_STATE_FILE, "r");
    if (f == NULL) {
        log_sys_warning("Nie udalo sie otworzyc pliku do odczytu stanu magazynu");
        return;
    }

    int p1 = 0, p2 = 0, p3 = 0, p4 = 0;
    if (fscanf(f, "%d %d %d %d", &p1, &p2, &p3, &p4) != 4) {
        log_error("Nieprawidlowy format pliku %s, zaczynam z pustym magazynem", WAREHOUSE_STATE_FILE);
        fclose(f);
        return;
    }
    fclose(f);

    int P = ctx->state->warehouse_cap_P;
    int used = p1 * SIZE_P1 + p2 * SIZE_P2 + p3 * SIZE_P3 + p4 * SIZE_P4;
    if (used > P) {
        log_error("Stan w pliku %s (%d) przekracza pojemnosc P=%d, zaczynam z pustym magazynem", WAREHOUSE_STATE_FILE, used, P);
        return;
    }

    sem_init_val(ctx->sem_id, SEM_P1, p1);
    sem_init_val(ctx->sem_id, SEM_P2, p2);
    sem_init_val(ctx->sem_id, SEM_P3, p3);
    sem_init_val(ctx->sem_id, SEM_P4, p4);
    sem_init_val(ctx->sem_id, SEM_WAREHOUSE_FREE, P - used);

    log_event(ROLE_DYREKTOR, "Odtworzono stan magazynu P1=%d P2=%d P3=%d P4=%d (zajete: %d/%d)", p1, p2, p3, p4, used, P);
}

int main(int argc, char *argv[]) {
    int P = 100;          // Pojemność magazynu
    int K = 4;           // Maksymalna liczba sztuk na taśmie
    int M = 30;          // Maksymalny udźwig taśmy 8K>M 
    int L = 20;          // Ładowność pojedynczej ciężarówki
    int N = 2;           // Liczba ciężarówek
    int time_scale = 3;  // przyspieszenie czasu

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
    
    load_warehouse_state(&ctx);
    
    log_event(ROLE_DYREKTOR, "Dyrektor uruchomiony (PID: %d) Dostepne sygnaly:", getpid());
    log_event(ROLE_DYREKTOR, "  kill -%d %d  -> polecenie_1 (zamknij magazyn)", SIGUSR1, getpid());
    log_event(ROLE_DYREKTOR, "  kill -%d %d  -> polecenie_2 (zamknij montownie)", SIGUSR2, getpid());
    log_event(ROLE_DYREKTOR, "  kill -%d %d  -> polecenie_3 (zamknij montownie i magazyn, zapisz stan magazynu do pliku)", SIGRTMIN, getpid());
    log_event(ROLE_DYREKTOR, "  kill -%d %d  -> polecenie_4 (odjazd czekajacej ciezarowki)", SIGRTMIN + 1, getpid());
    log_event(ROLE_DYREKTOR, "  kill -%d %d  -> polecenie_5 (zamknij stanowisko S1)", SIGRTMIN + 2, getpid());
    log_event(ROLE_DYREKTOR, "  kill -%d %d  -> polecenie_5 (zamknij stanowisko S2)", SIGRTMIN + 3, getpid());
    log_event(ROLE_DYREKTOR, "Start symulacji: P=%d, K=%d, M=%d, L=%d, N=%d, time_scale=%d", P, K, M, L, N, time_scale);

    char arg_buf[16];
    int total_children = 0;

    for (int i = 0; i < 4; i++) {
        snprintf(arg_buf, sizeof(arg_buf), "%d", i + 1);
        if (spawn_child("./bin/dostawca", arg_buf) > 0) total_children++;
    }

    pid_t station_pids[2] = { -1, -1 };
    for (int i = 0; i < 2; i++) {
        snprintf(arg_buf, sizeof(arg_buf), "%d", i + 1);
        pid_t pid = spawn_child("./bin/pracownik", arg_buf);
        if (pid > 0) {
            station_pids[i] = pid;
            total_children++;
        }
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

        if (polecenie_1_flag) {
            polecenie_1_flag = 0;
            log_event(ROLE_DYREKTOR, ">>> polecenie_1 (SIGUSR1): Zamykam magazyn");
            close_warehouse(&ctx);
        }

        if (polecenie_2_flag) {
            polecenie_2_flag = 0;
            log_event(ROLE_DYREKTOR, ">>> polecenie_2 (SIGUSR2): Zamykam montownie (S1 i S2)");
            close_station(&ctx, 1, station_pids);
            close_station(&ctx, 2, station_pids);
            wake_drivers(&ctx, total_children);
        }

        if (polecenie_3_flag) {
            polecenie_3_flag = 0;
            log_event(ROLE_DYREKTOR, ">>> polecenie_3 (SIGRTMIN): Zamykam magazyn i montownie jednoczesnie, zapisuje stan magazynu do pliku");
            save_warehouse_state(&ctx);
            shutdown_factory(&ctx, total_children, station_pids);
            break;
        }

        if (polecenie_4_flag) {
            polecenie_4_flag = 0;
            pid_t tpid = ctx.state->current_truck_pid;
            if (tpid > 0) {
                log_event(ROLE_DYREKTOR, ">>> polecenie_4 (SIGRTMIN+1): Wysylam SIGUSR1 do ciezarowki przy rampie (PID: %d)", tpid);
                if (kill(tpid, SIGUSR1) == -1) log_sys_warning("Blad kill(SIGUSR1) do ciezarowki");
            } else {
                log_event(ROLE_DYREKTOR, ">>> polecenie_4 (SIGRTMIN+1): Zadna ciezarowka nie stoi teraz przy rampie.");
            }
        }

        if (polecenie_5_S1_flag) {
            polecenie_5_S1_flag = 0;
            log_event(ROLE_DYREKTOR, ">>> polecenie_5 (SIGRTMIN+2): Zamykam stanowisko S1");
            close_station(&ctx, 1, station_pids);
        }

        if (polecenie_5_S2_flag) {
            polecenie_5_S2_flag = 0;
            log_event(ROLE_DYREKTOR, ">>> polecenie_5 (SIGRTMIN+3): Zamykam stanowisko S2");
            close_station(&ctx, 2, station_pids);
        }
    }

    log_event(ROLE_DYREKTOR, "Koncze symulacje");
    
    shutdown_factory(&ctx, total_children, station_pids);

    // czekaj na procesy potomne
    int finished = 0;
    while (finished < total_children) {
        pid_t ended = wait(NULL);
        if (ended == -1) {
            if (errno == EINTR) continue;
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