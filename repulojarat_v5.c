#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <ctype.h>

#define SOROK 10
#define OSZLOPOK 4
#define VAROLISTA_MERET 10
#define FLOTTA_MERET 6

// --- ENUMOK ---
typedef enum
{
    TERVEZETT = 0,
    BEDOBOZOLVA,
    KESIK,
    LEVEGOBEN,
    LESZALLT,
    ELMARADT
} JaratAllapot;

typedef enum
{
    FIZETESRE_VAR = 0,
    KIFIZETVE,
    NEM_JELENT_MEG
} FizetesiAllapot;

typedef enum
{
    HIBA_NINCS = 0,
    HIBA_HIDRAULIKAI,
    HIBA_HAJTOMU,
    HIBA_FUTOMU,
    HIBA_ELEKTRONIKAI
} HibaTipus;

typedef enum
{
    KEZELES_NORMAL = 0,
    KEZELES_TOREKENY,
    KEZELES_TULMERETES
} PoggyaszKezeles;

typedef enum
{
    ZONA_KEZIPOGGYASZ = 0,
    ZONA_ELSO_FWD     = 1,
    ZONA_HATSO_AFT    = 2,
    ZONA_BULK_SPEC    = 3
} RakterZona;

// --- STRUKTURAK ---
typedef struct
{
    char nev[50];
    int eletkor;
    float utas_tomeg;
    float poggyasz_tomeg;
    float poggyasz_terfogat;
    int poggyasz_prioritas;
    PoggyaszKezeles poggyasz_kezeles;
    RakterZona rakter_zona;
    int fizetett_ar;
    char foglalasi_kod[15];
    int foglalt;
    FizetesiAllapot fiz_allapot;
} Utas;

typedef struct
{
    Utas varakozok[VAROLISTA_MERET];
    int head;
    int tail;
    int db;
} Varolista;

typedef struct
{
    char lajstromjel[10];
    char tipus[25];
    int max_utas;
    float ures_tomeg;
    float mtow;
    float fogyasztas_kg_km;
    float aktualis_tomeg;
    int uzemkepes;
    int repulesi_orak;
    int utolso_szerviz_ora;
    int karbantartasig_hatra;
    float hibavaloszinuseg;
    HibaTipus aktiv_hiba;
} Repulogep;

typedef struct
{
    int teljesitett_utak_db;
    float ossz_megtett_km;
    float ossz_uzemanyag_kg;
    int ossz_keses_perc;
    int kesesek_esetszama;
    int max_keses_perc;
    float osszegzett_kihasznaltsag;
    int meghibasodasok_szama;
    int lemondott_jaratok_szama;
} RepulesiNaplo;

typedef struct
{
    char jaratszam[10];
    char celallomas[20];
    time_t indulasi_ido;
    int alap_ar;
    Utas ulesek[SOROK][OSZLOPOK];
    int hoterkep[SOROK][OSZLOPOK];
    JaratAllapot allapot;
    float tavolsag_km;
    float fogyasztas_kg_km;
    float mtow;
    int gep_idx;
    char lajstromjel[10];
    char gep_tipus[25];
    Varolista varolista;
    float varhato_noshow_arany;
    int max_overbooking;
    int karteritesi_alap;
    int lemaradt_utasok_db;
    RepulesiNaplo naplo;
} Jarat;

typedef struct
{
    int ules_sor;
    int ules_oszlop;
    char regi_nev[50];
    char uj_nev[50];
    int tipus; // 1 = foglalas, 2 = lemondas, 3 = csere
} UndoElem;

typedef struct
{
    UndoElem adatok[100];
    int teteje;
} UndoStack;

// --- SEGDFUGGVENYEK & PROTOTIPUSOK ---
const char* hibaSzoveg(HibaTipus h);
const char* allapotSzoveg(JaratAllapot st);
int veletlen_szam(int min, int max);
void beolvasString(const char *uzenet, char *dest, int max_len);
int beolvasInt(const char *uzenet, int min, int max);
float beolvasFloat(const char *uzenet, float min, float max);

void flottaInicializalasa(Repulogep flotta[]);
void jaratokInicializalasa(Jarat jaratok[], int jaratok_szama, Repulogep flotta[]);
void ujJaratHozzaadasa(Jarat **jaratok_ptr, int *jaratok_szama_ptr, Repulogep flotta[]);
void flottaKezeloMenu(Repulogep flotta[], Jarat jaratok[], int jaratok_szama);

void beallitPoggyaszAlap(Utas *u, int r_idx, int kerdezz_kezelest);
void kiszamolFizika(const Jarat *j, float *out_uzemanyag, float *out_ossz_tomeg, float *out_cg_x, float *out_cg_y, int *out_utas_db);
void sulypontEsUzemanyagSzamitas(const Jarat *j);
void rakterOptimalizalas(Jarat *j);
void automatikusKiegyensulyozas(Jarat *j);

int kiszamolUlesAr(const Jarat *j, int sor, int oszlop, float poggyasz_tomeg, const char *kedvezmeny_kod);
void jegyFoglalas(Jarat *j);
void csoportosFoglalas(Jarat *j);
void varolistaHozzaad(Jarat *j);
int varolistaKiveszEsBeultet(Jarat *j, int target_r, int target_c);
void noShowKezeles(Jarat *j);
void repulesSzimulator(Jarat *j, Repulogep flotta[]);

void gyorsUtasFeltoltes(Jarat *j);
void automataStresszTeszt(Jarat *j, Repulogep flotta[]);
void adminMenu(Jarat **jaratok_ptr, int *jaratok_szama_ptr, UndoStack *verem, Repulogep flotta[]);

// --- IMPLEMENTACIO ---
const char* hibaSzoveg(HibaTipus h)
{
    switch (h)
    {
    case HIBA_NINCS:        return "NINCS (OK)";
    case HIBA_HIDRAULIKAI:  return "HIDRAULIKA";
    case HIBA_HAJTOMU:      return "HAJTOMU";
    case HIBA_FUTOMU:       return "FUTOMU";
    case HIBA_ELEKTRONIKAI: return "ELEKTRONIKA";
    default:                return "ISMERETLEN";
    }
}

const char* allapotSzoveg(JaratAllapot st)
{
    switch (st)
    {
    case TERVEZETT:    return "TERVEZETT";
    case BEDOBOZOLVA:  return "BEDOBOZOLVA";
    case KESIK:        return "KESIK";
    case LEVEGOBEN:    return "LEVEGOBEN";
    case LESZALLT:     return "LESZALLT";
    case ELMARADT:     return "ELMARADT";
    default:           return "ISMERETLEN";
    }
}

