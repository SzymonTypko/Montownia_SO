# Projekt z przedmiotu Systemy Operacyjne 2026/2027

**Autor:** Szymon Typko  
**Numer albumu:** 158247  
**Kierunek:** Informatyka  
**Rok:** 2  
**Semestr:** 3  
**Przedmiot:** Systemy Operacyjne (Projekt)

**Repozytorium GitHub:** https://github.com/SzymonTypko/Montownia_SO

---

## 1. **Temat 18: Montownia** - Opis projektu 

W hali produkcyjnej/montowni znajdują się: magazyn na podzespoły, dwa stanowiska produkcyjne oraz taśma transportująca gotowe produkty na rampę z której ciężarówki rozwożą gotowe produkty do odbiorców.

Cztery różne typy podzespołów`P1`, `P2`, `P3` i `P4` przechowywane są w magazynie o pojemności `P` jednostek. Podzespół `P1` zajmuje jedną jednostkę magazynową, podzespół `P2` dwie, a podzespoły `P3` i `P4` trzy jednostki. Podzespoły pochodzą z 4 niezależnych źródeł i dostarczane są w nieokreślonych momentach czasowych. Fabryka przyjmuje do magazynu maksymalnie dużo podzespołów dla zachowania płynności produkcji. 

W hali znajdują się dwa stanowiska montażowe `S1` i `S2`. Podzespoły pobierane są z magazynu, przenoszone na stanowiska montażowe.
* na stanowisku `S1` składane są wyroby z podzespołów `P1`, `P2` i `P3`,
* na stanowisku `S2` składane są wyroby z podzespołów `P2`, `P3` i `P4`.

Gotowe produkty montowane na stanowiskach `S1` i `S2` są odkładane na taśmę transportową.

Na końcu taśmy stoi ciężarówka o ładowności `L` jednostek, którą należy zawsze załadować do pełna. Pracownicy ze stanowisk `S1` i `S2` starają się odkładać gotowe wyroby na taśmie najszybciej jak to możliwe. Taśma może przetransportować w danej chwili maksymalnie `K` sztuk produktów. Jednocześnie taśma ma ograniczony udźwig: maksymalnie do `M` jednostek masy, tak że niedopuszczalne jest położenie np. samych produktów ze stanowiska `S2` ($8K > M$). Produkty „zjeżdżające” z taśmy muszą od razu trafić na samochód dokładnie w takiej kolejności, w jakiej zostały położone na taśmie. Po zapełnieniu ciężarówki na jej miejsce pojawia się natychmiast (jeżeli jest dostępna) nowa o ładowności `L`. Łączna liczba ciężarówek wynosi `N`, każda o ładowności `L`. Ciężarówki rozwożą produkty i po losowym czasie $T_i$ wracają do montowni.

### Polecenia Dyrektora (obsługa sygnałów)
* **polecenie_1:** Magazyn kończy pracę.
* **polecenie_2:** Montownia kończy pracę.
* **polecenie_3:** Montownia i magazyn kończą pracę jednocześnie – aktualny stan magazynu jest zapisywany w pliku, a po ponownym uruchomieniu stan magazynu jest odtwarzany z pliku.
* **polecenie_4:** Ciężarówka, która w danym momencie stoi przy taśmie, może odjechać z montowni z niepełnym ładunkiem.
* **polecenie_5:** Pracownicy na wskazanym stanowisku kończą pracę.

Ciężarówki kończą pracę po rozwiezieniu wszystkich wyprodukowanych produktów.

### Wymagane moduły / procesy
* `Dyrektor` – proces zarządzający symulacją i wysyłający sygnały sterujące.
* `Dostawca` – procesy (4 niezależne źródła) dostarczające podzespoły `P1`–`P4` do magazynu.
* `Pracownik` – procesy obsługujące stanowiska montażowe `S1` i `S2`.
* `Kierowca ciężarówki` – procesy realizujące odbiór produktów z taśmy i transport (`N` ciężarówek).

