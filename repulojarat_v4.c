#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <ctype.h>

#define SOROK 10
#define OSZLOPOK 4
#define VAROLISTA_MERET 5
#define UNDO_MERET 10

// 1. Allapotgep a jaratoknak (enum)
typedef enum
{
    TERVEZETT,
    BESZALLAS,
    KESIK,
    ELMARADT,
    LEVEGOBEN
} JaratAllapot;

typedef enum
{
    FIZETESRE_VAR,
    KIFIZETVE,
    VISSZATERITVE,
    NEM_JELENT_MEG
} FizetesiAllapot;

// 2. Utas struktura
typedef struct
{
    int foglalt;              // 0 = szabad, 1 = foglalt
    char nev[50];
    int eletkor;
    float utas_tomeg;         // kg
    float poggyasz_tomeg;     // kg
    char foglalasi_kod[15];   // pl. PN-482-7
    int fizetett_ar;          // HUF
    FizetesiAllapot fiz_allapot;
} Utas;

// 3. Korkoros puffer (Ring Buffer) a Varolistahoz (FIFO)
typedef struct
{
    Utas varakozok[VAROLISTA_MERET];
    int head;                 // Kovetkezo kiszolgalando indexe
    int tail;                 // Kovetkezo beillesztendo indexe
    int db;                   // Aktualisan varakozok szama
} Varolista;

// 4. Jarat struktura (Kibovitve uzemanyaggal, varolistaval es hoterkeppel)
typedef struct
{
    char jaratszam[10];
    char celallomas[30];
    char gep_tipus[20];
    int alap_ar;              // HUF
    time_t indulasi_ido;      // Rendszerido (s)
    JaratAllapot allapot;

    // Fizikai es uzemanyag parameterek (SI: kg, m, km)
    float ures_tomeg;         // kg
    float mtow;               // Max felszallotomeg (kg)
    float ures_cg_x;          // Ures gep sulypontja orrtol (m)
    float tavolsag_km;        // Utvonal hossza (km)
    float fogyasztas_kg_km;   // Kerozin fogyasztas (kg/km)

    Utas ulesek[SOROK][OSZLOPOK];
    int hoterkep[SOROK][OSZLOPOK]; // Hanyszor foglaltak le az adott ulest
    Varolista varolista;
} Jarat;

// 5. Verem (Stack) az Undo (Visszavonas) funkciohoz (LIFO)
typedef enum { MUVELET_FOGLALAS, MUVELET_TORLES } MuveletTipus;

typedef struct
{
    MuveletTipus tipus;
    int jarat_idx;
    int sor;
    int oszlop;
    Utas mentett_utas;
    int volt_varolistas_behuzas; // 1 = ha torlesnel valaki beult a helyere a varolistarol
} UndoElem;

typedef struct
{
    UndoElem elemek[UNDO_MERET];
    int teteje;               // Stack pointer (SP)
} UndoStack;

void sulypontEsUzemanyagSzamitas(Jarat *j);

// --- SEGEDFUGGVENYEK ---

void pufferUritese()
{
    int c;
    while ((c = getchar()) != '\n' && c != EOF);
}

// Biztonsagos egesz szam beolvaso [min, max] korlattal
int beolvasInt(const char *uzenet, int min, int max)
{
    int ertek;
    while (1)
    {
        printf("%s", uzenet);
        if (scanf("%d", &ertek) == 1 && ertek >= min && ertek <= max)
        {
            pufferUritese();
            return ertek;
        }
        printf("  [!] Hibas bemenet! Kerem adjon meg egy egesz szamot %d es %d kozott.\n", min, max);
        pufferUritese();
    }
}

// Biztonsagos lebegopontos szam beolvaso [min, max] korlattal (SI: kg, km)
float beolvasFloat(const char *uzenet, float min, float max)
{
    float ertek;
    while (1)
    {
        printf("%s", uzenet);
        if (scanf("%f", &ertek) == 1 && ertek >= min && ertek <= max)
        {
            pufferUritese();
            return ertek;
        }
        printf("  [!] Hibas ertek! Megengedett tartomany: %.1f - %.1f\n", min, max);
        pufferUritese();
    }
}

// Biztonsagos szoveg beolvaso
void beolvasString(const char *uzenet, char *cel, int max_hossz)
{
    while (1)
    {
        printf("%s", uzenet);
        char formatum[16];
        sprintf(formatum, "%%%ds", max_hossz - 1);
        if (scanf(formatum, cel) == 1)
        {
            pufferUritese();
            return;
        }
        pufferUritese();
    }
}

// DRY: Kozponti fizikai es sulypont-kalkulator (Nem ismeteljuk a kodban!)
void kiszamolFizika(const Jarat *j, float *out_uzemanyag, float *out_tow, float *out_cg_x, float *out_cg_y, int *out_utasok)
{
    float y_koord[OSZLOPOK] = {-1.5f, -0.5f, 0.5f, 1.5f};
    float uzemanyag = j->tavolsag_km * j->fogyasztas_kg_km * 1.15f;
    float ossz_tomeg = j->ures_tomeg + uzemanyag;
    float nyomatek_x = ossz_tomeg * j->ures_cg_x;
    float nyomatek_y = 0.0f;
    int utas_db = 0;

    for (int r = 0; r < SOROK; r++)
    {
        float x_koord = (r + 1) * 0.8f;
        for (int c = 0; c < OSZLOPOK; c++)
        {
            if (j->ulesek[r][c].foglalt)
            {
                float m = j->ulesek[r][c].utas_tomeg + j->ulesek[r][c].poggyasz_tomeg;
                ossz_tomeg += m;
                nyomatek_x += m * x_koord;
                nyomatek_y += m * y_koord[c];
                utas_db++;
            }
        }
    }
    if (out_uzemanyag) *out_uzemanyag = uzemanyag;
    if (out_tow)       *out_tow = ossz_tomeg;
    if (out_cg_x)      *out_cg_x = nyomatek_x / ossz_tomeg;
    if (out_cg_y)      *out_cg_y = nyomatek_y / ossz_tomeg;
    if (out_utasok)    *out_utasok = utas_db;
}

// DRY: Kozponti uleskategoria es jegyar-kalkulator (Varolistasoknak es csoportoknak is!)
int kiszamolUlesAr(const Jarat *j, int r_idx, int c_idx, float poggyasz_kg, const char *kupon)
{
    int ar = j->alap_ar;
    // Last Minute dinamikus arazas az indulasig hatralevo ido alapjan
    double hatralevo_ora = difftime(j->indulasi_ido, time(NULL)) / 3600.0;
    if (hatralevo_ora >= 12.0 && hatralevo_ora < 48.0)
    {
        ar = (int)(ar * 1.20f); // 12-48 ora: +20% felar
    }
    else if (hatralevo_ora >= 2.0 && hatralevo_ora < 12.0)
    {
        ar = (int)(ar * 1.50f); // 2-12 ora: +50% surgossegi felar
    }
    else if (hatralevo_ora >= 0.5 && hatralevo_ora < 2.0)
    {
        // 30-120 perc: Last Minute rulett (50% esellyel -40% akcio, 50% esellyel +80% uzleti ar)
        if ((j->indulasi_ido + r_idx + c_idx) % 2 == 0) ar = (int)(ar * 0.60f);
        else ar = (int)(ar * 1.80f);
    }
    if (r_idx < 2) ar *= 2;                       // First Class (1-2. sor)
    else if (r_idx == 4) ar += 5000;              // Exit Row (5. sor)

    if (c_idx == 0 || c_idx == 3) ar += 3000;     // Ablak felar (A, D)
    else ar += 1500;                              // Folyoso felar (B, C)

    if (poggyasz_kg > 23.0f)
    {
        ar += (int)((poggyasz_kg - 23.0f) * 2000.0f);
    }
    if (kupon != NULL && strcmp(kupon, "PANNON2026") == 0)
    {
        ar = (int)(ar * 0.8f);
    }
    return ar;
}

int veletlen_szam(int min, int max)
{
    return rand() % (max - min + 1) + min;
}

const char* allapotSzoveg(JaratAllapot a)
{
    switch (a)
    {
    case TERVEZETT:
        return "TERVEZETT";
    case BESZALLAS:
        return "BESZALLAS";
    case KESIK:
        return "KESIK";
    case ELMARADT:
        return "ELMARADT";
    case LEVEGOBEN:
        return "LEVEGOBEN";
    default:
        return "ISMERETLEN";
    }
}

// --- VEREM (UNDO) MUVELETEK ---

void undoPush(UndoStack *verem, MuveletTipus tipus, int j_idx, int r, int c, Utas u, int volt_vl)
{
    if (verem->teteje < UNDO_MERET - 1)
    {
        verem->teteje++;
    }
    else
    {
        for (int i = 0; i < UNDO_MERET - 1; i++) verem->elemek[i] = verem->elemek[i + 1];
    }
    verem->elemek[verem->teteje] = (UndoElem)
    {
        tipus, j_idx, r, c, u, volt_vl
    };
}

// Visszatesz egy utast a korkoros varolista LEGELEJERE (Undo eseten!)
void varolistaVisszateszElore(Jarat *j, Utas u)
{
    if (j->varolista.db >= VAROLISTA_MERET) return;
    j->varolista.head = (j->varolista.head - 1 + VAROLISTA_MERET) % VAROLISTA_MERET;
    j->varolista.varakozok[j->varolista.head] = u;
    j->varolista.db++;
}