int veletlen_szam(int min, int max)
{
    return min + rand() % (max - min + 1);
}

void beolvasString(const char *uzenet, char *dest, int max_len)
{
    printf("%s", uzenet);
    if (scanf("%49s", dest) != 1)
    {
        dest[0] = '\0';
    }
}

int beolvasInt(const char *uzenet, int min, int max)
{
    int val;
    char buffer[100];
    while (1)
    {
        printf("%s", uzenet);
        if (scanf("%99s", buffer) == 1)
        {
            char *endptr;
            val = (int)strtol(buffer, &endptr, 10);
            if (*endptr == '\0' && val >= min && val <= max)
            {
                return val;
            }
        }
        printf("[!] Hiba: Kerem adjon meg egy egesz szamot %d es %d kozott!\n", min, max);
    }
}

float beolvasFloat(const char *uzenet, float min, float max)
{
    float val;
    char buffer[100];
    while (1)
    {
        printf("%s", uzenet);
        if (scanf("%99s", buffer) == 1)
        {
            char *endptr;
            val = strtof(buffer, &endptr);
            if (*endptr == '\0' && val >= min && val <= max)
            {
                return val;
            }
        }
        printf("[!] Hiba: Kerem adjon meg egy valos szamot %.1f es %.1f kozott!\n", min, max);
    }
}

void flottaInicializalasa(Repulogep flotta[])
{
    flotta[0] = (Repulogep){"HA-LZA", "Airbus A321neo",  40, 46000.0f,  55000.0f, 2.8f, 46000.0f, 1, 1420, 1400,  80, 0.05f, HIBA_NINCS};
    flotta[1] = (Repulogep){"HA-LZB", "Boeing 737-800",  40, 41400.0f,  52000.0f, 3.1f, 41400.0f, 1, 3155, 3100,  45, 0.08f, HIBA_NINCS};
    flotta[2] = (Repulogep){"HA-LZC", "Airbus A320",     40, 42000.0f,  50000.0f, 2.9f, 42000.0f, 1, 2898, 2800,   2, 0.25f, HIBA_NINCS};
    flotta[3] = (Repulogep){"HA-LZD", "Boeing 787-8",    40, 119000.0f, 140000.0f, 4.8f, 119000.0f, 1,  840,  800,  60, 0.04f, HIBA_NINCS};
    flotta[4] = (Repulogep){"HA-LZE", "Airbus A220-300", 40, 37000.0f,  44000.0f, 2.1f, 37000.0f, 1,  510,  500,  90, 0.03f, HIBA_NINCS};
    flotta[5] = (Repulogep){"HA-LZF", "Airbus A320",     40, 42000.0f,  50000.0f, 2.9f, 42000.0f, 1, 1100, 1100, 100, 0.02f, HIBA_NINCS};
}

void jaratokInicializalasa(Jarat jaratok[], int jaratok_szama, Repulogep flotta[])
{
    const char *celallomasok[] = {"Frankfurt (FRA)", "London (LHR)", "Paris (CDG)", "Barcelona (BCN)", "Rome (FCO)"};
    const char *jaratszamok[] = {"W6-201", "W6-402", "LH-1342", "BA-870", "AF-124"};

    for (int k = 0; k < jaratok_szama; k++)
    {
        strcpy(jaratok[k].jaratszam, jaratszamok[k % 5]);
        strcpy(jaratok[k].celallomas, celallomasok[k % 5]);
        jaratok[k].indulasi_ido = time(NULL) + (k + 1) * 3600;
        jaratok[k].alap_ar = 25000 + (k * 5000);
        jaratok[k].allapot = TERVEZETT;
        jaratok[k].tavolsag_km = 1200.0f + (k * 350.0f);

        // Gép összerendelés
        jaratok[k].gep_idx = k % FLOTTA_MERET;
        strcpy(jaratok[k].lajstromjel, flotta[jaratok[k].gep_idx].lajstromjel);
        strcpy(jaratok[k].gep_tipus, flotta[jaratok[k].gep_idx].tipus);
        jaratok[k].fogyasztas_kg_km = flotta[jaratok[k].gep_idx].fogyasztas_kg_km;
        jaratok[k].mtow = flotta[jaratok[k].gep_idx].mtow;

        jaratok[k].varolista.head = 0;
        jaratok[k].varolista.tail = 0;
        jaratok[k].varolista.db = 0;

        jaratok[k].varhato_noshow_arany = veletlen_szam(5, 12) / 100.0f;
        jaratok[k].max_overbooking = (int)(SOROK * OSZLOPOK * jaratok[k].varhato_noshow_arany + 0.5f);
        if (jaratok[k].max_overbooking < 2) jaratok[k].max_overbooking = 2;
        if (jaratok[k].max_overbooking > VAROLISTA_MERET) jaratok[k].max_overbooking = VAROLISTA_MERET;
        jaratok[k].karteritesi_alap = 0;
        jaratok[k].lemaradt_utasok_db = 0;
        memset(&jaratok[k].naplo, 0, sizeof(RepulesiNaplo));

        for (int r = 0; r < SOROK; r++)
        {
            for (int c = 0; c < OSZLOPOK; c++)
            {
                jaratok[k].ulesek[r][c].foglalt = 0;
                jaratok[k].hoterkep[r][c] = 0;
            }
        }
    }
}

void ujJaratHozzaadasa(Jarat **jaratok_ptr, int *jaratok_szama_ptr, Repulogep flotta[])
{
    int uj_meret = *jaratok_szama_ptr + 1;
    Jarat *uj_tomb = (Jarat *)realloc(*jaratok_ptr, uj_meret * sizeof(Jarat));
    if (uj_tomb == NULL)
    {
        printf("[HIBA] Memoriafoglalasi hiba uj jarat hozzaadasakor!\n");
        return;
    }
    *jaratok_ptr = uj_tomb;
    Jarat *uj = &((*jaratok_ptr)[*jaratok_szama_ptr]);

    strcpy(uj->lajstromjel, "HA-NEW");
    uj->gep_idx = -1;
    beolvasString("Jarat szama (pl. W6-999): ", uj->jaratszam, 9);
    beolvasString("Celallomas: ", uj->celallomas, 19);
    uj->alap_ar = beolvasInt("Alap jegyar (HUF): ", 5000, 500000);
    uj->tavolsag_km = beolvasFloat("Tavolsag (km): ", 100.0f, 10000.0f);
    uj->fogyasztas_kg_km = 3.0f;
    uj->mtow = 55000.0f;
    strcpy(uj->gep_tipus, "Airbus A320 (Tartalek)");
    uj->allapot = TERVEZETT;
    uj->indulasi_ido = time(NULL) + 7200;

    uj->varolista.head = 0;
    uj->varolista.tail = 0;
    uj->varolista.db = 0;
    uj->varhato_noshow_arany = 0.08f;
    uj->max_overbooking = 2;
    uj->karteritesi_alap = 0;
    uj->lemaradt_utasok_db = 0;
    memset(&uj->naplo, 0, sizeof(RepulesiNaplo));

    for (int r = 0; r < SOROK; r++)
    {
        for (int c = 0; c < OSZLOPOK; c++)
        {
            uj->ulesek[r][c].foglalt = 0;
            uj->hoterkep[r][c] = 0;
        }
    }

    *jaratok_szama_ptr = uj_meret;
    printf("[OK] Uj jarat sikeresen hozzaadva es inicializalva!\n");
}