Raport z przebiegu symulacji (logi) zapisywany jest w pliku tekstowym.

---

## 2. Założenia projektowe

### 2.1 Kompilacja i uruchomienie

```bash
make clean     # czyszczenie plików binarnych i obiektowych
make           # kompilacja wszystkich programów
```

Uruchomienie z domyślnymi parametrami:

```bash
./bin/dyrektor
```

Uruchomienie pomocy użycia:

```bash
./bin/dyrektor --help
```
```bash
./bin/dyrektor -h
```

Uruchomienie z własnymi parametrami:

```bash
./bin/dyrektor [P] [K] [M] [L] [N] [time_scale]
```

Uruchomienie niektórymi zmienionymi nazwanymi parametrami:

```bash
./bin/dyrektor --[parametr] [wartosc]
# np. "./bin/dyrektor --N 1000" uruchomi symulacje na domyślnych parametrach ale z tysiącem ciężarówek
```


### 2.2 Środowisko testowe

`torus.uck.pk.edu.pl` (Debian 13, Linux 6.12, `gcc 14.2.0`, `-std=c11 -Wall -Wextra -Werror`)

### 2.3 Tryb testowy / konfiguracja czasu

Projekt nie wymaga rekompilacji przy zmianie tempa symulacji — czas jest skalowany parametrem uruchomieniowym `time_scale` przekazywanym w `SharedState` i wykorzystywanym przez funkcję `ms_sleep_range()`. Bazowe zakresy opóźnień (w ms) znajdują się w `include/config.h` TODO link:

* Dostawcy: `SUPPLIER_DELIVERY_MIN_MS` – `SUPPLIER_DELIVERY_MAX_MS`
* Stanowiska S1/S2: `STATION_PRODUCTION_MIN_MS` – `STATION_PRODUCTION_MAX_MS`
* Ciężarówki: `TRUCK_TRAVEL_MIN_MS` – `TRUCK_TRAVEL_MAX_MS`

### 2.4 Struktura projektu

```text
ProjektSO/
├── include/                       # Pliki nagłówkowe
│   ├── config.h                   # Stałe, rozmiary, masy, czasy
│   ├── error_handler.h            # Obsługa błędów (fatal_error, log_sys_warning, log_error)
│   ├── ipc_utils.h                # Struktura SharedState, indeksy semaforów, operacje IPC
│   └── logger.h                   # Kolorowe logowanie zdarzeń z podziałem na role
├── src/
│   ├── error_handler.c
│   ├── ipc_utils.c
│   └── logger.c
├── programs/                      # Kod źródłowy procesów
│   ├── dyrektor.c                 # Proces główny (nadzorca)
│   ├── dostawca.c                 # Procesy dostawców (P1..P4)
│   ├── pracownik.c                # Procesy stanowisk montażowych (S1, S2)
│   └── kierowca.c                 # Procesy ciężarówek
├── bin/                           # Pliki wykonywalne
├── Makefile
├── magazyn_stan.txt               # Plik stanu magazynu (tworzony przy polecenie_3)
└── raport_montownia.txt           # Plik z logami (tworzony na końcu symulacji)
```

### 2.5 Założenia zadania

* Magazyn ma ograniczoną pojemność `P` (części: P1 = 1, P2 = 2, P3 = 3, P4 = 3 jednostki).

* 4 dostawców dostarcza podzespoły odpowiednich typów do magazynu w losowych odstępach czasu.

* 2 stanowiska montażowe:
* **S1** pobiera po 1 szt. P1, P2, P3 (łączna masa wyrobu: 6)
* **S2** pobiera po 1 szt. P2, P3, P4 (łączna masa wyrobu: 8)

* Taśma transportowa działa jako bufor kołowy **FIFO** o pojemności `K` sztuk i maksymalnym udźwigu `M` (z warunkiem `8K > M`).
* Przy rampie załadunkowej może stać jednocześnie tylko **1 ciężarówka**.