// --- VAROLISTA (RING BUFFER) MUVELETEK ---

void varolistaHozzaad(Jarat *j)
{
    if (j->varolista.db >= VAROLISTA_MERET)
    {
        printf("Hiba: A varolista erre a jaratra megtelt (Max %d fo)!\n", VAROLISTA_MERET);
        return;
    }
    Utas u;
    printf("\n--- Feliratkozas Varolistara (%s) ---\n", j->jaratszam);
    beolvasString("Utas neve (szokoz nelkul): ", u.nev, 50);
    u.eletkor = beolvasInt("Eletkor (1-120 ev): ", 1, 120);
    u.utas_tomeg = beolvasFloat("Utas tomege (20.0 - 200.0 kg): ", 20.0f, 200.0f);
    u.poggyasz_tomeg = beolvasFloat("Poggyasz tomege (0.0 - 50.0 kg): ", 0.0f, 50.0f);

    u.fizetett_ar = j->alap_ar; // Varolistasok alaparon kapjak a jegyet
    int rand_resz = veletlen_szam(100, 999);
    sprintf(u.foglalasi_kod, "WL-%d-0", rand_resz);
    u.foglalt = 1;
    u.fiz_allapot = KIFIZETVE;

    // Beillesztes a korkoros puffer vegere (tail)
    j->varolista.varakozok[j->varolista.tail] = u;
    j->varolista.tail = (j->varolista.tail + 1) % VAROLISTA_MERET;
    j->varolista.db++;

    printf("[OK] %s sikeresen felkerult a varolistara! (%d. helyen)\n", u.nev, j->varolista.db);
}

// Kiveszi az elso varakozot, es kiszamolja a konkret uleshez tartozo kategorias arat!

int varolistaKiveszEsBeultet(Jarat *j, int r, int c)
{
    if (j->varolista.db == 0) return 0;
    Utas varakozo = j->varolista.varakozok[j->varolista.head];
    j->varolista.head = (j->varolista.head + 1) % VAROLISTA_MERET;
    j->varolista.db--;

    // Megkapja a konkret ules (First Class / Ablak / Poggyasz) pontos arat!
    varakozo.fizetett_ar = kiszamolUlesAr(j, r, c, varakozo.poggyasz_tomeg, NULL);
    varakozo.fiz_allapot = FIZETESRE_VAR; // Majd bejelentkezeskor fizeti ki a vegso arat
    j->ulesek[r][c] = varakozo;

    printf("  -> [VAROLISTA AKTIVALVA] %s megkapta a(z) %d%c ulest! (Kategoria ar: %d Ft, Statusz: FIZETESRE_VAR)\n",
           varakozo.nev, r + 1, 'A' + c, varakozo.fizetett_ar);
    return 1;
}

void utolsoMuveletVisszavonasa(Jarat jaratok[], UndoStack *verem)
{
    if (verem->teteje < 0)
    {
        printf("\n[UNDO] Nincs visszavonhato muvelet a veremben!\n");
        return;
    }
    UndoElem e = verem->elemek[verem->teteje--];
    Jarat *j = &jaratok[e.jarat_idx];

    if (e.tipus == MUVELET_FOGLALAS)
    {
        j->ulesek[e.sor][e.oszlop].foglalt = 0;
        if (j->hoterkep[e.sor][e.oszlop] > 0)
        {
            j->hoterkep[e.sor][e.oszlop]--;
        }
        printf("\n[UNDO] Foglalas visszavonva: %s (%s jarat, %d%c ules felszabaditva).\n",
               e.mentett_utas.nev, j->jaratszam, e.sor + 1, 'A' + e.oszlop);
    }
    else if (e.tipus == MUVELET_TORLES)
    {
        if (e.volt_varolistas_behuzas && j->ulesek[e.sor][e.oszlop].foglalt)
        {
            Utas vl_utas = j->ulesek[e.sor][e.oszlop];
            varolistaVisszateszElore(j, vl_utas);
            printf("[UNDO] %s visszakerult a varolista 1. helyere.\n", vl_utas.nev);
        }
        j->ulesek[e.sor][e.oszlop] = e.mentett_utas;
        j->ulesek[e.sor][e.oszlop].foglalt = 1;
        printf("\n[UNDO] Torles visszavonva: %s visszakerult a(z) %d%c ulesre!\n",
               e.mentett_utas.nev, e.sor + 1, 'A' + e.oszlop);
    }
    sulypontEsUzemanyagSzamitas(j);
}

// --- INICIALIZALAS ---

void jaratokInicializalasa(Jarat jaratok[], int jaratok_szama)
{
    time_t most = time(NULL);

    // 1. Jarat
    strcpy(jaratok[0].jaratszam, "W6-2341");
    strcpy(jaratok[0].celallomas, "Milano (MXP)");
    strcpy(jaratok[0].gep_tipus, "Airbus A321neo");
    jaratok[0].indulasi_ido = most + (20 * 60); // 20 perc mulva (Kapuzaras teszt)
    jaratok[0].allapot = BESZALLAS;
    jaratok[0].tavolsag_km = 780.0f;
    jaratok[0].fogyasztas_kg_km = 2.8f;
    jaratok[0].ures_tomeg = 46000.0f;
    jaratok[0].mtow = 55000.0f;

    // 2. Jarat
    strcpy(jaratok[1].jaratszam, "FR-8812");
    strcpy(jaratok[1].celallomas, "London (STN)");
    strcpy(jaratok[1].gep_tipus, "Boeing 737-800");
    jaratok[1].indulasi_ido = most + (120 * 60);
    jaratok[1].allapot = TERVEZETT;
    jaratok[1].tavolsag_km = 1450.0f;
    jaratok[1].fogyasztas_kg_km = 3.1f;
    jaratok[1].ures_tomeg = 41400.0f;
    jaratok[1].mtow = 52000.0f;

    // 3. Jarat
    strcpy(jaratok[2].jaratszam, "LH-1337");
    strcpy(jaratok[2].celallomas, "Frankfurt (FRA)");
    strcpy(jaratok[2].gep_tipus, "Airbus A320");
    jaratok[2].indulasi_ido = most + (240 * 60);
    jaratok[2].allapot = TERVEZETT;
    jaratok[2].tavolsag_km = 820.0f;
    jaratok[2].fogyasztas_kg_km = 2.9f;
    jaratok[2].ures_tomeg = 42000.0f;
    jaratok[2].mtow = 50000.0f;

    // 4. Jarat (UJ)
    strcpy(jaratok[3].jaratszam, "IB-3402");
    strcpy(jaratok[3].celallomas, "Madrid (MAD)");
    strcpy(jaratok[3].gep_tipus, "Boeing 787-8");
    jaratok[3].indulasi_ido = most + (360 * 60); // 6 ora mulva
    jaratok[3].allapot = TERVEZETT;
    jaratok[3].tavolsag_km = 1975.0f;
    jaratok[3].fogyasztas_kg_km = 4.8f;
    jaratok[3].ures_tomeg = 119000.0f;
    jaratok[3].mtow = 140000.0f;

    // 5. Jarat (UJ)
    strcpy(jaratok[4].jaratszam, "LX-2250");
    strcpy(jaratok[4].celallomas, "Zurich (ZRH)");
    strcpy(jaratok[4].gep_tipus, "Airbus A220-300");
    jaratok[4].indulasi_ido = most + (480 * 60); // 8 ora mulva
    jaratok[4].allapot = TERVEZETT;
    jaratok[4].tavolsag_km = 790.0f;
    jaratok[4].fogyasztas_kg_km = 2.1f;
    jaratok[4].ures_tomeg = 37000.0f;
    jaratok[4].mtow = 44000.0f;

    for (int k = 0; k < jaratok_szama; k++)
    {
        jaratok[k].alap_ar = veletlen_szam(12, 45) * 1000;
        jaratok[k].ures_cg_x = 4.5f;

        jaratok[k].varolista.head = 0;
        jaratok[k].varolista.tail = 0;
        jaratok[k].varolista.db = 0;

        for (int i = 0; i < SOROK; i++)
        {
            for (int j = 0; j < OSZLOPOK; j++)
            {
                jaratok[k].ulesek[i][j].foglalt = 0;
                jaratok[k].hoterkep[i][j] = 0;
            }
        }
    }
}

// --- MERNOKI TELEMETRIA: SULYPONT ES UZEMANYAG ---