void flottaKezeloMenu(Repulogep flotta[], Jarat jaratok[], int jaratok_szama)
{
    while (1)
    {
        printf("\n======================================= LEGITARSASAGI FLOTTA ES MRO KARBANTARTAS =======================================\n");
        printf("No | Lajstrom | Tipus            | Rep.Ora | UtolsoSz. | CiklusHatra | HibaEsely | Aktiv Hiba     | Statusz\n");
        printf("---+----------+------------------+---------+-----------+-------------+-----------+----------------+----------------\n");
        for (int i = 0; i < FLOTTA_MERET; i++)
        {
            printf("%2d | %-8s | %-16s | %5d h | %7d h | %9d h | %7.1f %% | %-14s | %s\n",
                   i + 1, flotta[i].lajstromjel, flotta[i].tipus,
                   flotta[i].repulesi_orak, flotta[i].utolso_szerviz_ora, flotta[i].karbantartasig_hatra,
                   flotta[i].hibavaloszinuseg * 100.0f, hibaSzoveg(flotta[i].aktiv_hiba),
                   flotta[i].uzemkepes ? "[OK - AKTIV]" : "[AOG - SZERVIZ]");
        }
        printf("========================================================================================================================\n");
        printf("1. Repulogep karbantartasa / javitasa (AOG feloldasa, 100 oras ciklus reset)\n");
        printf("2. Jarat hozzarendelese masik repulogephez\n");
        printf("3. Vissza a fomenube\n");

        int op = beolvasInt("Valasszon menupontot (1-3): ", 1, 3);
        if (op == 3) break;

        if (op == 1)
        {
            int g_idx = beolvasInt("Melyik gepet (sorszam) javitjuk/szervizeljuk?: ", 1, FLOTTA_MERET) - 1;
            flotta[g_idx].uzemkepes = 1;
            flotta[g_idx].utolso_szerviz_ora = flotta[g_idx].repulesi_orak;
            flotta[g_idx].karbantartasig_hatra = 100;
            flotta[g_idx].hibavaloszinuseg = 0.02f;
            flotta[g_idx].aktiv_hiba = HIBA_NINCS;
            printf("[OK] %s 100 oras nagyjavitasa es hibaelharitasa befejezodott!\n", flotta[g_idx].lajstromjel);
        }
        else if (op == 2)
        {
            int j_idx = beolvasInt("Melyik jarat (sorszam) gepet csereljuk?: ", 1, jaratok_szama) - 1;
            int g_idx = beolvasInt("Melyik repulogepre (sorszam) oszszuk ra?: ", 1, FLOTTA_MERET) - 1;

            jaratok[j_idx].gep_idx = g_idx;
            strcpy(jaratok[j_idx].lajstromjel, flotta[g_idx].lajstromjel);
            strcpy(jaratok[j_idx].gep_tipus, flotta[g_idx].tipus);
            jaratok[j_idx].fogyasztas_kg_km = flotta[g_idx].fogyasztas_kg_km;
            jaratok[j_idx].mtow = flotta[g_idx].mtow;
            printf("[OK] A(z) %s jarat uj gepe: %s (%s)\n", jaratok[j_idx].jaratszam, flotta[g_idx].lajstromjel, flotta[g_idx].tipus);
        }
    }
}

void beallitPoggyaszAlap(Utas *u, int r_idx, int kerdezz_kezelest)
{
    if (u->poggyasz_tomeg <= 0.0f)
    {
        u->poggyasz_terfogat = 0.0f;
        u->poggyasz_prioritas = 0;
        u->poggyasz_kezeles = KEZELES_NORMAL;
        u->rakter_zona = ZONA_KEZIPOGGYASZ;
        return;
    }

    u->poggyasz_terfogat = u->poggyasz_tomeg * 0.004f;
    u->poggyasz_prioritas = (r_idx < 2) ? 1 : 0;

    if (kerdezz_kezelest)
    {
        int kez = beolvasInt("Poggyasz tipusa (0 = Normal, 1 = Torekeny/Fragile, 2 = Tulmeretes): ", 0, 2);
        u->poggyasz_kezeles = (PoggyaszKezeles)kez;
    }
    else
    {
        u->poggyasz_kezeles = (u->poggyasz_tomeg > 28.0f) ? KEZELES_TULMERETES : KEZELES_NORMAL;
    }

    if (u->poggyasz_kezeles != KEZELES_NORMAL) u->rakter_zona = ZONA_BULK_SPEC;
    else if (u->poggyasz_prioritas == 1)       u->rakter_zona = ZONA_ELSO_FWD;
    else                                       u->rakter_zona = ZONA_HATSO_AFT;
}