* Ciężarówki ładują wyroby o łącznej masie nieprzekraczającej ładowności `L`, po czym wyjeżdżają w trasę na losowy czas.

* Dyrektor obsługuje 5 poleceń za pomocą sygnałów System V / POSIX (`SIGUSR1`, `SIGUSR2`, `SIGRTMIN`..`SIGRTMIN+3`) oraz bezpieczne wyjście przez `SIGINT` (`Ctrl+C`) / `SIGTERM`.

* Polecenie 3 zapisuje aktualny stan magazynu (`P1..P4`) do pliku `magazyn_stan.txt`, który jest odtwarzany przy kolejnym uruchomieniu.

* Ciężarówki kończą pracę dopiero po rozwiezieniu wszystkich wyprodukowanych wyrobów z taśmy.

### 2.6 Architektura systemu

System oparty jest na architekturze wieloprocesowej (`fork()` + `execl()`):

| Proces | Liczba | Opis |
| --- | --- | --- |
| **Dyrektor**| 1 | Tworzy i usuwa zasoby IPC, odtwarza/zapisuje stan magazynu, uruchamia procesy potomne, obsługuje sygnały sterujące i zbiera zakończone procesy. |
| **Dostawca**| 4 | Dostarcza podzespoły P1–P4 do magazynu, pilnując wolnego miejsca. |
| **Pracownik**| 2 | Realizuje stanowisko S1 lub S2: atomowo pobiera 3 części, produkuje wyrób i odkłada go na taśmę FIFO. |
| **Kierowca**| N | Podjeżdża pod rampę, ładuje wyroby z taśmy FIFO do ładowności `L` (lub do otrzymania sygnału do odjazdu), rusza w trasę i kończy po rozwiezieniu wszystkiego. |

### 2.7 Parametry systemu (`dyrektor.c`)

| Parametr | Domyślna wartość | Opis |
| --- | --- | --- |
| `P` | `100` | Pojemność magazynu (w jednostkach pojemności) |
| `K` | `4` | Maksymalna liczba sztuk wyrobów na taśmie |
| `M` | `30` | Maksymalny udźwig taśmy (`8K > M`) |
| `L` | `20` | Ładowność pojedynczej ciężarówki |
| `N` | `2` | Liczba ciężarówek |
| `time_scale` | `1` | Współczynnik przyspieszenia czasu symulacji |

### 2.8 Walidacja danych (`dyrektor.c`) TODO link

Wszystkie parametry są walidowane przed uruchomieniem symulacji:

* `P >= 9` (minimalne miejsce na po jednej sztuce P1..P4: `1+2+3+3`)
* `K >= 1` (minimalnie jedno miejsce na taśmie)
* `M >= MASS_S2` (`8`) (taśma musi udźwignąć mase wyrobu stanowiska S2)
* `8 * K > M` (założenie z wytycznych)
* `L >= MASS_S2` (`8`) (ciężarówka musi być w stanie załadować wyrobu stanowiska S2)
* `N >= 1` (musi istnieć conajmniej jedna ciężarówka - inaczej zatkała by się taśma)
* `time_scale >= 1`
* Sprawdzenie limitu procesów użytkownika

---

## 3. Opis implementacji

### 3.1 Mechanizmy IPC

#### 3.1.1 Pamięć dzielona

Pamięć dzielona przechowuje strukturę `SharedState` zdefiniowaną w `include/ipc_utils.h` TODO link:

```c
typedef struct {
    // Parametry symulacji 
    int warehouse_cap_P;
    int belt_cap_K;
    int belt_max_M;
    int truck_cap_L;
    int trucks_count_N;
    int time_scale;

    // Stan magazynu
    int warehouse_open; // 1 = otwarty, 0 = zamknięty (polecenie_1 / polecenie_3)

    // Stan stanowisk montażowych
    int s1_active;       // 1 = pracuje, 0 = zatrzymane (polecenie_2 / polecenie_5)
    int s2_active;

    // Stan rampy
    pid_t current_truck_pid; // PID ciężarówki stojącej przy taśmie

    // Stan taśmy (ring)
    int belt_head;      // Indeks odczytu
    int belt_tail;      // Indeks zapisu
    int belt_mass;      // Aktualna masa produktów na taśmie
    int belt_count;     // Aktualna ilosc produktów na taśmie
    int belt_items[];   // Tablica elastyczna o rozmiarze K
} SharedState;
```