void sulypontEsUzemanyagSzamitas(Jarat *j)
{
    float uzemanyag_tomeg, ossz_tomeg, cg_x, cg_y;
    int utasok_szama;
    kiszamolFizika(j, &uzemanyag_tomeg, &ossz_tomeg, &cg_x, &cg_y, &utasok_szama);

    printf("\n--- [MERNOKI TELEMETRIA ES UZEMANYAG: %s] ---\n", j->jaratszam);
    printf("Utvonal: %.0f km | Szukseges kerozin (+15%% tartalek): %.1f kg\n", j->tavolsag_km, uzemanyag_tomeg);
    printf("Utasok szama: %d fo | Varolistan: %d fo\n", utasok_szama, j->varolista.db);
    printf("Aktualis felszallotomeg (TOW): %.1f kg (MTOW: %.1f kg)\n", ossz_tomeg, j->mtow);
    printf("Sulypont: X_CG = %.3f m (Orr-Farok), Y_CG = %.3f m (Bal-Jobb)\n", cg_x, cg_y);

    if (ossz_tomeg > j->mtow) printf("[!] KRITIKUS HIBA: Tullepte a maximalis felszallotomeget (MTOW)!\n");
    if (cg_x < 4.40f || cg_x > 4.60f) printf("[!] STABILITASI HIBA: Hossziranyu sulypont (X_CG) hataron kivul!\n");
    if (cg_y < -0.005f) printf("[!] STABILITASI FIGYELMEZTETES: A gep balra huz! Ultessen utast a jobb oldalra (C, D)!\n");
    else if (cg_y > 0.005f) printf("[!] STABILITASI FIGYELMEZTETES: A gep jobbra huz! Ultessen utast a bal oldalra (A, B)!\n");
    else printf("[OK] Aerodinamikai egyensuly es felszallotomeg rendben.\n");
    printf("---------------------------------------------------\n");
}

// Ulesterkep + Hoterkep jelolesek
void terkepKirajzolasa(Jarat *j)
{
    printf("\n=== Ulesterkep: %s (%s) ===\n", j->jaratszam, j->celallomas);
    printf("Jelmagyarazat: [O] Szabad | [X] Foglalt | [*] Nepszeru szabad ules\n");
    printf("     A B   C D\n");
    for (int r = 0; r < SOROK; r++)
    {
        printf("%2d   ", r + 1);
        for (int c = 0; c < OSZLOPOK; c++)
        {
            char jel = 'O';
            if (j->ulesek[r][c].foglalt) jel = 'X';
            else if (j->hoterkep[r][c] >= 2) jel = '*'; // Ha mar legalabb 2x foglaltak korabban

            printf("%c ", jel);
            if (c == 1) printf("  ");
        }
        if (r < 2) printf("  <- First Class (+100%%)");
        else if (r == 4) printf("  <- Exit Row (+5000 Ft, 18+)");
        else printf("  <- Economy");
        printf("\n");
    }
    printf("==========================================\n");
}

// --- EGYENI FOGLALAS ---

void jegyFoglalas(Jarat jaratok[], int jaratok_szama, UndoStack *verem)
{
    int idx = beolvasInt("\nValasszon jaratot: ", 1, jaratok_szama);
    int j_idx = idx - 1;
    Jarat *j = &jaratok[j_idx];

    if (j->allapot == ELMARADT || j->allapot == LEVEGOBEN)
    {
        printf("Hiba: Erre a jaratra nem lehet foglalni (Allapot: %s)!\n", allapotSzoveg(j->allapot));
        return;
    }
    double hatralevo_masodperc = difftime(j->indulasi_ido, time(NULL));
    if (hatralevo_masodperc < 30 * 60)
    {
        printf("\n[GATE CLOSED] A jarat 30 percen belul indul (%.0f perc van hatra). Foglalas lezarva!\n", hatralevo_masodperc / 60);
        return;
    }

    terkepKirajzolasa(j);

    printf("Szeretne inkabb varolistara feliratkozni? (I / N): ");
    char vl_valasz;
    scanf(" %c", &vl_valasz);
    pufferUritese();
    if (toupper((unsigned char)vl_valasz) == 'I')
    {
        varolistaHozzaad(j);
        return;
    }

    int sor = beolvasInt("Adja meg a sort (1-10): ", 1, SOROK);
    char oszlop_betu;

    printf("Adja meg az oszlopot (A, B, C, D): ");
    scanf(" %c", &oszlop_betu);
    pufferUritese();
    oszlop_betu = (char)toupper((unsigned char)oszlop_betu);

    int c_idx = oszlop_betu - 'A';
    if (c_idx < 0 || c_idx >= OSZLOPOK)
    {
        printf("Hibas oszlop!\n");
        return;
    }
    int r_idx = sor - 1;

    if (j->ulesek[r_idx][c_idx].foglalt)
    {
        printf("Ez az ules mar foglalt! Feliratkozik a varolistara? (I / N): ");
        char v;
        scanf(" %c", &v);
        pufferUritese();
        if (toupper((unsigned char)v) == 'I') varolistaHozzaad(j);
        return;
    }

    Utas uj_utas;
    beolvasString("Utas neve (szokoz nelkul): ", uj_utas.nev, 50);
    uj_utas.eletkor = beolvasInt("Eletkor (1-120 ev): ", 1, 120);
    if (sor == 5 && uj_utas.eletkor < 18)
    {
        printf("Hiba: A veszkijarati (5.) sorba csak 18 ev felettiek ulhetnek!\n");
        return;
    }
    uj_utas.utas_tomeg = beolvasFloat("Utas tomege (20.0 - 200.0 kg): ", 20.0f, 200.0f);
    uj_utas.poggyasz_tomeg = beolvasFloat("Poggyasz tomege (0.0 - 50.0 kg): ", 0.0f, 50.0f);

    if (uj_utas.poggyasz_tomeg > 23.0f)
    {
        printf("Poggyasz tulsuly (>23 kg)! Extra dij: %d Ft\n", (int)((uj_utas.poggyasz_tomeg - 23.0f) * 2000));
    }

    char kupon[20];
    beolvasString("VIP kuponkod (vagy 'N'): ", kupon, 20);
    if (strcmp(kupon, "PANNON2026") == 0)
    {
        printf("-> VIP Kupon elfogadva! 20%% kedvezmeny!\n");
    }

    int vegso_ar = kiszamolUlesAr(j, r_idx, c_idx, uj_utas.poggyasz_tomeg, kupon);

    int rand_resz = veletlen_szam(100, 999);
    int checksum = (rand_resz + sor + c_idx) % 10;
    sprintf(uj_utas.foglalasi_kod, "PN-%d-%d", rand_resz, checksum);

    uj_utas.fizetett_ar = vegso_ar;
    uj_utas.foglalt = 1;
    int fiz = beolvasInt("Kifizeti most a jegyet? (1 = KIFIZETVE, 0 = FIZETESRE_VAR): ", 0, 1);
    uj_utas.fiz_allapot = fiz ? KIFIZETVE : FIZETESRE_VAR;

    j->ulesek[r_idx][c_idx] = uj_utas;
    j->hoterkep[r_idx][c_idx]++;

    // Elmentjuk a verembe (Undo)
    undoPush(verem, MUVELET_FOGLALAS, j_idx, r_idx, c_idx, uj_utas, 0);

    printf("\n+------------------------------------------+\n");
    printf("|              BESZALLOKARTYA              |\n");
    printf("+------------------------------------------+\n");
    printf("| Utas:   %-32s |\n", uj_utas.nev);
    printf("| Jarat:  %-10s Cel: %-16s |\n", j->jaratszam, j->celallomas);
    printf("| Ules:   %2d%c        Ar:  %-12d Ft |\n", sor, oszlop_betu, vegso_ar);
    printf("| Kod:    %-32s |\n", uj_utas.foglalasi_kod);
    printf("+------------------------------------------+\n");

    sulypontEsUzemanyagSzamitas(j);
}

// --- AUTOMATIKUS CSOPORTOS ULTETO ALGORITMUS ---

