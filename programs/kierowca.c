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

static volatile sig_atomic_t leave_early = 0;

static void handle_leave_signal() {
    leave_early = 1;
}

static void setup_truck_signal(void) {
    struct sigaction sa;
    sa.sa_handler = handle_leave_signal;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;
    if (sigaction(SIGUSR1, &sa, NULL) == -1) {
        fatal_error("Blad sigaction(SIGUSR1) w kierowcy");
    }
}

int main(int argc, char *argv[]) {
    int arg = -1;
    if (argc > 1) arg = parse_arg(argv[1], "arg kierowcy");
    if (arg < 1) {
        log_error("Cos poszlo nie tak z ciezarowka nr. %d\n", arg);
        return 1;
    }
    srand((time(NULL) ^ getpid()));
    IPCContext ctx = ipc_attach();
    setup_truck_signal();
    int current_load = 0;
    log_event(ROLE_KIEROWCA, "Kierowca nr. %d gotowy", arg);

    while (1) {
        // podjedz do rampy tak aby nie skolidowac sie z innym kierowca
        if (sem_wait_op(ctx.sem_id, SEM_RAMP_FREE, SEM_UNDO) == -1) {
            break;
        }

        ctx.state->current_truck_pid = getpid();
        leave_early = 0;
        int flag = 0;

        // laduj
        while (current_load < ctx.state->truck_cap_L && !leave_early) {
            // czekaj az cos bedzie na tasmie 
            struct sembuf op;
            op.sem_num = SEM_BELT_ITEMS;
            op.sem_op = -1;
            op.sem_flg = 0;
            if (semop(ctx.sem_id, &op, 1) == -1) {
                if (errno == EINTR && leave_early) {
                    log_event(ROLE_KIEROWCA, "> Otrzymano sygnal na przedwczesny odjazd");
                    break;
                }
                if (errno == EINTR) continue;
                flag = 1;
                break;
            }

            // wez ekskluzywny dostep do tasmy 
            if (sem_wait_op(ctx.sem_id, SEM_BELT, SEM_UNDO) == -1) {
                flag = 1;
                break;
            }

            // jezeli ilosc jest inna niz wartosc semafora to znaczy ze dyrektor zakonczyl symulacje
            // jezeli zakonczyla sie symulacja to wake_drivers podbil SEM_BELT_ITEMS czyli przechodze do tego miejsca
            // jezeli belt_count == 0 to wiadomo ze obudzil dyrektor 
            // jezeli belt_count != 0 to normalnie sie wybudzil bo cos sie pojawilo na tasmie
            if (ctx.state->belt_count == 0) {
                sem_signal_op(ctx.sem_id, SEM_BELT, SEM_UNDO);
                break;
            }

            int station = ctx.state->belt_items[ctx.state->belt_head];
            int mass = (station == 1) ? MASS_S1 : MASS_S2;

            // nie misci sie produkt z tasmy
            if (current_load > 0 && current_load + mass > ctx.state->truck_cap_L) {
                sem_signal_op(ctx.sem_id, SEM_BELT, SEM_UNDO);  // oddaj dostep do tasmy pracownikowi lub innej ciezarowce
                sem_signal_op(ctx.sem_id, SEM_BELT_ITEMS, 0);   // jednak odloz produkt bo sie i tak nie zmiesci
                break;
            }

            ctx.state->belt_head = (ctx.state->belt_head + 1) % ctx.state->belt_cap_K;
            ctx.state->belt_count--;
            ctx.state->belt_mass -= mass;
            current_load += mass;

            // oddaj dostep do tasmy
            sem_change_val(ctx.sem_id, SEM_BELT, 1, SEM_UNDO); 

            // uaktualnij dane tasmy budzac pracownika
            sem_change_val(ctx.sem_id, SEM_BELT_SLOTS, 1, 0);
            sem_change_val(ctx.sem_id, SEM_BELT_MASS_FREE, mass, 0);

            log_event(ROLE_KIEROWCA, "Ciezarowka nr. %d zaladowala S%d (+%d) | Paka: %d/%d | Tasma: %d szt, %d masy",
            arg, station, mass, current_load, ctx.state->truck_cap_L, ctx.state->belt_count, ctx.state->belt_mass);
        }

        if (flag) break;

        // odjedz z rampy i zwolnij miejsce przy rampie
        if (sem_change_val(ctx.sem_id, SEM_RAMP_FREE, 1, SEM_UNDO) == -1) break;

        ctx.state->current_truck_pid = 0;

        // odjedz lub koncz robote
        if (current_load > 0 || leave_early) {
            log_event(ROLE_KIEROWCA, "Ciezarowka nr. %d rusza w trase (Ladunek: %d/%d)", arg, current_load, ctx.state->truck_cap_L);
            ms_sleep_range(ctx.state->time_scale, TRUCK_TRAVEL_MIN_MS, TRUCK_TRAVEL_MAX_MS);
            current_load = 0;
            leave_early = 0;
        } else if (!ctx.state->s1_active && !ctx.state->s2_active) break;
    }

    log_event(ROLE_KIEROWCA, "Ciezarowka nr. %d zakonczyla prace", arg);
    ipc_detach(&ctx);
    return 0;
}