#### 3.1.2 Semafory (System V)

System wykorzystuje zestaw semaforów Systemu V:

| Semafor | Init | Funkcja |
| --- | --- | --- |
| `SEM_WAREHOUSE_FREE` | `P` | Wolne jednostki pojemności w magazynie |
| `SEM_P1` .. `SEM_P4` | `0` | Liczba dostępnych podzespołów P1..P4 w magazynie |
| `SEM_BELT` | `1` | Muteks chroniący bufor kołowy taśmy w pamięci dzielonej |
| `SEM_RAMP_FREE` | `1` | Muteks rampy załadunkowej (tylko 1 ciężarówka naraz) |
| `SEM_BELT_ITEMS` | `0` | Liczba wyrobów gotowych do odbioru na taśmie |
| `SEM_BELT_SLOTS` | `K` | Liczba wolnych miejsc (sztuk) na taśmie |
| `SEM_BELT_MASS_FREE` | `M` | Wolny udźwig (masa) na taśmie |

#### 3.1.3 Sygnały

| Sygnał | Numer | Nadawca | Odbiorca | Działanie |
| --- | --- | --- | --- | --- |
| `SIGUSR1` | `10` | Użytkownik | Dyrektor | `polecenie_1` – zamknięcie magazynu |
| `SIGUSR2` | `12` | Użytkownik | Dyrektor | `polecenie_2` – zamknięcie montowni (S1 i S2) |
| `SIGRTMIN` | `34` | Użytkownik | Dyrektor | `polecenie_3` – zapis stanu magazynu + zamknięcie magazynu i montowni |
| `SIGRTMIN+1` | `35` | Użytkownik | Dyrektor | `polecenie_4` – wymuszenie odjazdu ciężarówki spod rampy |
| `SIGRTMIN+2` | `36` | Użytkownik | Dyrektor | `polecenie_5` – zamknięcie stanowiska S1 |
| `SIGRTMIN+3` | `37` | Użytkownik | Dyrektor | `polecenie_5` – zamknięcie stanowiska S2 |
| `SIGUSR1` | `10` | Dyrektor | Kierowca | Przerwanie ładowania i wcześniejszy odjazd z rampy |
| `SIGUSR1` | `10` | Dyrektor | Pracownik | Przerwanie oczekiwania i zamknięcie stanowiska |
| `SIGINT` / `SIGTERM` | `2` / `15` | System | Dyrektor | Bezpieczne zamknięcie symulacji i posprzątanie IPC (dzieci ignorują `SIGINT`) |

---

## 4. Opis procesów

### 4.1 Proces główny – `programs/dyrektor.c`

* Waliduje parametry uruchomieniowe oraz limit procesów użytkownika.
* Tworzy i inicjalizuje zasoby IPC (`ipc_create()`).
* Odtwarza stan magazynu z pliku `magazyn_stan.txt` (`load_warehouse_state()`), jeśli plik istnieje.
* Uruchamia procesy potomne (`spawn_child()` przez `fork()` + `execl()`), wyłączając w nich domyślną obsługę `SIGINT`.
* W pętli głównej oczekuje na sygnały (`pause()`) i wykonuje polecenia 1–5.
* Po zakończeniu czeka na wszystkie procesy potomne (`wait()`) i usuwa zasoby IPC (`ipc_destroy()`).

### 4.2 Proces dostawcy – `programs/dostawca.c`

* Odbiera typ dostarczanej części (`1`–`4`), dołącza do IPC (`ipc_attach()`).
* Rezerwuje miejsce w magazynie (`SEM_WAREHOUSE_FREE`), zwiększa odpowiedni licznik `SEM_P1..SEM_P4` i czeka losowy czas przed kolejną dostawą.

