# Projekt z przedmiotu Systemy Operacyjne 2026/2027
**Temat 18: Montownia**

* **Autor:** Szymon Typko (nr albumu: 158247)
* **Repozytorium GitHub:** https://github.com/SzymonTypko/Montownia_SO

---

## 1. Opis zadania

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