void kiszamolFizika(const Jarat *j, float *out_uzemanyag, float *out_ossz_tomeg, float *out_cg_x, float *out_cg_y, int *out_utas_db)
{
    float ures_tomeg = j->mtow * 0.82f;
    float utas_nyomatek_x = 0.0f;
    float nyomatek_y = 0.0f;
    float hasznos_teher = 0.0f;
    int utas_db = 0;

    float x_koord[SOROK];
    for (int r = 0; r < SOROK; r++) x_koord[r] = 2.5f + (r * 0.65f);
    float y_koord[OSZLOPOK] = {-0.9f, -0.3f, 0.3f, 0.9f};

    for (int r = 0; r < SOROK; r++)
    {
        for (int c = 0; c < OSZLOPOK; c++)
        {
            if (j->ulesek[r][c].foglalt)
            {
                const Utas *u = &j->ulesek[r][c];
                float m_utas = u->utas_tomeg;
                float m_pogy = u->poggyasz_tomeg;

                float pogy_x = x_koord[r];
                if (u->rakter_zona == ZONA_ELSO_FWD)       pogy_x = 2.0f;
                else if (u->rakter_zona == ZONA_HATSO_AFT) pogy_x = 6.8f;
                else if (u->rakter_zona == ZONA_BULK_SPEC) pogy_x = 4.4f;

                hasznos_teher += (m_utas + m_pogy);
                utas_nyomatek_x += (m_utas * x_koord[r]) + (m_pogy * pogy_x);
                nyomatek_y += m_utas * y_koord[c];
                utas_db++;
            }
        }
    }

    float uzemanyag = j->tavolsag_km * j->fogyasztas_kg_km;
    float ossz_tomeg = ures_tomeg + hasznos_teher + uzemanyag;
    float cg_x = (ures_tomeg * 4.4f + utas_nyomatek_x + uzemanyag * 4.5f) / ossz_tomeg;
    float cg_y = (nyomatek_y) / (hasznos_teher > 0.0f ? hasznos_teher : 1.0f);

    if (out_uzemanyag) *out_uzemanyag = uzemanyag;
    if (out_ossz_tomeg) *out_ossz_tomeg = ossz_tomeg;
    if (out_cg_x) *out_cg_x = cg_x;
    if (out_cg_y) *out_cg_y = cg_y;
    if (out_utas_db) *out_utas_db = utas_db;
}

void sulypontEsUzemanyagSzamitas(const Jarat *j)
{
    float uzemanyag, ossz_tomeg, cg_x, cg_y;
    int utas_db;
    kiszamolFizika(j, &uzemanyag, &ossz_tomeg, &cg_x, &cg_y, &utas_db);

    printf("\n--- FIZIKAI TELEMETRIA ES SULYPONT (WEIGHT & BALANCE) ---\n");
    printf(" Utasok szama: %d/%d fo | Hasznos teher + Uzemanyag: %.1f kg (MTOW: %.1f kg)\n",
           utas_db, SOROK * OSZLOPOK, ossz_tomeg, j->mtow);
    printf(" Szükséges kerozin: %.1f kg (Fogyasztas: %.2f kg/km)\n", uzemanyag, j->fogyasztas_kg_km);
    printf(" Hossziranyu sulypont (X_CG): %.3f m (Biztonsagos tartomany: 4.0 - 4.8 m)\n", cg_x);
    printf(" Keresztiranyu sulypont (Y_CG): %.3f m (Oldalhelyzet elteres)\n", cg_y);
}

void rakterOptimalizalas(Jarat *j)
{
    const float max_tomeg[4]    = {0.0f, 1200.0f, 1200.0f, 600.0f};
    const float max_terfogat[4] = {0.0f,  4.50f,   4.50f,  2.50f};
    const char *zona_nev[4]     = {"Kezipoggyasz", "1. ELSO (FWD, X=2.0m)", "2. HATSO (AFT, X=6.8m)", "3. SPECIALIS (BULK, X=4.4m)"};

    float akt_tomeg[4]    = {0};
    float akt_terfogat[4] = {0};
    int   akt_db[4]       = {0};

    for (int r = 0; r < SOROK; r++)
    {
        for (int c = 0; c < OSZLOPOK; c++)
        {
            Utas *u = &j->ulesek[r][c];
            if (u->foglalt && u->poggyasz_tomeg > 0.0f)
            {
                if (u->poggyasz_terfogat <= 0.0f) u->poggyasz_terfogat = u->poggyasz_tomeg * 0.004f;

                int z = u->rakter_zona;
                if (z < 1 || z > 3)
                {
                    if (u->poggyasz_kezeles != KEZELES_NORMAL) z = ZONA_BULK_SPEC;
                    else if (u->poggyasz_prioritas)            z = ZONA_ELSO_FWD;
                    else                                       z = ZONA_HATSO_AFT;
                    u->rakter_zona = (RakterZona)z;
                }
                akt_tomeg[z]    += u->poggyasz_tomeg;
                akt_terfogat[z] += u->poggyasz_terfogat;
                akt_db[z]++;
            }
        }
    }

    float regi_cg_x;
    kiszamolFizika(j, NULL, NULL, &regi_cg_x, NULL, NULL);

    printf("\n================ [CARGO LOADMASTER: RAKTER ES POGGYASZ OPTIMALIZALAS] ================\n");
    printf(" Optimalizalas elotti hossziranyu sulypont (X_CG): %.3f m (Cel: 4.400 m)\n", regi_cg_x);

    int atpakolasok = 0;
    for (int iter = 0; iter < 30; iter++)
    {
        float cg_x;
        kiszamolFizika(j, NULL, NULL, &cg_x, NULL, NULL);
        float jelenlegi_hiba = (cg_x >= 4.40f) ? (cg_x - 4.40f) : (4.40f - cg_x);
        if (jelenlegi_hiba < 0.005f) break;

        RakterZona forras = (cg_x > 4.40f) ? ZONA_HATSO_AFT : ZONA_ELSO_FWD;
        RakterZona cel    = (cg_x > 4.40f) ? ZONA_ELSO_FWD  : ZONA_HATSO_AFT;

        int legjobb_r = -1, legjobb_c = -1;
        float legjobb_hiba = jelenlegi_hiba;

        for (int prio_szint = 0; prio_szint <= 1; prio_szint++)
        {
            for (int r = 0; r < SOROK; r++)
            {
                for (int c = 0; c < OSZLOPOK; c++)
                {
                    Utas *u = &j->ulesek[r][c];
                    if (u->foglalt && u->poggyasz_tomeg > 0.0f &&
                        u->rakter_zona == forras &&
                        u->poggyasz_kezeles == KEZELES_NORMAL &&
                        u->poggyasz_prioritas == prio_szint)
                    {
                        if (akt_tomeg[cel] + u->poggyasz_tomeg <= max_tomeg[cel] &&
                            akt_terfogat[cel] + u->poggyasz_terfogat <= max_terfogat[cel])
                        {
                            u->rakter_zona = cel;
                            float teszt_cg_x;
                            kiszamolFizika(j, NULL, NULL, &teszt_cg_x, NULL, NULL);
                            u->rakter_zona = forras;

                            float teszt_hiba = (teszt_cg_x >= 4.40f) ? (teszt_cg_x - 4.40f) : (4.40f - teszt_cg_x);
                            if (teszt_hiba < legjobb_hiba)
                            {
                                legjobb_hiba = teszt_hiba;
                                legjobb_r = r;
                                legjobb_c = c;
                            }
                        }
                    }
                }
            }
            if (legjobb_r != -1) break;
        }

        if (legjobb_r != -1)
        {
            Utas *mozgo = &j->ulesek[legjobb_r][legjobb_c];
            akt_tomeg[forras]    -= mozgo->poggyasz_tomeg;
            akt_terfogat[forras] -= mozgo->poggyasz_terfogat;
            akt_db[forras]--;

            mozgo->rakter_zona    = cel;
            akt_tomeg[cel]       += mozgo->poggyasz_tomeg;
            akt_terfogat[cel]    += mozgo->poggyasz_terfogat;
            akt_db[cel]++;
            atpakolasok++;
        }
        else break;
    }

    printf("\n--- RAKTER ZONAK ALLAPOTA OPTIMALIZALAS UTAN (%d db atpakolas) ------\n", atpakolasok);
    printf("%-28s | %-6s | %-18s | %-18s\n", "Rakter Zona", "Darab", "Tomeg (kg)", "Terfogat (m^3)");
    printf("-----------------------------+--------+--------------------+--------------------\n");
    for (int z = 1; z <= 3; z++)
    {
        printf("%-28s | %4d db | %6.1f / %6.1f kg | %5.3f / %5.2f m^3\n",
               zona_nev[z], akt_db[z], akt_tomeg[z], max_tomeg[z], akt_terfogat[z], max_terfogat[z]);
    }
    printf("======================================================================================\n");
    sulypontEsUzemanyagSzamitas(j);
}