### 4.3 Proces pracownika – `programs/pracownik.c`

* Odbiera typ stanowiska (`S1` lub `S2`), dołącza do IPC (`ipc_attach()`).
* Atomowo pobiera 3 wymagane podzespoły (`semop` na 3 semaforach naraz), zwalnia miejsce w magazynie (`SEM_WAREHOUSE_FREE`).
* Po wyprodukowaniu wyrobu atomowo rezerwuje miejsce i masę na taśmie (`semop` na `SEM_BELT_SLOTS` i `SEM_BELT_MASS_FREE`), zwalnia miejsce w magazynie (`SEM_WAREHOUSE_FREE`), a następnie pod muteksem `SEM_BELT` wpisuje wyrób na koniec bufora kołowego FIFO i budzi kierowców (`SEM_BELT_ITEMS`).

### 4.4 Proces kierowcy – `programs/kierowca.c`

* Odbiera nr ciezarowki, dołącza do IPC (`ipc_attach()`).
* Zajmuje rampę (`SEM_RAMP_FREE`), zapisuje swój PID w `current_truck_pid`.
* Pobiera wyroby z bufora kołowego FIFO dopóki mieszczą się na pace (`current_load + mass <= truck_cap_L`) lub do otrzymania sygnału `SIGUSR1`.
* Po zwolnieniu rampy wyrusza w trasę na losowy czas; gdy `s1_active == 0 && s2_active == 0`, taśma jest pusta i paka jest pusta – kończy proces.

---

## 5. Opis algorytmów

### 5.1 Atomowe pobieranie części i odkładanie na taśmę

Aby uniknąć deadlocków między S1, S2 oraz taśmą, zarówno pobranie 3 podzespołów z magazynu, jak i rezerwacja miejsca + udźwigu na taśmie odbywają się jako **pojedyncze, atomowe wywołanie `semop()`** na tablicy struktur `struct sembuf`.

### 5.2 Bezpieczne budzenie kierowców przy zamykaniu montowni

Gdy montownia kończy pracę, a taśma jest pusta, kierowcy mogą być uśpieni na `semop(SEM_BELT_ITEMS, -1)`. Dyrektor podbija ten semafor funkcją `wake_drivers()`. Kierowca po wybudzeniu wchodzi pod muteks `SEM_BELT` i sprawdza rzeczywisty licznik `ctx.state->belt_count`:

* jeśli `belt_count > 0` - zdejmuje realny produkt z bufora FIFO,
* jeśli `belt_count == 0` - `SEM_BELT_ITEMS` nie pokrywa sie z `belt_count` - rozpoznaje sygnał końca pracy, oddaje muteks i kończy zmianę.

---

## 6. Sekcje krytyczne kodu

### 6.1 Dostęp do bufora kołowego taśmy

Chroniony semaforem binarnym `SEM_BELT` z flagą `SEM_UNDO` (automatyczne zwolnienie w razie nagłego zabicia procesu).

**Kod:** [TODO link do pracownik.c / kierowca.c]

### 6.2 Dostęp do rampy załadunkowej

Chroniony semaforem binarnym `SEM_RAMP_FREE` z flagą `SEM_UNDO`. Zapis `current_truck_pid` następuje po zajęciu rampy, a jego wyzerowanie zawsze przed zwolnieniem rampy.

**Kod:** [TODO link do kierowca.c]

### 6.3 Zarządzanie pojemnością magazynu

- Dostawcy przed dodaniem części do magazynu muszą zarezerwować wymaganą liczbę jednostek na semaforze zliczającym `SEM_WAREHOUSE_FREE` (`-part_size`). Dopiero po udanej rezerwacji zwiększają licznik odpowiedniego podzespołu (`SEM_P1..SEM_P4` o `+1`). Chroni to magazyn przed przepełnieniem i wyklucza konieczność dodatkowego muteksu na same liczniki sztuk.  
  
    **Kod:** [TODO link do dostawca.c]

