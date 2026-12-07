#include <stdio.h>
#include "config.h"

int main(void) {
    printf("Proces %s uruchomiony (masa S1=%d, S2=%d)\n", "pracownik", MASS_S1, MASS_S2);
    return 0;
}