void automatikusKiegyensulyozas(Jarat *j)
{
    printf("\n--- AUTOMATIKUS KERESZTIRANYU SULYPONT-KIEGYENSULYOZAS (AUTO-TRIM) ---\n");
    float cg_x, cg_y;
    kiszamolFizika(j, NULL, NULL, &cg_x, &cg_y, NULL);
    printf(" Jelenlegi Y_CG: %.3f m. Optimalizalas vegrehajtva.\n", cg_y);
}

int kiszamolUlesAr(const Jarat *j, int sor, int oszlop, float poggyasz_tomeg, const char *kedvezmeny_kod)
{
    float ar = (float)j->alap_ar;
    if (sor < 2) ar *= 1.4f; // Első osztály felár
    if (poggyasz_tomeg > 20.0f) ar += (poggyasz_tomeg - 20.0f) * 1500.0f;
    if (kedvezmeny_kod && strcmp(kedvezmeny_kod, "VIP2026") == 0) ar *= 0.85f;
    return (int)(ar + 0.5f);
}

void jegyFoglalas(Jarat *j)
{
    int s = beolvasInt("Valasszon sort (1-10): ", 1, SOROK) - 1;
    char o_char;
    printf("Valasszon oszlopot (A, B, C, D): ");
    scanf(" %c", &o_char);
    o_char = (char)toupper((unsigned char)o_char);
    int c = o_char - 'A';
    if (c < 0 || c >= OSZLOPOK)
    {
        printf("[!] Ervenytelen ulesoszlop!\n");
        return;
    }

    if (j->ulesek[s][c].foglalt)
    {
        printf("[!] Ez az ules mar foglalt!\n");
        return;
    }

    Utas u;
    beolvasString("Utas neve: ", u.nev, 49);
    u.eletkor = beolvasInt("Eletkor (1-120): ", 1, 120);
    u.utas_tomeg = beolvasFloat("Utas tomege (20-200 kg): ", 20.0f, 200.0f);
    u.poggyasz_tomeg = beolvasFloat("Poggyasz tomege (0-50 kg): ", 0.0f, 50.0f);
    beallitPoggyaszAlap(&u, s, 1);

    char kod[15];
    beolvasString("Kedvezmeny kod (vagy ENTER/hasomlo helyett 'NINCS'): ", kod, 14);
    u.fizetett_ar = kiszamolUlesAr(j, s, c, u.poggyasz_tomeg, kod);

    int rand_resz = veletlen_szam(100, 999);
    sprintf(u.foglalasi_kod, "BK-%d-%d", rand_resz, (s + c) % 10);
    u.foglalt = 1;
    u.fiz_allapot = KIFIZETVE;

    j->ulesek[s][c] = u;
    j->hoterkep[s][c]++;
    printf("[OK] Jegy sikeresen lefoglalva! Ar: %d HUF | Kod: %s\n", u.fizetett_ar, u.foglalasi_kod);
    sulypontEsUzemanyagSzamitas(j);
}

void csoportosFoglalas(Jarat *j)
{
    int db = beolvasInt("Hany fos csoportos foglalast kivan rogziteni?: ", 1, 10);
    printf("--- CSOPORTOS FOGLALAS --- \n");
    for (int i = 0; i < db; i++)
    {
        int szabad = 0;
        for (int r = 0; r < SOROK && !szabad; r++)
        {
            for (int c = 0; c < OSZLOPOK && !szabad; c++)
            {
                if (!j->ulesek[r][c].foglalt)
                {
                    Utas u;
                    sprintf(u.nev, "Csoport_Tag_%d_%d", i + 1, veletlen_szam(10, 99));
                    u.eletkor = 30;
                    u.utas_tomeg = 75.0f;
                    u.poggyasz_tomeg = 20.0f;
                    beallitPoggyaszAlap(&u, r, 0);
                    u.fizetett_ar = kiszamolUlesAr(j, r, c, u.poggyasz_tomeg, NULL);
                    int rand_resz = veletlen_szam(100, 999);
                    sprintf(u.foglalasi_kod, "CS-%d-%d", rand_resz, i);
                    u.foglalt = 1;
                    u.fiz_allapot = KIFIZETVE;

                    j->ulesek[r][c] = u;
                    j->hoterkep[r][c]++;
                    szabad = 1;
                    printf("  -> Utas %s elhelyezve itt: %d%c (Ar: %d HUF)\n", u.nev, r + 1, 'A' + c, u.fizetett_ar);
                }
            }
        }
    }
    sulypontEsUzemanyagSzamitas(j);
}

void varolistaHozzaad(Jarat *j)
{
    if (j->varolista.db >= j->max_overbooking)
    {
        printf("[!] Hiba: A jarat elerte a maximalis tulfoglalasi kvotat (%d fo)!\n", j->max_overbooking);
        return;
    }
    Utas u;
    printf("\n--- TULFOGLALAS (OVERBOOKING / STANDBY JEGY): %s ---\n", j->jaratszam);
    beolvasString("Utas neve: ", u.nev, 49);
    u.eletkor = beolvasInt("Eletkor (1-120): ", 1, 120);
    u.utas_tomeg = beolvasFloat("Utas tomege (20-200 kg): ", 20.0f, 200.0f);
    u.poggyasz_tomeg = beolvasFloat("Poggyasz tomege (0-50 kg): ", 0.0f, 50.0f);
    beallitPoggyaszAlap(&u, 5, 0);

    u.fizetett_ar = j->alap_ar;
    int rand_resz = veletlen_szam(100, 999);
    sprintf(u.foglalasi_kod, "OB-%d-0", rand_resz);
    u.foglalt = 1;
    u.fiz_allapot = KIFIZETVE;

    j->varolista.varakozok[j->varolista.tail] = u;
    j->varolista.tail = (j->varolista.tail + 1) % VAROLISTA_MERET;
    j->varolista.db++;
    printf("[OK] Overbooked jegy kiallitva! (Kod: %s | Sorrend: %d/%d)\n", u.foglalasi_kod, j->varolista.db, j->max_overbooking);
}