- Pracownicy zwalniają miejsce w magazynie (`SEM_WAREHOUSE_FREE + product_mass`) dopiero po atomowym pobraniu wszystkich trzech wymaganych podzespołów.

    **Kod:** [TODO link do pracownik.c]

### 6.4 Atomowa rezerwacja miejsca i udźwigu na taśmie 

Odłożenie wyrobu na taśmę wymaga jednoczesnego spełnienia dwóch warunków: wolnego miejsca (`SEM_BELT_SLOTS >= 1`) oraz wystarczającego udźwigu (`SEM_BELT_MASS_FREE >= product_mass`). Rezerwacja obu zasobów odbywa się w **jednym atomowym wywołaniu `semop()`** przed wejściem pod muteks `SEM_BELT`. Zapobiega to sytuacji, w której pracownik zajmuje slot bez wolnej masy (albo odwrotnie) i blokuje drugiego pracownika lub kierowcę.

**Kod:** [TODO link do pracownik.c]

---

## 7. Testy

[TODO do uzupełnienia]

Pomysly
- duze N - obciazeniowy
- dostawca p1 lub p4 nie dowozi - czy z jedym stanowiskiem ruszy
- sygnaly - np ten z wczesniejszym odjazdem
- zabicie ciezarowki przy rampie - sprawdzic czy odda innej dostep czy deadlock
- zapis i odczyt magazynu - nawet jak zmienie pomiedzy wywolaniami rozmiar
- niskie wartosci na tasmie K = 1, M = 8, L = 8, P = 9 - takie waskie gardlo czy sie nie dedlokuje

---

## 8. Zrealizowane funkcjonalności

* Wieloprocesowa architektura (`fork()` + `execl()`)
* Synchronizacja semaforami Systemu V (z atomowymi operacjami wielosemaforowymi)
* Pamięć dzielona Systemu V z dynamicznym rozmiarem tablicy taśmy (`belt_items[]`)
* Bufor kołowy FIFO na taśmie transportowej
* Obsługa wszystkich 5 poleceń Dyrektora przez sygnały (`SIGUSR1`, `SIGUSR2`, `SIGRTMIN`..`SIGRTMIN+3`)
* Komunikacja sygnałowa między procesami (Dyrektor -> Kierowca / Pracownik)
* Zapis i odtwarzanie stanu magazynu z pliku (`magazyn_stan.txt`)
* Walidacja parametrów wejściowych i limitów procesów użytkownika
* Kolorowy system logowania zdarzeń i spójna obsługa błędów (`error_handler`)
* Bezpieczne zamykanie i sprzątanie zasobów IPC (`ipc_destroy`)

---

## 9. Napotkane problemy

### 9.1 Przedwczesny odjazd ciężarówek i ładowanie „S0”

**Problem:** Sprawdzenie `SEM_BELT_ITEMS == 0` powodowało odjazd po 1 produkcie, a po wybudzeniu na koniec symulacji kierowca czytał pustą komórkę tablicy (`S0`) i obniżał masę poniżej zera.

**Rozwiązanie:** Blokujące oczekiwanie na `SEM_BELT_ITEMS` poza muteksem `SEM_BELT` oraz weryfikacja rzeczywistego licznika `belt_count == 0` pod muteksem.

### 9.2 Przekłamany stan magazynu przy zamykaniu stanowisk

**Problem:** Sztuczne podbijanie `SEM_P1..SEM_P4` w celu obudzenia śpiącego pracownika zawyżało zapisywany stan w `magazyn_stan.txt`.

**Rozwiązanie:** Przerwanie blokującego `semop()` sygnałem `SIGUSR1` wysłanym bezpośrednio na PID danego pracownika (bez modyfikacji wartości semaforów magazynu).

### 9.3 Złożona synchronizacja magazynu i ryzyko zakleszczenia przy pobieraniu 3 części