void csoportosFoglalas(Jarat jaratok[], int jaratok_szama, UndoStack *verem)
{
    printf("\n--- Automatikus Csoportos Ultetes ---\n");
    int idx = beolvasInt("Valasszon jaratot: ", 1, jaratok_szama);
    int j_idx = idx - 1;
    Jarat *j = &jaratok[j_idx];

    if (difftime(j->indulasi_ido, time(NULL)) < 30 * 60 || j->allapot == ELMARADT)
    {
        printf("Erre a jaratra mar nem lehet foglalni!\n");
        return;
    }

    if (difftime(j->indulasi_ido, time(NULL)) < 30 * 60 || j->allapot == ELMARADT)
    {
        printf("Erre a jaratra mar nem lehet foglalni!\n");
        return;
    }

    int letszam = beolvasInt("Hany fo utazik egyutt (2 - 4)?: ", 2, 4);
    int van_kiskoru = beolvasInt("Van a csoportban 18 ev alatti szemely? (1 = Igen, 0 = Nem): ", 0, 1);
    printf("Hany fo utazik egyutt (2 - 4)? ");
    if (scanf("%d", &letszam) != 1 || letszam < 2 || letszam > 4)
    {
        printf("Csoportos foglalas 2 es 4 fo kozott lehetseges!\n");
        pufferUritese();
        return;
    }
    printf("Van a csoportban 18 ev alatti szemely? (1 = Igen, 0 = Nem): ");
    scanf("%d", &van_kiskoru);
    pufferUritese();

    // Matrixbejaro algoritmus: keresunk egy sort, ahol 'letszam' db egymas melletti szabad hely van
    int talalt_sor = -1, kezdo_oszlop = -1;
    for (int r = 0; r < SOROK; r++)
    {
        if (r == 4 && van_kiskoru) continue; // 5. sor (Exit row) kizarva kiskoruaknak!

        int egymas_mellett = 0;
        for (int c = 0; c < OSZLOPOK; c++)
        {
            if (!j->ulesek[r][c].foglalt)
            {
                egymas_mellett++;
                if (egymas_mellett == letszam)
                {
                    talalt_sor = r;
                    kezdo_oszlop = c - letszam + 1;
                    break;
                }
            }
            else
            {
                egymas_mellett = 0;
            }
        }
        if (talalt_sor != -1) break;
    }

    if (talalt_sor == -1)
    {
        printf("Sajnos nincs %d db egymas melletti szabad hely a gepen!\n", letszam);
        return;
    }
    printf("\nTalaltunk %d egymas melletti helyet a(z) %d. sorban!\n", letszam, talalt_sor + 1);
    int csop_fizetve = beolvasInt("Kifizetik most a csoportos jegyeket? (1 = KIFIZETVE, 0 = FIZETESRE_VAR): ", 0, 1);

    for (int k = 0; k < letszam; k++)
    {
        int c = kezdo_oszlop + k;
        Utas u;
        u.foglalt = 1;
        printf("\n--- %d. Utas adatai (Ules: %d%c) ---\n", k + 1, talalt_sor + 1, 'A' + c);
        beolvasString("  Utas neve (szokoz nelkul): ", u.nev, 50);
        u.eletkor = beolvasInt("  Eletkor (1-120 ev): ", 1, 120);
        u.utas_tomeg = beolvasFloat("  Utas tomege (20.0 - 200.0 kg): ", 20.0f, 200.0f);
        u.poggyasz_tomeg = beolvasFloat("  Poggyasz tomege (0.0 - 50.0 kg): ", 0.0f, 50.0f);

        u.fizetett_ar = kiszamolUlesAr(j, talalt_sor, c, u.poggyasz_tomeg, NULL);
        if (k >= 2) // A 3. utastol (index: 2, 3) 10% csoportkedvezmeny!
        {
            u.fizetett_ar = (int)(u.fizetett_ar * 0.90f);
            printf("  [CSOPORTKEDVEZMENY] 3. fotol -10%% kedvezmeny ervenyesitve!\n");
        }
        u.fiz_allapot = csop_fizetve ? KIFIZETVE : FIZETESRE_VAR;

        int rand_resz = veletlen_szam(100, 999);
        int checksum = (rand_resz + (talalt_sor + 1) + c) % 10;
        sprintf(u.foglalasi_kod, "GRP-%d-%d", rand_resz, checksum);

        j->ulesek[talalt_sor][c] = u;
        j->hoterkep[talalt_sor][c]++;
        undoPush(verem, MUVELET_FOGLALAS, j_idx, talalt_sor, c, u, 0);

        printf("  -> Lefoglalva: %d%c | %s | Ar: %d Ft | Statusz: %s | Kod: %s\n",
               talalt_sor + 1, 'A' + c, u.nev, u.fizetett_ar,
               u.fiz_allapot == KIFIZETVE ? "KIFIZETVE" : "FIZETESRE_VAR", u.foglalasi_kod);
    }
    sulypontEsUzemanyagSzamitas(j);
}

// --- ADMINISZTRATORI MENU ---

// --- 6. MODUL: DINAMIKUS MEMORIAKEZELES (REALLOC - UJ JARAT FELVETELE) ---
void ujJaratHozzaadasa(Jarat **jaratok_ptr, int *jaratok_szama_ptr)
{
    // 1 elemmel novelt memoriaterulet foglalasa a Heap-en
    Jarat *uj_tomb = (Jarat*)realloc(*jaratok_ptr, ((*jaratok_szama_ptr) + 1) * sizeof(Jarat));
    if (uj_tomb == NULL)
    {
        printf("[KRITIKUS HIBA] Sikertelen memoriafoglalas (realloc)!\n");
        return;
    }
    *jaratok_ptr = uj_tomb;
    Jarat *uj = &((*jaratok_ptr)[*jaratok_szama_ptr]);

    beolvasString("Jaratszam (pl. W6-9999): ", uj->jaratszam, 10);
    beolvasString("Celallomas (szokoz nelkul): ", uj->celallomas, 30);
    beolvasString("Geptipus (szokoz nelkul): ", uj->gep_tipus, 20);
    uj->alap_ar = beolvasInt("Alapar (5000 - 200000 HUF): ", 5000, 200000);
    uj->tavolsag_km = beolvasFloat("Utvonal tavolsaga (100.0 - 15000.0 km): ", 100.0f, 15000.0f);
    int perc = beolvasInt("Hany perc mulva indul (10 - 10000)?: ", 10, 10000);

    uj->indulasi_ido = time(NULL) + (perc * 60);
    uj->allapot = TERVEZETT;
    uj->ures_tomeg = 42000.0f;
    uj->mtow = 50000.0f;
    uj->ures_cg_x = 4.5f;
    uj->fogyasztas_kg_km = 2.9f;

    uj->varolista.head = 0;
    uj->varolista.tail = 0;
    uj->varolista.db = 0;

    for (int r = 0; r < SOROK; r++)
    {
        for (int c = 0; c < OSZLOPOK; c++)
        {
            uj->ulesek[r][c].foglalt = 0;
            uj->hoterkep[r][c] = 0;
        }
    }

    (*jaratok_szama_ptr)++;
    printf("[OK] %s (%s) sikeresen hozzaadva a dinamikus memoriahoz! (Aktiv jaratok: %d db)\n",
           uj->jaratszam, uj->celallomas, *jaratok_szama_ptr);
}

// --- 7. MODUL: NO-SHOW KEZELES ES AUTOMATIKUS VAROLISTA BEHUZAS ---
void noShowKezeles(Jarat *j)
{
    printf("\n=== KAPUZARAS ES NO-SHOW ELLENORZES: %s (%s) ===\n", j->jaratszam, j->celallomas);
    int no_show_db = 0;

    for (int r = 0; r < SOROK; r++)
    {
        for (int c = 0; c < OSZLOPOK; c++)
        {
            if (j->ulesek[r][c].foglalt)
            {
                Utas *u = &j->ulesek[r][c];
                // 15% esellyel lekesi a gepet az utas, VAGY ha nem fizette ki a jegyet kapuzarasig
                int lekesi = (veletlen_szam(1, 100) <= 15);
                if (u->fiz_allapot == FIZETESRE_VAR || lekesi)
                {
                    printf("[NO-SHOW] %s (Ules: %d%c | Ok: %s) nem jelent meg a kapunal!\n",
                           u->nev, r + 1, 'A' + c,
                           u->fiz_allapot == FIZETESRE_VAR ? "Nem fizetett" : "Lekeste a beszallast");

                    u->foglalt = 0;
                    u->fiz_allapot = NEM_JELENT_MEG;
                    no_show_db++;

                    // Ha van varolistas a korkoros pufferben, azonnal megkapja az ulest
                    varolistaKiveszEsBeultet(j, r, c);
                }
            }
        }
    }

    if (no_show_db == 0)
    {
        printf("[OK] Minden utas rendben beszallt, nem volt No-Show!\n");
    }
    else
    {
        printf("[OSSZESITES] %d db ules szabadult fel No-Show miatt. Uj sulypont szamitasa...\n", no_show_db);
        sulypontEsUzemanyagSzamitas(j);
    }
}

// --- UJ FUNKCIOK: Lemondasi dij, Kod ellenorzes, Utaslista qsort ---

// Lemondasi dij szamitasa a hatralevo ido alapjan
int lemondasiDijSzamitas(const Jarat *j, int fizetett_ar)
{
    double hatralevo_ora = difftime(j->indulasi_ido, time(NULL)) / 3600.0;
    if (hatralevo_ora < 0) hatralevo_ora = 0;

    if (hatralevo_ora >= 48.0) return 0;                    // 48+ ora: ingyenes
    if (hatralevo_ora >= 24.0) return (int)(fizetett_ar * 0.25); // 24-48 ora: 25%
    if (hatralevo_ora >= 6.0)  return (int)(fizetett_ar * 0.50); // 6-24 ora: 50%
    if (hatralevo_ora >= 2.0)  return (int)(fizetett_ar * 0.75); // 2-6 ora: 75%
    return fizetett_ar;                                     // <2 ora: 100%
}

// Foglalasi kod ervenyessegenek ellenorzese (checksum)
int foglalasiKodErvenyes(const char *kod)
{
    // Elvart formatum: PN-xxx-d  vagy  GRP-xxx-d  vagy  WL-xxx-0
    if (kod == NULL || strlen(kod) < 7) return 0;

    int rand_resz = 0, checksum = 0;
    char prefix[8] = {0};

    if (sscanf(kod, "%7[^-]-%d-%d", prefix, &rand_resz, &checksum) != 3)
        return 0;

    // WL kodoknak nincs valodi checksumja (mindig 0)
    if (strcmp(prefix, "WL") == 0)
        return (checksum == 0 && rand_resz >= 100 && rand_resz <= 999);

    // PN es GRP kodok: a checksum a (rand_resz) utolso szamjegyehez kapcsolodik,
    // de az eredeti generalasnal (rand + sor + oszlop) % 10 volt.
    // Itt egyszeru, de hasznos ellenorzes: a szamjegy 0-9 kozott van es a formatum jo.
    if (strcmp(prefix, "PN") == 0 || strcmp(prefix, "GRP") == 0)
        return (checksum >= 0 && checksum <= 9 && rand_resz >= 100 && rand_resz <= 999);

    return 0;
}

