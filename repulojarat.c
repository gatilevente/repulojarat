/*
Készítsen egy programot, amely egy repülõjárat jegykezelõ rendszerét modellezi.
A repülõ 10 sorral rendelkezik, soronként 4 hellyel.
A program funkciói:
Foglalás egy adott helyre (sor és hely).
Hely felszabadítása.
A repülõ aktuális állapotának kiírása (mely helyek foglaltak).
Az összes hely felszabadítása és a program bezárása.
Tipp:
Használjon kétdimenziós tömböt az ülések tárolására (pl. char seats[10][4]).
Egy foglalt helyet jelöljön 'X'-szel, egy szabadot '-'-val.
A menü vezérléséhez használjon switch-case szerkezetet.
*/

#include <stdio.h>
#include <ctype.h>

// Külön függvény a helyek törlésére (kódismétlés elkerülése)
void ulesekAlaphelyzetbe(char ulesek[10][4]) {
    for (int i = 0; i < 10; i++) {
        for (int j = 0; j < 4; j++) {
            ulesek[i][j] = '-';
        }
    }
}

int main() {
    char ulesek[10][4];

    // Kezdeti inicializálás
    ulesekAlaphelyzetbe(ulesek);

    while (1) {
        printf("\nRepulo jegykezelo rendszer\n");
        printf("1. Foglalas egy adott helyre\n");
        printf("2. Hely felszabaditasa\n");
        printf("3. A repulo aktualis allapotanak kiirasa\n");
        printf("4. Az osszes hely felszabaditasa\n");
        printf("5. Az osszes hely felszabaditasa es a program bezarasa\n");
        printf("Valasztas: ");

        int valasztas;
        // Bemenet ellenőrzése a végtelen ciklus elkerülésére
        if (scanf("%d", &valasztas) != 1) {
            printf("Hibas bemenet!\n");
            while(getchar() != '\n'); // Puffer ürítése
            continue;
        }

        switch (valasztas) {
            case 1: {
                int sor_szam;
                char ules_betuja;
                printf("Adja meg a sor szamat (1-10): ");
                scanf("%d", &sor_szam);
                printf("Adja meg a hely betujet (A-D): ");
                scanf(" %c", &ules_betuja);

                ules_betuja = toupper(ules_betuja);

                int sor_index = sor_szam - 1;
                int oszlop_index = ules_betuja - 'A';

                if (sor_index < 0 || sor_index > 9 || oszlop_index < 0 || oszlop_index > 3) {
                    printf("Ervenytelen sor vagy hely!\n");
                    break;
                }

                if (ulesek[sor_index][oszlop_index] == '-') {
                    ulesek[sor_index][oszlop_index] = 'X';
                    printf("Sikeres foglalas!\n");
                } else {
                    printf("A hely mar foglalt!\n");
                }
                break;
            }

            case 2: {
                int sor_szam;
                char ules_betuja;
                printf("Adja meg a sor szamat (1-10): ");
                scanf("%d", &sor_szam);
                printf("Adja meg a hely betujet (A-D): ");
                scanf(" %c", &ules_betuja);

                ules_betuja = toupper(ules_betuja);

                int sor_index = sor_szam - 1;
                int oszlop_index = ules_betuja - 'A';

                if (sor_index < 0 || sor_index > 9 || oszlop_index < 0 || oszlop_index > 3) {
                    printf("Ervenytelen sor vagy hely!\n");
                    break;
                }

                if (ulesek[sor_index][oszlop_index] == 'X') {
                    ulesek[sor_index][oszlop_index] = '-';
                    printf("Sikeres felszabaditas!\n");
                } else {
                    printf("A hely mar szabad!\n");
                }
                break;
            }

            case 3: {
                for (int i = 0; i < 10; i++) {
                    printf("Sor %d: ", i + 1);
                    for (int j = 0; j < 4; j++) {
                        printf("%c ", ulesek[i][j]);
                    }
                    printf("\n");
                }
                break;
            }

            case 4: {
                ulesekAlaphelyzetbe(ulesek);
                printf("Osszes hely felszabaditva.\n");
                break;
            }

            case 5: {
                ulesekAlaphelyzetbe(ulesek);
                printf("Osszes hely felszabaditva. A program bezarul.\n");
                return 0;
            }

            default:
                printf("Ervenytelen valasztas!\n");
                break;
        }
    }

    return 0;
}