**Problem:** W pierwotnej wersji liczba podzespołów (`P1`–`P4`) była przechowywana w pamięci dzielonej (`SharedState`), co wymuszało użycie dodatkowego muteksu oraz wielu pomocniczych semaforów pilnujących różnych etapów dostępu do magazynu. Dodatkowo pobieranie trzech wymaganych części przez stanowiska `S1` i `S2` jako osobnych operacji groziło zakleszczeniem (np. `S1` rezerwuje `P2`, `S2` rezerwuje `P3` i oba procesy blokują się nawzajem).

**Rozwiązanie:** Zastąpienie liczników w `SharedState` bezpośrednio semaforami zliczającymi `SEM_P1..SEM_P4` oraz użycie pojedynczego, atomowego wywołania `semop()` na tablicy trzech struktur `struct sembuf` TODO link . Jądro systemu przydziela pracownikowi wszystkie trzy wymagane podzespoły jednocześnie albo nie pobiera żadnego, co całkowicie wyeliminowało problem zakleszczeń i uprościło architekturę magazynu.

---

## 10. Linki do fragmentów kodu

### 10.1 Tworzenie i obsługa procesów

TODO linki 

| Funkcja | Plik | Linia |
|---------|------|-------|
| fork() - tworzenie procesu potomnego | dyrektor.c |  |
| execl() - uruchomienie procesów potomnych | dyrektor.c |  |
| wait() - czekanie na zakończenie procesów potomnych | dyrektor.c |  |
| exit() - zakończenie procesu | error_handler.c |  |


### 10.2 Obsługa sygnałów

| Funkcja | Plik | Linia |
|---------|------|-------|
| handle_signal() - obsługa sygnałów dla dyrektora | dyrektor.c |  |
| handle_stop_signal() - obsługa zatrzymania stanowiska | pracownik.c |  |
| handle_leave_signal() - obsługa wcześniejszego odjazdu | kierowca.c |  |
| sigaction() - przypisanie handlera do danych sygnałów | dyrektor.c |  |
| signal() - ignorowanie sygnałów przez procesy potomne | dyrektor.c |  |
| kill() - wysyłanie SIGUSR1 do danego stanowiska | dyrektor.c |  |
| kill() - wysyłanie SIGUSR1 do ciężarówki przy rampie | dyrektor.c |  |

### 10.3 Semafory System V

| Funkcja | Plik | Linia |
|---------|------|-------|
| semget(IPC_CREAT) - tworzenie semaforów | ipc_utils.c |  |
| semctl(SETVAL) - inicjalizacja semaforów | ipc_utils.c |  |
| semctl(IPC_RMID) - usuwanie semaforów | ipc_utils.c |  |
| semctl(GETVAL) - pobeiranie wartosci semaforów | ipc_utils.c |  |
| semop() - operacje wait/signal/... | ipc_utils.c |  |
| semop(sem_ops[]) - pobieranie trzech części atomowo | pracownik.c |  |

### 10.4 Pamięć dzielona System V

| Funkcja | Plik | Linia |
|---------|------|-------|
| shmget(IPC_CREAT) - tworzenie segmentu | ipc_utils.c |  |
| shmat() - przyłączenie | ipc_utils.c |  |
| shmdt() - odłączenie | ipc_utils.c |  |
| shmctl(IPC_RMID) - usuwanie | ipc_utils.c |  |

### 10.5 Funkcje pomocnicze

| Funkcja | Plik | Linia |
|---------|------|-------|
| ftok() | ipc_utils.c |  |
| calculate_shm_size() | ipc_utils.c |  |
| ipc_attach() | ipc_utils.c |  |
| ipc_destroy() | ipc_utils.c |  |
| ms_sleep_range() | ipc_utils.c |  |
| spawn_child() | dyrektor.c |  |
| log_event() | logger.c |  |
| get_max_user_processes() | error_handler.c |  |
| save_warehouse_state() | dyrektor.c |  |
| load_warehouse_state() | dyrektor.c |  |

---