void foglalasiKodEllenorzes(Jarat jaratok[], int jaratok_szama)
{
    char kod[20];
    beolvasString("Adja meg a foglalasi kodot: ", kod, 20);

    if (!foglalasiKodErvenyes(kod))
    {
        printf("[!] Ervenytelen kod formatum vagy hibas checksum!\n");
        return;
    }

    int talalat = 0;
    for (int k = 0; k < jaratok_szama; k++)
    {
        for (int r = 0; r < SOROK; r++)
        {
            for (int c = 0; c < OSZLOPOK; c++)
            {
                if (jaratok[k].ulesek[r][c].foglalt &&
                        strcmp(jaratok[k].ulesek[r][c].foglalasi_kod, kod) == 0)
                {
                    Utas *u = &jaratok[k].ulesek[r][c];
                    printf("\n[OK] Kod ervenyes es megtalalhato!\n");
                    printf("  Utas:    %s\n", u->nev);
                    printf("  Jarat:   %s (%s)\n", jaratok[k].jaratszam, jaratok[k].celallomas);
                    printf("  Ules:    %d%c\n", r + 1, 'A' + c);
                    printf("  Ar:      %d Ft\n", u->fizetett_ar);
                    printf("  Statusz: %s\n",
                           u->fiz_allapot == KIFIZETVE ? "KIFIZETVE" :
                           u->fiz_allapot == FIZETESRE_VAR ? "FIZETESRE_VAR" : "EGYEB");

                    if (u->fiz_allapot == FIZETESRE_VAR)
                    {
                        if (beolvasInt("\n  -> Szeretne most kifizetni a jegyet? (1 = Igen, 0 = Nem): ", 0, 1) == 1)
                        {
                            u->fiz_allapot = KIFIZETVE;
                            printf("  [SIKERES FIZETES] A jegy statusza mostantol: KIFIZETVE!\n");
                        }
                    }
                    talalat = 1;
                }
            }
        }
    }
    if (!talalat)
        printf("[!] A kod formatuma helyes, de nincs ilyen aktiv foglalas a rendszerben.\n");
}

// qsort comparator utasnev szerint
int hasonlitUtasNev(const void *a, const void *b)
{
    const Utas *ua = (const Utas *)a;
    const Utas *ub = (const Utas *)b;
    return strcmp(ua->nev, ub->nev);
}

void utaslistaRendezve(Jarat jaratok[], int jaratok_szama)
{
    int idx = beolvasInt("Melyik jarat utaslistajat szeretne latni?: ", 1, jaratok_szama);
    Jarat *j = &jaratok[idx - 1];

    // Ideiglenes tomb a foglalt utasoknak
    Utas lista[SOROK * OSZLOPOK];
    int db = 0;

    for (int r = 0; r < SOROK; r++)
        for (int c = 0; c < OSZLOPOK; c++)
            if (j->ulesek[r][c].foglalt)
                lista[db++] = j->ulesek[r][c];

    if (db == 0)
    {
        printf("Ezen a jaraton jelenleg nincs foglalt ules.\n");
        return;
    }

    qsort(lista, db, sizeof(Utas), hasonlitUtasNev);

    printf("\n=== UTASLISTA (ABC sorrend) - %s (%s) ===\n", j->jaratszam, j->celallomas);
    printf("%-20s | %-8s | %-6s | %-12s | %s\n", "Nev", "Ules", "Kor", "Ar", "Statusz");
    printf("---------------------+----------+--------+--------------+----------\n");

    for (int i = 0; i < db; i++)
    {
        // Megkeressuk az eredeti ulest a megjeleniteshez
        char ules_str[8] = "?";
        for (int r = 0; r < SOROK; r++)
            for (int c = 0; c < OSZLOPOK; c++)
                if (j->ulesek[r][c].foglalt &&
                        strcmp(j->ulesek[r][c].foglalasi_kod, lista[i].foglalasi_kod) == 0)
                {
                    sprintf(ules_str, "%d%c", r + 1, 'A' + c);
                    break;
                }

        const char *st = (lista[i].fiz_allapot == KIFIZETVE) ? "KIFIZETVE" :
                         (lista[i].fiz_allapot == FIZETESRE_VAR) ? "FIZ.VAR" : "EGYEB";
        printf("%-20s | %-8s | %4d   | %8d Ft | %s\n",
               lista[i].nev, ules_str, lista[i].eletkor, lista[i].fizetett_ar, st);
    }
    printf("Osszesen: %d fo\n", db);
}

// Lemondas foglalasi kod alapjan + dij
void foglalasLemondas(Jarat jaratok[], int jaratok_szama, UndoStack *verem)
{
    char kod[20];
    beolvasString("Adja meg a lemondando foglalasi kodot: ", kod, 20);

    if (!foglalasiKodErvenyes(kod))
    {
        printf("[!] Ervenytelen kod!\n");
        return;
    }

    for (int k = 0; k < jaratok_szama; k++)
    {
        for (int r = 0; r < SOROK; r++)
        {
            for (int c = 0; c < OSZLOPOK; c++)
            {
                if (jaratok[k].ulesek[r][c].foglalt &&
                        strcmp(jaratok[k].ulesek[r][c].foglalasi_kod, kod) == 0)
                {
                    Utas *u = &jaratok[k].ulesek[r][c];
                    int dij = (u->fiz_allapot == KIFIZETVE) ? lemondasiDijSzamitas(&jaratok[k], u->fizetett_ar) : 0;
                    int visszajaro = (u->fiz_allapot == KIFIZETVE) ? (u->fizetett_ar - dij) : 0;
                    double hatralevo = difftime(jaratok[k].indulasi_ido, time(NULL)) / 3600.0;

                    printf("\nFoglalas talalat: %s | %s | %d%c | %d Ft | Statusz: %s\n",
                           u->nev, jaratok[k].jaratszam, r + 1, 'A' + c, u->fizetett_ar,
                           u->fiz_allapot == KIFIZETVE ? "KIFIZETVE" : "FIZETESRE_VAR");
                    printf("Hatralevo ido az indulasig: %.1f ora\n", hatralevo);
                    printf("Lemondasi dij: %d Ft (visszajaro: %d Ft)\n", dij, visszajaro);

                    int megerosit = beolvasInt("Biztosan lemondja? (1 = Igen, 0 = Nem): ", 0, 1);
                    if (!megerosit) return;

                    Utas regi = *u;
                    u->foglalt = 0;
                    u->fiz_allapot = VISSZATERITVE;

                    int behuzva = varolistaKiveszEsBeultet(&jaratok[k], r, c);
                    undoPush(verem, MUVELET_TORLES, k, r, c, regi, behuzva);

                    printf("[OK] Foglalas lemondva. Lemondasi dij: %d Ft.\n", dij);
                    sulypontEsUzemanyagSzamitas(&jaratok[k]);
                    return;
                }
            }
        }
    }
    printf("Nem talalhato ilyen aktiv foglalas.\n");
}

// --- UJ MODUL: REPULOGEP MUSZAKI SPECIFIKACIOK (HANGAR ADATBAZIS) ---
typedef struct
{
    char tipus[20];
    char hajtomu[35];
    float toloero_kn;         // Egy hajtomu toloereje [kN]
    float fesztav_m;          // Szarnyfesztav [m]
    float hossz_m;            //esz-hossz [m]
    int utazosebesseg_kmh;    // Cruise speed [km/h]
    int max_magassag_m;       // Service ceiling [m]
    int max_hatotav_km;       // Max range [km]
} GepSpecifikacio;

void gepSpecifikacioMegtekintese(Jarat jaratok[], int jaratok_szama)
{
    const GepSpecifikacio katalogus[] = {
        {"Airbus A321neo",  "2x CFM LEAP-1A",            143.0f, 35.8f, 44.5f, 840, 11900, 7400},
        {"Boeing 737-800",  "2x CFM56-7B27",             121.4f, 35.8f, 39.5f, 842, 12500, 5436},
        {"Airbus A320",     "2x IAE V2500-A5",           118.0f, 34.1f, 37.6f, 828, 11900, 6150},
        {"Boeing 787-8",    "2x GEnx-1B (Dreamliner)",   280.0f, 60.1f, 56.7f, 903, 13100, 13530},
        {"Airbus A220-300", "2x Pratt & Whitney PW1500G",108.5f, 35.1f, 38.7f, 829, 12500, 6297}
    };
    const int katalogus_meret = 5;

    int idx = beolvasInt("\nMelyik jarat repulogep-specifikaciojat szeretne megtekinteni?: ", 1, jaratok_szama);
    Jarat *j = &jaratok[idx - 1];

    const GepSpecifikacio *spec = NULL;
    for (int i = 0; i < katalogus_meret; i++)
    {
        if (strcmp(j->gep_tipus, katalogus[i].tipus) == 0)
        {
            spec = &katalogus[i];
            break;
        }
    }

    printf("\n+==================================================================+\n");
    printf("|            MERNOKI ADATLAP ES GEPKARBANTARTASI NAPLO             |\n");
    printf("+==================================================================+\n");
    printf("| Jarat: %-10s | Celallomas: %-15s | Statusz: %-5s |\n",
           j->jaratszam, j->celallomas, allapotSzoveg(j->allapot));
    printf("+------------------------------------------------------------------+\n");
    printf("| Geptipus:               %-40s |\n", j->gep_tipus);

    if (spec != NULL)
    {
        printf("| Hajtomuvek:             %-40s |\n", spec->hajtomu);
        printf("| Hajtomu toloero:        2 x %.1f kN (Osszesen: %.1f kN)%-8s |\n",
               spec->toloero_kn, spec->toloero_kn * 2.0f, "");
        printf("| Geometria:              Fesztav: %.1f m | Hossz: %.1f m%-9s |\n",
               spec->fesztav_m, spec->hossz_m, "");
        printf("| Utazosebesseg / Csucs:  %d km/h | Max magassag: %d m%-8s |\n",
               spec->utazosebesseg_kmh, spec->max_magassag_m, "");
        printf("| Gyari max hatotav:      %d km (Aktualis ut: %.0f km)%-11s |\n",
               spec->max_hatotav_km, j->tavolsag_km, "");
    }
    else
    {
        printf("| [INFO] Egyedi (Admin altal felvett) geptipus, nincs gyari adat!  |\n");
    }

    printf("+------------------------------------------------------------------+\n");
    printf("| Ures szerkezeti tomeg:  %8.1f kg                              |\n", j->ures_tomeg);
    printf("| Max felszallotomeg:     %8.1f kg (MTOW)                       |\n", j->mtow);
    printf("| Fajlagos fogyasztas:    %8.2f kg/km                           |\n", j->fogyasztas_kg_km);
    printf("+==================================================================+\n");
}