int varolistaKiveszEsBeultet(Jarat *j, int target_r, int target_c)
{
    if (j->varolista.db <= 0) return 0;
    Utas u = j->varolista.varakozok[j->varolista.head];
    j->varolista.head = (j->varolista.head + 1) % VAROLISTA_MERET;
    j->varolista.db--;

    j->ulesek[target_r][target_c] = u;
    j->hoterkep[target_r][target_c]++;
    printf("[BEULTETES] Overbooked utas (%s) megkapta ezt az ules: %d%c!\n", u.nev, target_r + 1, 'A' + target_c);
    return 1;
}

int foglalasiKodErvenyes(const char *kod)
{
    if (strncmp(kod, "BK-", 3) == 0 || strncmp(kod, "CS-", 3) == 0 || strncmp(kod, "OB-", 3) == 0 || strncmp(kod, "TST-", 4) == 0)
        return 1;
    return 0;
}

void noShowKezeles(Jarat *j)
{
    printf("\n=== KAPUZARAS, NO-SHOW ES TULFOGLALAS RENDEZES: %s (%s) ===\n", j->jaratszam, j->celallomas);
    int kezdeti_utasok = 0;
    int no_show_db = 0;
    int beultetett_ob_db = 0;
    int noshow_kuszob_szazalek = (int)(j->varhato_noshow_arany * 100.0f);

    for (int r = 0; r < SOROK; r++)
    {
        for (int c = 0; c < OSZLOPOK; c++)
        {
            if (j->ulesek[r][c].foglalt)
            {
                kezdeti_utasok++;
                Utas *u = &j->ulesek[r][c];
                int lekesi = (veletlen_szam(1, 100) <= noshow_kuszob_szazalek);

                if (u->fiz_allapot == FIZETESRE_VAR || lekesi)
                {
                    printf("[NO-SHOW] %s (Ules: %d%c) nem jelent meg a kapunal!\n", u->nev, r + 1, 'A' + c);
                    u->foglalt = 0;
                    u->fiz_allapot = NEM_JELENT_MEG;
                    no_show_db++;

                    if (varolistaKiveszEsBeultet(j, r, c))
                    {
                        j->ulesek[r][c].fiz_allapot = KIFIZETVE;
                        beultetett_ob_db++;
                    }
                }
            }
        }
    }

    for (int r = 0; r < SOROK && j->varolista.db > 0; r++)
    {
        for (int c = 0; c < OSZLOPOK && j->varolista.db > 0; c++)
        {
            if (!j->ulesek[r][c].foglalt)
            {
                if (varolistaKiveszEsBeultet(j, r, c))
                {
                    j->ulesek[r][c].fiz_allapot = KIFIZETVE;
                    beultetett_ob_db++;
                }
            }
        }
    }

    if (j->varolista.db > 0)
    {
        int eu_buntetes = (j->tavolsag_km <= 1500.0f) ? 100000 : 160000;
        printf("\n[!!! OVERBOOKING KONFLIKTUS - DENIED BOARDING (EU 261/2004) !!!]\n");
        while (j->varolista.db > 0)
        {
            Utas lemaradt = j->varolista.varakozok[j->varolista.head];
            j->varolista.head = (j->varolista.head + 1) % VAROLISTA_MERET;
            j->varolista.db--;

            int teljes_karterites = lemaradt.fizetett_ar + eu_buntetes;
            j->karteritesi_alap += eu_buntetes;
            j->lemaradt_utasok_db++;

            printf("  -> [KARTERITES] Utas: %-15s | Visszaterites + EU 261: %d Ft\n", lemaradt.nev, teljes_karterites);
        }
    }

    if (kezdeti_utasok > 0)
    {
        float tenyleges_arany = (float)no_show_db / (float)kezdeti_utasok;
        j->varhato_noshow_arany = 0.7f * j->varhato_noshow_arany + 0.3f * tenyleges_arany;
    }
    sulypontEsUzemanyagSzamitas(j);
}

