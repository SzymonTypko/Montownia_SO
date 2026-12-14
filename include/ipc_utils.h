#ifndef IPC_UTILS_H
#define IPC_UTILS_H

#include <sys/types.h>
#include <stdbool.h>

#define WAREHOUSE_STATE_FILE "stan_magazynu.txt" // do polecenie_3 dyrektora 

enum {
    SEM_WAREHOUSE = 0,  // magazyn | stanowiska i dostawca  // aby jednoczesnie jeden proces zmienial stan magazynu
    SEM_BELT = 1,       // stanowiska | tasma   // aby dwoch pracownikow nie polozylo naraz na tasme w to samo miejsce
    SEM_RAMP_FREE = 2,  // czy jest miejsce zaparkowac ciezarowką do odbioru    // aby ciezarowki nie zaparkowaly naraz
    SEM_BELT_ITEMS = 3, // ile gotowych produktow jest na tasmie    // aby ciezarowka nie brala jak nic nie ma 
    SEM_BELT_SLOTS = 4, // ile jest wolnych miejsc na tasmie - maks K   // aby nie probowali klasc jak jest pelna tasma
    SEM_COUNT = 5       // ilosc semaforow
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
    int p1;
    int p2;
    int p3;
    int p4;
    int warehouse_used; // Aktualnie zajęte jednostki (p1*1 + p2*2 + p3*3 + p4*3)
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
    int belt_count;     // Aktualna liczba produktów na taśmie
    int belt_mass;      // Aktualna masa produktów na taśmie
    int belt_items[];   // Tablica elastyczna o rozmiarze K: 1 = wyrób S1, 2 = wyrób S2
} SharedState;

// dla wygody wszystko razem
typedef struct {
    int shm_id;
    int sem_id;
    SharedState *state;
} IPCContext;

// losuj liczbe z przedzialu [min,max]
int randrange(int min, int max);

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
int sem_get_val(int sem_id, int sem_num);

#endif