void automatikusKiegyensulyozas(Jarat *j);
void repulesSzimulator(Jarat *j);

void adminMenu(Jarat **jaratok_ptr, int *jaratok_szama_ptr, UndoStack *verem)
{
    Jarat *jaratok = *jaratok_ptr;
    char jelszo[20];
    beolvasString("Admin jelszo (1234): ", jelszo, 20);

    if (strcmp(jelszo, "1234") != 0)
    {
        printf("Hibas jelszo!\n");
        return;
    }

    printf("\n--- ADMINISZTRATORI PANEL ---\n");
    printf("1. Beveteli, kihasznaltsagi es Hoterkep statisztika\n");
    printf("2. Foglalas torlese (+ Automatikus Varolista behuzas)\n");
    printf("3. Veletlenszeru idojaras/eszemeny szimulacio\n");
    printf("4. Beszallasi sorrend (Boarding) szimulacio\n");
    printf("5. Automatikus Sulypont-kiegyensulyozas (Auto-Trim)\n");
    printf("6. Repulesi Fazis Szimulator inditasa (Flight Deck)\n");
    printf("7. Uj jarat dinamikus hozzaadasa (realloc)\n");
    printf("8. Kapuzaras es No-Show ellenorzes (+ Varolista behuzas)\n");
    printf("9. Utaslista ABC sorrendben (qsort)\n");

    int val = beolvasInt("Valasztas (1-9): ", 1, 9);

    if (val == 1)
    {
        for (int k = 0; k < *jaratok_szama_ptr; k++)
        {
            int foglalt_db = 0, bevetel = 0;
            int max_foglalas = 0, nepszeru_r = 0, nepszeru_c = 0;
            for (int r = 0; r < SOROK; r++)
            {
                for (int c = 0; c < OSZLOPOK; c++)
                {
                    if (jaratok[k].ulesek[r][c].foglalt)
                    {
                        foglalt_db++;
                        bevetel += jaratok[k].ulesek[r][c].fizetett_ar;
                    }
                    if (jaratok[k].hoterkep[r][c] > max_foglalas)
                    {
                        max_foglalas = jaratok[k].hoterkep[r][c];
                        nepszeru_r = r;
                        nepszeru_c = c;
                    }
                }
            }
            float kihasznaltsag = (foglalt_db / (float)(SOROK * OSZLOPOK)) * 100.0f;
            printf("Jarat %s: Foglalt %d/%d (%.1f%%) | Varolista: %d fo | Bevetel: %d Ft",
                   jaratok[k].jaratszam, foglalt_db, SOROK * OSZLOPOK, kihasznaltsag, jaratok[k].varolista.db, bevetel);
            if (max_foglalas > 0)
            {
                printf(" | Legnepszerubb ules: %d%c (%dx)", nepszeru_r + 1, 'A' + nepszeru_c, max_foglalas);
            }
            printf("\n");
        }
    }
    else if (val == 2)
    {
        char kod[20];
        beolvasString("Adja meg a torlendo foglalasi kodot: ", kod, 20);
        int talalat = 0;
        for (int k = 0; k < *jaratok_szama_ptr; k++)
        {
            for (int r = 0; r < SOROK; r++)
            {
                for (int c = 0; c < OSZLOPOK; c++)
                {
                    if (jaratok[k].ulesek[r][c].foglalt && strcmp(jaratok[k].ulesek[r][c].foglalasi_kod, kod) == 0)
                    {
                        Utas regi = jaratok[k].ulesek[r][c];

                        jaratok[k].ulesek[r][c].foglalt = 0;
                        printf("A(z) %s kodu foglalas (%s) torolve!\n", kod, regi.nev);

// Ha van valaki a varolistan, automatikusan megkapja a helyet a konkret ules araval!
                        int behuzva = varolistaKiveszEsBeultet(&jaratok[k], r, c);
                        undoPush(verem, MUVELET_TORLES, k, r, c, regi, behuzva);

                        sulypontEsUzemanyagSzamitas(&jaratok[k]);
                        talalat = 1;
                    }
                }
            }
        }
        if (!talalat) printf("Nem talalhato ilyen foglalasi kod!\n");
    }
    else if (val == 3)
    {
        int j_idx = veletlen_szam(0, *jaratok_szama_ptr - 1);
        int esemeny = veletlen_szam(1, 2);
        if (esemeny == 1)
        {
            int novekedes_szazalek = veletlen_szam(8, 15); // +8..15% extra kerozinigeny
            jaratok[j_idx].allapot = KESIK;
            jaratok[j_idx].indulasi_ido += 30 * 60;
            jaratok[j_idx].fogyasztas_kg_km *= (1.0f + novekedes_szazalek / 100.0f);

            printf("[ESEMENY] Heves turbulencia miatt a(z) %s jarat 30 percet KESIK!\n", jaratok[j_idx].jaratszam);
            printf("[FIZIKAI HATAS] A fajlagos fogyasztas +%d%%-kal nott (uj ertek: %.2f kg/km)!\n",
                   novekedes_szazalek, jaratok[j_idx].fogyasztas_kg_km);
            sulypontEsUzemanyagSzamitas(&jaratok[j_idx]);
        }
        else
        {
            jaratok[j_idx].allapot = ELMARADT;
            printf("[ESEMENY] Muszaki hiba miatt a(z) %s jarat ELMARADT!\n", jaratok[j_idx].jaratszam);
        }
    }
    else if (val == 4)
    {
        int idx = beolvasInt("Melyik jarat beszallasat inditja el?: ", 1, *jaratok_szama_ptr);
        Jarat *j = &jaratok[idx - 1];
        j->allapot = BESZALLAS;

        printf("\n=== BESZALLASI SORREND (BOARDING): %s ===\n", j->jaratszam);
        printf("[1. ZONA - PREMIUM / FIRST CLASS (1-2. sor)]:\n");
        for (int r = 0; r < 2; r++)
            for (int c = 0; c < OSZLOPOK; c++)
                if (j->ulesek[r][c].foglalt) printf("  -> %s (Ules: %d%c)\n", j->ulesek[r][c].nev, r + 1, 'A' + c);

        printf("[2. ZONA - HATSO SOROK (7-10. sor)]:\n");
        for (int r = SOROK - 1; r >= 6; r--)
            for (int c = 0; c < OSZLOPOK; c++)
                if (j->ulesek[r][c].foglalt) printf("  -> %s (Ules: %d%c)\n", j->ulesek[r][c].nev, r + 1, 'A' + c);

        printf("[3. ZONA - KOZEPSO SOROK (3-6. sor)]:\n");
        for (int r = 5; r >= 2; r--)
            for (int c = 0; c < OSZLOPOK; c++)
                if (j->ulesek[r][c].foglalt) printf("  -> %s (Ules: %d%c)\n", j->ulesek[r][c].nev, r + 1, 'A' + c);
        printf("=============================================\n");
    }
    else if (val == 5)
    {
        int idx = beolvasInt("Melyik jarat sulypontjat optimalizaljuk?: ", 1, *jaratok_szama_ptr);
        automatikusKiegyensulyozas(&jaratok[idx - 1]);
    }
    else if (val == 6)
    {
        int idx = beolvasInt("Melyik jaratot inditjuk utnak?: ", 1, *jaratok_szama_ptr);
        repulesSzimulator(&jaratok[idx - 1]);
    }
    else if (val == 7)
    {
        ujJaratHozzaadasa(jaratok_ptr, jaratok_szama_ptr);
    }
    else if (val == 8)
    {
        int idx = beolvasInt("Melyik jaratnal zarjuk a kaput (No-Show)?: ", 1, *jaratok_szama_ptr);
        noShowKezeles(&jaratok[idx - 1]);
    }
    else if (val == 9)
    {
        utaslistaRendezve(jaratok, *jaratok_szama_ptr);
    }
}