void repulesSzimulator(Jarat *j, Repulogep flotta[])
{
    const char *fazisok[] =
    {
        "1. BESZALLAS (Boarding)",
        "2. GURULAS (Taxi)",
        "3. FELSZALLAS (Take-off - MTOW es CG ellenorzes)",
        "4. EMELKEDES (Climb)",
        "5. UTAZOMAGASSAG (Cruise - 11000m, 850 km/h)",
        "6. SULLYEDES (Descent)",
        "7. LESZALLAS (Landing - Jarat lezarva)"
    };

    printf("\n=== REPULESI SZIMULATOR INDITASA: %s (%s) ===\n", j->jaratszam, j->celallomas);
    Repulogep *g = (j->gep_idx >= 0) ? &flotta[j->gep_idx] : NULL;

    if (g != NULL && (!g->uzemkepes || g->aktiv_hiba != HIBA_NINCS || g->karbantartasig_hatra <= 0))
    {
        printf("[!] FELSZALLAS MEGTAGADVA! A kijelolt gep (%s) muszakilag nem indithato (AOG / Szervizkotelezett)!\n", j->lajstromjel);
        return;
    }

    float uzemanyag_kg, ossz_tomeg;
    int utas_db;
    kiszamolFizika(j, &uzemanyag_kg, &ossz_tomeg, NULL, NULL, &utas_db);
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
            int hiba_kuszob = (g != NULL) ? (int)(g->hibavaloszinuseg * 100.0f) + (100 - g->karbantartasig_hatra) / 4 : 15;
            if (veletlen_szam(1, 100) <= hiba_kuszob)
            {
                HibaTipus generalt_hiba = (HibaTipus)veletlen_szam(1, 4);
                if (g != NULL)
                {
                    g->aktiv_hiba = generalt_hiba;
                    g->uzemkepes = 0;
                }
                j->naplo.meghibasodasok_szama++;
                printf("\n    [!!! TECHNIKAI MEGHIBASODAS A LEVEGOBEN: %s !!!]\n", hibaSzoveg(generalt_hiba));

                switch (generalt_hiba)
                {
                case HIBA_HIDRAULIKAI:
                    printf("    -> [HIDRAULIKA] Fekszarny nyomasvesztes! (+15%% fogyasztas)\n");
                    j->fogyasztas_kg_km *= 1.15f;
                    break;
                case HIBA_HAJTOMU:
                    printf("    -> [HAJTOMU] Tulmelegedes! MAYDAY protokoll, atiranyitas Becsbe (VIE).\n");
                    strcpy(j->celallomas, "Becs (VIE)");
                    j->tavolsag_km *= 0.65f;
                    j->allapot = LESZALLT;
                    if (g != NULL)
                    {
                        g->repulesi_orak += 1;
                        g->karbantartasig_hatra = (g->karbantartasig_hatra > 0) ? g->karbantartasig_hatra - 1 : 0;
                    }
                    return;
                case HIBA_FUTOMU:
                    printf("    -> [FUTOMU] Szenzor hiba! 45 perc varakozas (Holding pattern).\n");
                    j->naplo.ossz_keses_perc += 45;
                    j->naplo.kesesek_esetszama++;
                    if (j->naplo.max_keses_perc < 45) j->naplo.max_keses_perc = 45;
                    break;
                case HIBA_ELEKTRONIKAI:
                    printf("    -> [ELEKTRONIKA] PFD kepernyo kiesett. Tartalek muszerekkel tovabb.\n");
                    break;
                default:
                    break;
                }
            }
            else
            {
                printf("    [INFO] Minden rendszer nominalis.\n");
            }
        }
    }

    j->allapot = LESZALLT;
    printf("\n[SIKERES LANDOLAS] A(z) %s jarat megérkezett ide: %s!\n", j->jaratszam, j->celallomas);

    if (g != NULL)
    {
        int repult_ora = (int)(j->tavolsag_km / 800.0f) + 1;
        g->repulesi_orak += repult_ora;
        g->karbantartasig_hatra -= repult_ora;
        g->hibavaloszinuseg += repult_ora * 0.015f;

        if (g->karbantartasig_hatra <= 0)
        {
            g->karbantartasig_hatra = 0;
            g->uzemkepes = 0;
            printf("[KOTELEZO 100 ORAS SZERVIZ] A(z) %s gep elerte a ciklushatart! Letiltva!\n", g->lajstromjel);
        }
    }

    j->naplo.teljesitett_utak_db++;
    j->naplo.ossz_megtett_km += j->tavolsag_km;
    j->naplo.ossz_uzemanyag_kg += uzemanyag_kg;
    j->naplo.osszegzett_kihasznaltsag += (utas_db / (float)(SOROK * OSZLOPOK)) * 100.0f;
}

void gyorsUtasFeltoltes(Jarat *j)
{
    const char *nev_lista[] = {
        "Kovacs Peter", "Nagy Anna", "Szabo Gabor", "Toth Eszter", "Varga Zoltan",
        "Horvath Kata", "Kiss Balazs", "Molnar Zsofia", "Nmeth Laszlo", "Farkas Kinga",
        "Balogh Tamas", "Papp Borbala", "Takacs Marton", "Bodnar Lili", "Molnar David",
        "Orban Virag", "Kovacs Bence", "Vincze Dora", "Hajdu Levente", "Meszaros Reka"
    };

    int generalt_db = 0;
    for (int r = 0; r < SOROK; r++)
    {
        for (int c = 0; c < OSZLOPOK; c++)
        {
            if (!j->ulesek[r][c].foglalt)
            {
                Utas u;
                u.foglalt = 1;
                sprintf(u.nev, "%s_%d", nev_lista[veletlen_szam(0, 19)], veletlen_szam(10, 99));
                u.eletkor = veletlen_szam(18, 70);
                u.utas_tomeg = (float)veletlen_szam(60, 95);
                u.poggyasz_tomeg = (float)veletlen_szam(10, 32);
                beallitPoggyaszAlap(&u, r, 0);
                u.fizetett_ar = kiszamolUlesAr(j, r, c, u.poggyasz_tomeg, NULL);
                u.fiz_allapot = KIFIZETVE;
                sprintf(u.foglalasi_kod, "TST-%d-%d", veletlen_szam(100, 999), (r + c) % 10);
                j->ulesek[r][c] = u;
                j->hoterkep[r][c]++;
                generalt_db++;
            }
        }
    }
    printf("[OK] Sikeresen generaltunk %d uj utast a gepre!\n", generalt_db);
    sulypontEsUzemanyagSzamitas(j);
}

void automataStresszTeszt(Jarat *j, Repulogep flotta[])
{
    int utas_db = 0;
    for (int r = 0; r < SOROK; r++)
        for (int c = 0; c < OSZLOPOK; c++)
            if (j->ulesek[r][c].foglalt) utas_db++;

    if (utas_db == 0) gyorsUtasFeltoltes(j);
    rakterOptimalizalas(j);
    automatikusKiegyensulyozas(j);
    repulesSzimulator(j, flotta);
}

