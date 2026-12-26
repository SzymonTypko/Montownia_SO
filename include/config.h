#ifndef CONFIG_H
#define CONFIG_H

#define SIZE_P1 1
#define SIZE_P2 2
#define SIZE_P3 3
#define SIZE_P4 3

#define MASS_S1 (SIZE_P1 + SIZE_P2 + SIZE_P3) // domyslnie 6
#define MASS_S2 (SIZE_P2 + SIZE_P3 + SIZE_P4) // domyslnie 8

// dostawcy 

#define SUPPLIER_DELIVERY_MIN_MS 3500
#define SUPPLIER_DELIVERY_MAX_MS 4500

// stanowiska

#define STATION_PRODUCTION_MIN_MS 3000
#define STATION_PRODUCTION_MAX_MS 4000

// ciezarowki

#define TRUCK_TRAVEL_MIN_MS 10000
#define TRUCK_TRAVEL_MAX_MS 20000

#define WAREHOUSE_STATE_FILE "magazyn_stan.txt"

#endif 