// --- 0. UJ MODUL: ULESCSERELO (SEAT SWAP) KORHATAR ES SULYPONT VEDELEMMEL ---
void ulesCsere(Jarat jaratok[], int jaratok_szama)
{
    int idx = beolvasInt("\nMelyik jaraton szeretne ulest cserelni?: ", 1, jaratok_szama);
    Jarat *j = &jaratok[idx - 1];

    if (j->allapot == ELMARADT || j->allapot == LEVEGOBEN)
    {
        printf("Hiba: Ezen a jaraton mar nem lehet ulest modositani!\n");
        return;
    }

    terkepKirajzolasa(j);

    // 1. Kiindulo ules bekerese (kotelezoen foglalt)
    int r1 = beolvasInt("1. ules sora (aki cserelni szeretne, 1-10): ", 1, SOROK) - 1;
    char oszlop1[5];
    beolvasString("1. ules oszlopa (A-D): ", oszlop1, 5);
    int c1 = toupper((unsigned char)oszlop1[0]) - 'A';
    if (c1 < 0 || c1 >= OSZLOPOK || !j->ulesek[r1][c1].foglalt)
    {
        printf("[!] Hiba: Az 1. ules ervenytelen vagy nem ul ott senki!\n");
        return;
    }

    // 2. Celules bekerese (lehet szabad VAGY egy masik utas altal foglalt is!)
    int r2 = beolvasInt("2. (cel) ules sora (1-10): ", 1, SOROK) - 1;
    char oszlop2[5];
    beolvasString("2. (cel) ules oszlopa (A-D): ", oszlop2, 5);
    int c2 = toupper((unsigned char)oszlop2[0]) - 'A';
    if (c2 < 0 || c2 >= OSZLOPOK || (r1 == r2 && c1 == c2))
    {
        printf("[!] Hiba: Ervenytelen vagy azonos celules!\n");
        return;
    }

    Utas u1 = j->ulesek[r1][c1];
    Utas u2 = j->ulesek[r2][c2];

    // 3. Exit Row (5. sor, index: 4) 18+ korhatar ellenorzese mindket iranyban
    if ((r2 == 4 && u1.eletkor < 18) || (u2.foglalt && r1 == 4 && u2.eletkor < 18))
    {
        printf("[!] BIZTONSAGI HIBA: A veszkijarati (5.) sorba nem ulhet 18 ev alatti utas!\n");
        return;
    }

    // 4. Ideiglenesen vegrehajtjuk a cseret, hogy leellenorizzuk a sulypont-valtozast!
    float regi_cg_x, regi_cg_y, uj_cg_x, uj_cg_y;
    kiszamolFizika(j, NULL, NULL, &regi_cg_x, &regi_cg_y, NULL);

    j->ulesek[r1][c1] = u2;
    j->ulesek[r2][c2] = u1;

    kiszamolFizika(j, NULL, NULL, &uj_cg_x, &uj_cg_y, NULL);

    printf("\n--- SULYPONT ELORJELZES A CSERE UTAN ---\n");
    printf("X_CG valtozas: %.3f m -> %.3f m | Y_CG valtozas: %.3f m -> %.3f m\n",
           regi_cg_x, uj_cg_x, regi_cg_y, uj_cg_y);

    // Ha a csere kibillentene a gepet a megengedett tartomanybol, figyelmeztetunk!
    if (uj_cg_x < 4.40f || uj_cg_x > 4.60f || uj_cg_y < -0.005f || uj_cg_y > 0.005f)
    {
        printf("[!] FIGYELMEZTETES: Ez az ulescsere kibillenti a gepet az idealis sulypontbol!\n");
        if (beolvasInt("Ennek ellenere jovahagyja a cseret? (1 = Igen, 0 = Megsem): ", 0, 1) == 0)
        {
            // Visszallitjuk az eredeti allapotot
            j->ulesek[r1][c1] = u1;
            j->ulesek[r2][c2] = u2;
            printf("[MEGUSZVA] Ulescsere visszavonva, az eredeti ulesrend megmaradt.\n");
            return;
        }
    }

    j->hoterkep[r2][c2]++;
    if (u2.foglalt)
    {
        printf("[SIKERES CSERE] %s (%d%c) <-> %s (%d%c) helyet csereltek!\n",
               u1.nev, r1 + 1, 'A' + c1, u2.nev, r2 + 1, 'A' + c2);
    }
    else
    {
        printf("[SIKERES ATULES] %s atult: %d%c -> %d%c\n",
               u1.nev, r1 + 1, 'A' + c1, r2 + 1, 'A' + c2);
    }
    sulypontEsUzemanyagSzamitas(j);
}

// --- 1. MODUL: AUTOMATIKUS SULYPONT-KIEGYENSULYOZO (AUTO-TRIM) ---
void automatikusKiegyensulyozas(Jarat *j)
{
    float y_koord[OSZLOPOK] = {-1.5f, -0.5f, 0.5f, 1.5f};
    float ossz_tomeg, cg_y;
    kiszamolFizika(j, NULL, &ossz_tomeg, NULL, &cg_y, NULL);
    float nyomatek_y = cg_y * ossz_tomeg;

    printf("\n--- [AUTO-TRIM: SULYPONT OPTIMALIZALAS] ---\n");
    printf("Jelenlegi keresztiranyu sulypont (Y_CG): %.4f m\n", cg_y);

    if (cg_y >= -0.005f && cg_y <= 0.005f)
    {
        printf("[OK] A gep keresztiranyu egyensulya tokeletes, nincs szukseg atultetesre!\n");
        return;
    }

    // Megkeressuk a legjobb atultetest (minimalizaljuk az uj |nyomatek_y| erteket)
    int forras_r = -1, forras_c = -1, cel_r = -1, cel_c = -1;
    float legjobb_abs_nyomatek = (nyomatek_y < 0) ? -nyomatek_y : nyomatek_y;

    for (int r = 0; r < SOROK; r++)
    {
        for (int c1 = 0; c1 < OSZLOPOK; c1++)
        {
            if (j->ulesek[r][c1].foglalt)
            {
                float m = j->ulesek[r][c1].utas_tomeg + j->ulesek[r][c1].poggyasz_tomeg;
                // Megprobaljuk ugyanabban a sorban (hogy az X_CG ne romoljon el!) atultetni egy ures helyre
                for (int c2 = 0; c2 < OSZLOPOK; c2++)
                {
                    if (!j->ulesek[r][c2].foglalt)
                    {
                        float uj_nyomatek_y = nyomatek_y - (m * y_koord[c1]) + (m * y_koord[c2]);
                        float abs_uj = (uj_nyomatek_y < 0) ? -uj_nyomatek_y : uj_nyomatek_y;
                        if (abs_uj < legjobb_abs_nyomatek)
                        {
                            legjobb_abs_nyomatek = abs_uj;
                            forras_r = r;
                            forras_c = c1;
                            cel_r = r;
                            cel_c = c2;
                        }
                    }
                }
            }
        }
    }

    if (forras_r != -1)
    {
        Utas mozgo = j->ulesek[forras_r][forras_c];
        j->ulesek[cel_r][cel_c] = mozgo;
        j->ulesek[forras_r][forras_c].foglalt = 0;
        printf("[AUTO-TRIM SIKERES] %s (%.1f kg) atultetve: %d%c -> %d%c\n",
               mozgo.nev, mozgo.utas_tomeg + mozgo.poggyasz_tomeg,
               forras_r + 1, 'A' + forras_c, cel_r + 1, 'A' + cel_c);
        sulypontEsUzemanyagSzamitas(j);
    }
    else
    {
        printf("[!] Nem talalhato olyan szabad ules, amivel javithato lenne az egyensuly!\n");
    }
}

// --- 2. MODUL: QSORT() RENDEZO FUGGVENYEK ES KERESO ---
int szabadHelyekSzama(const Jarat *j)
{
    int szabad = 0;
    for (int r = 0; r < SOROK; r++)
        for (int c = 0; c < OSZLOPOK; c++)
            if (!j->ulesek[r][c].foglalt) szabad++;
    return szabad;
}

int hasonlitAr(const void *a, const void *b)
{
    return ((const Jarat*)a)->alap_ar - ((const Jarat*)b)->alap_ar;
}

int hasonlitIdo(const void *a, const void *b)
{
    double diff = difftime(((const Jarat*)a)->indulasi_ido, ((const Jarat*)b)->indulasi_ido);
    return (diff > 0) - (diff < 0);
}

int hasonlitSzabadHely(const void *a, const void *b)
{
    // Csokkeno sorrend (legtobb szabad hely elol)
    return szabadHelyekSzama((const Jarat*)b) - szabadHelyekSzama((const Jarat*)a);
}