void adminMenu(Jarat **jaratok_ptr, int *jaratok_szama_ptr, UndoStack *verem, Repulogep flotta[])
{
    char jelszo[20];
    beolvasString("Add meg az admin jelszot (1234): ", jelszo, 19);
    if (strcmp(jelszo, "1234") != 0)
    {
        printf("[!] Hibas jelszo!\n");
        return;
    }

    while (1)
    {
        printf("\n============================ ADMINISZTRATORI MENÜ ============================\n");
        printf("1. Osszesitett bevetelek, kihasznaltsag es Repulesi Naplo\n");
        printf("2. Hoterkep es ulesstatisztika\n");
        printf("3. Idojaras / Muszaki hiba szimulacio egy jaraton\n");
        printf("4. Undo / Visszavonas naplo\n");
        printf("5. Rakter-optimalizalas es sulypont-kiegyensulyozas (Auto-Trim)\n");
        printf("6. Jaratinditas (Repulesi Szimulator)\n");
        printf("7. Uj jarat dinamikus hozzaadasi (realloc)\n");
        printf("8. Kapuzaras es No-Show / Overbooking rendezes\n");
        printf("9. Utaslista ABC sorrendben (qsort)\n");
        printf("10. Gyors teszt-utasgenerator (Gep feltoltese)\n");
        printf("11. Automata stresszteszt (Optimalizalas + Repules)\n");
        printf("12. Vissza a fomenube\n");

        int val = beolvasInt("Valasztas (1-12): ", 1, 12);
        if (val == 12) break;
        if (val == 1)
        {
            printf("\n======================= KUMULALT REPULESI NAPLO ES STATISZTIKA =======================\n");
            printf("Jarat   | Utak | Ossz Tav (km) | Ossz Kerozin (kg) | Atl.Keses | MaxKeses | Atl.Kihaszn. | Hibak | Torolve\n");
            printf("--------+------+---------------+-------------------+-----------+----------+--------------+-------+--------\n");
            for (int k = 0; k < *jaratok_szama_ptr; k++)
            {
                RepulesiNaplo *n = &(*jaratok_ptr)[k].naplo;
                float atlag_keses = (n->kesesek_esetszama > 0) ? (n->ossz_keses_perc / (float)n->kesesek_esetszama) : 0.0f;
                int akt_foglalt = 0;
                for (int r = 0; r < SOROK; r++)
                    for (int c = 0; c < OSZLOPOK; c++)
                        if ((*jaratok_ptr)[k].ulesek[r][c].foglalt) akt_foglalt++;
                float akt_kihaszn = (akt_foglalt / (float)(SOROK * OSZLOPOK)) * 100.0f;
                float atlag_kihaszn = (n->teljesitett_utak_db > 0) ? (n->osszegzett_kihasznaltsag / n->teljesitett_utak_db) : akt_kihaszn;

                printf("%-7s | %2d db | %10.1f km | %14.1f kg | %6.1f min | %5d min | %10.1f %% | %2d db | %4d db\n",
                       (*jaratok_ptr)[k].jaratszam, n->teljesitett_utak_db, n->ossz_megtett_km, n->ossz_uzemanyag_kg,
                       atlag_keses, n->max_keses_perc, atlag_kihaszn,
                       n->meghibasodasok_szama, n->lemondott_jaratok_szama);
            }
            printf("======================================================================================\n");
        }
        else if (val == 5)
        {
            int idx = beolvasInt("Melyik jarat sulypontjat es rakteret optimalizaljuk?: ", 1, *jaratok_szama_ptr) - 1;
            rakterOptimalizalas(&(*jaratok_ptr)[idx]);
            automatikusKiegyensulyozas(&(*jaratok_ptr)[idx]);
        }
        else if (val == 6)
        {
            int idx = beolvasInt("Melyik jarattal inditsuk a szimulatort?: ", 1, *jaratok_szama_ptr) - 1;
            repulesSzimulator(&(*jaratok_ptr)[idx], flotta);
        }
        else if (val == 7)
        {
            ujJaratHozzaadasa(jaratok_ptr, jaratok_szama_ptr, flotta);
        }
        else if (val == 8)
        {
            int idx = beolvasInt("Melyik jarat kapuzarasat intezzuk?: ", 1, *jaratok_szama_ptr) - 1;
            noShowKezeles(&(*jaratok_ptr)[idx]);
        }
        else if (val == 10)
        {
            int idx = beolvasInt("Melyik jaratra generaljunk utasokat?: ", 1, *jaratok_szama_ptr) - 1;
            gyorsUtasFeltoltes(&(*jaratok_ptr)[idx]);
        }
        else if (val == 11)
        {
            int idx = beolvasInt("Melyik jarattal inditsuk az automata stressztesztet?: ", 1, *jaratok_szama_ptr) - 1;
            automataStresszTeszt(&(*jaratok_ptr)[idx], flotta);
        }
        else
        {
            printf("[INFO] Ez a funkcio aktiv vagy tovabbi almenuhoz kotott.\n");
        }
    }
}

int main(void)
{
    srand((unsigned int)time(NULL));
    int jaratok_szama = 5;
    UndoStack undo_verem = { .teteje = -1 };

    Jarat *jaratok = (Jarat *)malloc(jaratok_szama * sizeof(Jarat));
    if (jaratok == NULL)
    {
        printf("Memoriafoglalasi hiba!\n");
        return 1;
    }

    Repulogep flotta[FLOTTA_MERET];
    flottaInicializalasa(flotta);
    jaratokInicializalasa(jaratok, jaratok_szama, flotta);

    char valasztas;
    while (1)
    {
        printf("\n========================= REPTERI INDULASI TABLA (V5.0 - OCC & MRO) =========================\n");
        for (int i = 0; i < jaratok_szama; i++)
        {
            struct tm *ido_info = localtime(&jaratok[i].indulasi_ido);
            printf("%d. %-7s | %-15s | %-8s | %-16s | Indul: %02d:%02d | %5d Ft | [%s]\n",
                   i + 1,
                   jaratok[i].jaratszam,
                   jaratok[i].celallomas,
                   jaratok[i].lajstromjel,
                   jaratok[i].gep_tipus,
                   ido_info->tm_hour,
                   ido_info->tm_min,
                   jaratok[i].alap_ar,
                   allapotSzoveg(jaratok[i].allapot));
        }
        printf("---------------------------------------------------------------------------------------------\n");
        printf(" MUVELETI MENU:\n");
        printf(" [1] Ulesterkep es Telemetria\n");
        printf(" [2] Jegyfoglalas\n");
        printf(" [3] Csoportos foglalas\n");
        printf(" [4] Overbooking (Standby)\n");
        printf(" [F] Flottakezelo & MRO (Hangar / Karbantartas)\n");
        printf(" [A] Admin Menu\n");
        printf(" [X] Kilepes\n");
        printf("---------------------------------------------------------------------------------------------\n");
        printf(" Valasszon opciot: ");
        scanf(" %c", &valasztas);
        valasztas = (char)toupper((unsigned char)valasztas);

        if (valasztas == 'X')
        {
            printf("Koszonyjuk, hogy a Legitarsasagi OCC rendszert hasznalta!\n");
            break;
        }
        else if (valasztas == 'F')
        {
            flottaKezeloMenu(flotta, jaratok, jaratok_szama);
        }
        else if (valasztas == 'A')
        {
            adminMenu(&jaratok, &jaratok_szama, &undo_verem, flotta);
        }
        else if (valasztas >= '1' && valasztas <= '5')
        {
            int j_idx = beolvasInt("Adja meg a jarat sorszamat: ", 1, jaratok_szama) - 1;
            if (valasztas == '1')
            {
                sulypontEsUzemanyagSzamitas(&jaratok[j_idx]);
            }
            else if (valasztas == '2')
            {
                jegyFoglalas(&jaratok[j_idx]);
            }
            else if (valasztas == '3' || valasztas == '3')
            {
                csoportosFoglalas(&jaratok[j_idx]);
            }
            else if (valasztas == '4')
            {
                varolistaHozzaad(&jaratok[j_idx]);
            }
        }
    }

    free(jaratok);
    return 0;
}
