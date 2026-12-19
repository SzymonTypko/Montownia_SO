#ifndef IPC_UTILS_H
#define IPC_UTILS_H

#include <sys/types.h>
#include <stdbool.h>

#define WAREHOUSE_STATE_FILE "stan_magazynu.txt" // do polecenie_3 dyrektora 

enum {
    SEM_WAREHOUSE_FREE = 0, // robi za licznik dostepnego miejsca w magazynie
    SEM_P1 = 2,             // robi za licznik czesci p1
    SEM_P2 = 3,             // robi za licznik czesci p2
    SEM_P3 = 4,             // robi za licznik czesci p3
    SEM_P4 = 5,             // robi za licznik czesci p4
    SEM_BELT = 6,           // stanowiska | tasma   // aby dwoch pracownikow nie polozylo naraz na tasme w to samo miejsce
    SEM_RAMP_FREE = 7,      // czy jest miejsce zaparkowac ciezarowką do odbioru    // aby ciezarowki nie zaparkowaly naraz
    SEM_BELT_ITEMS = 8,     // ile gotowych produktow jest na tasmie    // aby ciezarowka nie brala jak nic nie ma 
    SEM_BELT_SLOTS = 9,     // ile jest wolnych miejsc na tasmie - maks K   // aby nie probowali klasc jak jest pelna tasma
    SEM_BELT_MASS_FREE = 10,// ile masy mozna polozyc na tasmie maks M  // aby nie probowali klasc jak tasma jest przeladowana
    SEM_COUNT = 11          // ilosc semaforow
};

// Główna struktura umieszczana w pamięci dzielonej
typedef struct {
    // Parametry symulacji 
    int warehouse_cap_P; // Pojemność magazynu P
    int belt_cap_K;      // Maksymalna liczba sztuk na taśmie K 
    int belt_max_M;      // Maksymalny udźwig taśmy M 
    int truck_cap_L;     // Ładowność pojedynczej ciężarówki L 
    int trucks_count_N;  // Łączna liczba ciężarówek N 
    int time_scale;      // Mnożnik prędkości symulacji 1 - normalny, >1 - szybszy

    // Stan magazynu
    int warehouse_open; // 1 = otwarty, 0 = zamknięty (polecenie_1 / polecenie_3)

    // Stan stanowisk montażowych
    int s1_active;       // 1 = pracuje, 0 = zatrzymane (polecenie_2 / polecenie_5)
    int s2_active;
    long total_produced; // ile wyprodukowano aby nie zostało nic nierozwiezionego po zatrzymaniu produkcji

    // Stan ciężarówek
    pid_t current_truck_pid; // PID ciężarówki stojącej przy taśmie
    int current_truck_load;  // Aktualna liczba wyrobów na ciężarówce tasmie
    int force_depart;        // 1 = wymuszony odjazd niepełnej ciężarówki (polecenie_4)
    long total_delivered;    // ile rozwiozły ciężarówki aby nie zostało nic nierozwiezionego po zatrzymaniu produkcji

    // Stan taśmy (ring)
    int belt_head;      // Indeks najstarszego produktu (do zdjęcia przez ciężarówkę)
    int belt_tail;      // Indeks pierwszego wolnego miejsca (do położenia przez pracownika)
    int belt_mass;      // Aktualna masa produktów na taśmie
    int belt_items[];   // Tablica elastyczna o rozmiarze K: 1 = wyrób S1, 2 = wyrób S2
} SharedState;

// dla wygody wszystko razem
typedef struct {
    int shm_id;
    int sem_id;
    SharedState *state;
} IPCContext;

// uspij na losowy czas z przedzialu [min;max], przeskaluj ten czas przez time_scale
void ms_sleep_range(int time_scale, int min, int max);

// pamiec dzielona

size_t calculate_shm_size(int belt_cap_K);
IPCContext ipc_create(int P, int K, int M, int L, int N, int time_scale);
IPCContext ipc_attach();
void ipc_detach(IPCContext *ctx);
void ipc_destroy(IPCContext *ctx);

// semafory

void sem_init_val(int sem_id, int sem_num, int val);
int sem_wait_op(int sem_id, int sem_num, int flags);
int sem_signal_op(int sem_id, int sem_num, int flags);
int sem_change_val(int sem_id, int sem_num, int val, int flags);
int sem_wait_parts(int sem_id, int s1, int s2, int s3);
int sem_wait_belt(int sem_id, int mass);
int sem_get_val(int sem_id, int sem_num);

#endif