void jaratokRendezeseEsSzurese(Jarat jaratok[], int jaratok_szama)
{
    Jarat *masolat = (Jarat*)malloc(sizeof(Jarat) * jaratok_szama);
    if (masolat == NULL) return;
    memcpy(masolat, jaratok, sizeof(Jarat) * jaratok_szama);

    printf("\n--- Jaratok Rendezese es Szurese ---\n");
    printf("1. Rendezes: Legolcsobb alapar elol (qsort)\n");
    printf("2. Rendezes: Legkorabbi indulas elol (qsort)\n");
    printf("3. Rendezes: Legtobb szabad ules elol (qsort)\n");
    printf("4. Szures: Maximum arhatar alapjan\n");

    int mod = beolvasInt("Valasztas (1-4): ", 1, 4);
    int max_ar = 999999;

    if (mod == 1) qsort(masolat, jaratok_szama, sizeof(Jarat), hasonlitAr);
    else if (mod == 2) qsort(masolat, jaratok_szama, sizeof(Jarat), hasonlitIdo);
    else if (mod == 3) qsort(masolat, jaratok_szama, sizeof(Jarat), hasonlitSzabadHely);
    else if (mod == 4)
    {
        max_ar = beolvasInt("Adja meg a maximalis alaparat (1000 - 500000 HUF): ", 1000, 500000);
    }

    printf("\n--- RENDEZETT / SZURT EREDMENY ---\n");
    for (int i = 0; i < jaratok_szama; i++)
    {
        if (masolat[i].alap_ar <= max_ar)
        {
            struct tm *ido = localtime(&masolat[i].indulasi_ido);
            printf("%-8s | %-15s | Indul: %02d:%02d | Ar: %5d Ft | Szabad: %2d db\n",
                   masolat[i].jaratszam, masolat[i].celallomas, ido->tm_hour, ido->tm_min,
                   masolat[i].alap_ar, szabadHelyekSzama(&masolat[i]));
        }
    }
    free(masolat);
}

// --- 3. MODUL: REPULESI FAZIS SZIMULATOR (FLIGHT DECK) ---
void repulesSzimulator(Jarat *j)
{
    const char *fazisok[] =
    {
        "1. BESZALLAS (Boarding)",
        "2. GURULAS (Taxi - Biztonsagi ovek bekapcsolva)",
        "3. FELSZALLAS (Take-off - MTOW es CG ellenorzes)",
        "4. EMELKEDES (Climb)",
        "5. UTAZOMAGASSAG (Cruise - 11 000 m, 850 km/h)",
        "6. SULLYEDES (Descent - Biztonsagi ovek bekapcsolva)",
        "7. LESZALLAS (Landing - Jarat lezarva)"
    };

    printf("\n=== REPULESI SZIMULATOR INDITASA: %s (%s) ===\n", j->jaratszam, j->celallomas);

    // Felszallas elotti fizikai biztonsagi ellenorzes
    float ossz_tomeg;
    kiszamolFizika(j, NULL, &ossz_tomeg, NULL, NULL, NULL);

    if (ossz_tomeg > j->mtow)
    {
        printf("[!] FELSZALLAS MEGTAGADVA! A gep tomege (%.1f kg) meghaladja az MTOW hatart (%.1f kg)!\n", ossz_tomeg, j->mtow);
        return;
    }

    j->allapot = LEVEGOBEN;
    for (int f = 0; f < 7; f++)
    {
        printf("\n>>> FAZIS: %s\n", fazisok[f]);
        if (f == 4)
        {
            // 30% esellyel rendkivuli esemeny tortenik utazomagassagon
            if (veletlen_szam(1, 100) <= 30)
            {
                const char *kitero_repterek[] = {"Becs (VIE)", "Munchen (MUC)", "Zagrab (ZAG)"};
                const char *okok[] = {" heves jegeso es turbulencia", " 2-es hajtomu olajnyomas-ingadozas", " utasrosszullet (orvosi veszhelyzet)"};
                int r_idx = veletlen_szam(0, 2);

                printf("\n    [!!! MAYDAY / PAN-PAN VESZHELYZET !!!]\n");
                printf("    Ok:%s! A kapitany megszakitja az utat!\n", okok[r_idx]);
                printf("    Atiranyitas (Diversion): %s -> %s\n", j->celallomas, kitero_repterek[r_idx]);

                strcpy(j->celallomas, kitero_repterek[r_idx]);
                j->tavolsag_km *= 0.65f; // Rovidebb ut a kenyszerleszallas miatt
                printf("    Nyomjon ENTER-t a veszhelyzeti sullyedes megkezdesehez...");
                getchar();
                printf("\n[KENYSZERLESZALLAS SIKERES] A(z) %s jarat biztonsagosan landolt itt: %s!\n", j->jaratszam, j->celallomas);
                return;
            }
            else
            {
                printf("    [INFO] A gep elerte a 11.0 km-es utazomagassagot. Minden rendszer nominalis.\n");
            }
        }
        printf("    Nyomjon ENTER-t a kovetkezo fazishoz...");
        getchar();
    }
    printf("\n[SIKERES LANDOLAS] A(z) %s jarat megerkezett ide: %s!\n", j->jaratszam, j->celallomas);
}

int main()
{
    int jaratok_szama = 5;
    UndoStack undo_verem = { .teteje = -1 };
    srand((unsigned int)time(NULL));
    Jarat *jaratok = (Jarat*)malloc(jaratok_szama * sizeof(Jarat));
    if (jaratok == NULL)
    {
        printf("Memoriafoglalasi hiba!\n");
        return 1;
    }
    jaratokInicializalasa(jaratok, jaratok_szama);

    char valasztas;

    while (1)
    {
        printf("\n==================== REPTERI INDULASI TABLA (V2.0) ====================\n");
        for (int i = 0; i < jaratok_szama; i++)
        {
            struct tm *ido_info = localtime(&jaratok[i].indulasi_ido);
            printf("%d. %-8s | %-15s | %-14s | Indul: %02d:%02d | %5d Ft | [%s]\n",
                   i + 1, jaratok[i].jaratszam, jaratok[i].celallomas, jaratok[i].gep_tipus,
                   ido_info->tm_hour, ido_info->tm_min, jaratok[i].alap_ar, allapotSzoveg(jaratok[i].allapot));
        }
        printf("=======================================================================\n");
        printf("1. Ulesterkep, Hoterkep es Mernoki Telemetria\n");
        printf("2. Egyeni Jegyfoglalas / Varolistara iratkozas\n");
        printf("3. Utas keresese nev alapjan\n");
        printf("4. Automatikus Csoportos Ultetes (2-4 fo)\n");
        printf("5. Jaratok rendezese es szurese (qsort)\n");
        printf("6. Foglalasi kod ellenorzese\n");
        printf("7. Foglalas lemondasa (dijjal)\n");
        printf("8. Ulescserelo / Seat Swap (Sulypont-ellenorzessel)\n");
        printf("9. Repulogep muszaki specifikaciok (Tipus szerinti adatlap)\n");
        printf("U. Utolso muvelet visszavonasa (Undo Stack)\n");
        printf("A. Adminisztratori mod (Jelszo: 1234)\n");
        printf("X. Kilepes\n");
        printf("Valasztas: ");

        if (scanf(" %c", &valasztas) != 1)
        {
            pufferUritese();
            continue;
        }
        pufferUritese();
        valasztas = (char)toupper((unsigned char)valasztas);

        if (valasztas == 'X')
        {
            break;
        }
        else if (valasztas == '1')
        {
            int idx = beolvasInt("Melyik jarat terkepet szeretne latni?: ", 1, jaratok_szama);
            terkepKirajzolasa(&jaratok[idx - 1]);
            sulypontEsUzemanyagSzamitas(&jaratok[idx - 1]);
        }
        else if (valasztas == '2')
        {
            jegyFoglalas(jaratok, jaratok_szama, &undo_verem);
        }
        else if (valasztas == '3')
        {
            char keresett_nev[50];
            beolvasString("Adja meg a keresett utas nevet: ", keresett_nev, 50);
            int talalat = 0;
            for (int k = 0; k < jaratok_szama; k++)
            {
                for (int r = 0; r < SOROK; r++)
                {
                    for (int c = 0; c < OSZLOPOK; c++)
                    {
                        if (jaratok[k].ulesek[r][c].foglalt && strcmp(jaratok[k].ulesek[r][c].nev, keresett_nev) == 0)
                        {
                            printf("-> Talalat! Jarat: %s (%s), Ules: %d%c, Kod: %s\n",
                                   jaratok[k].jaratszam, jaratok[k].celallomas, r + 1, 'A' + c, jaratok[k].ulesek[r][c].foglalasi_kod);
                            talalat = 1;
                        }
                    }
                }
            }
            if (!talalat) printf("Nincs ilyen nevu utas a rendszerben.\n");
        }
        else if (valasztas == '4')
        {
            csoportosFoglalas(jaratok, jaratok_szama, &undo_verem);
        }
        else if (valasztas == '5')
        {
            jaratokRendezeseEsSzurese(jaratok, jaratok_szama);
        }
        else if (valasztas == '6')
        {
            foglalasiKodEllenorzes(jaratok, jaratok_szama);
        }
        else if (valasztas == '7')
        {
            foglalasLemondas(jaratok, jaratok_szama, &undo_verem);
        }
        else if (valasztas == '8')
        {
            ulesCsere(jaratok, jaratok_szama);
        }
        else if (valasztas == '9')
        {
            gepSpecifikacioMegtekintese(jaratok, jaratok_szama);
        }
        else if (valasztas == 'U')
        {
            utolsoMuveletVisszavonasa(jaratok, &undo_verem);
        }
        else if (valasztas == 'A')
        {
            adminMenu(&jaratok, &jaratok_szama, &undo_verem);
        }
        else
        {
            printf("Ervenytelen opcio!\n");
        }
    }
    free(jaratok);
    printf("Kilepes... Jo utat kivanunk!\n");
    return 0;
}
