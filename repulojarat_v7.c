#ifndef _WIN32
#define _POSIX_C_SOURCE 200809L
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <ctype.h>
#include <math.h>
#include <errno.h>
#include <stdarg.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <conio.h>
#include <windows.h>
#define SLEEP_MS(ms) Sleep(ms)
#else
#include <unistd.h>
#include <termios.h>
#include <fcntl.h>
#define SLEEP_MS(ms) do { \
    struct timespec ts_ = { (ms) / 1000, ((long)((ms) % 1000)) * 1000000L }; \
    nanosleep(&ts_, NULL); \
} while (0)
#endif

#define SOROK 10
#define OSZLOPOK 4
#define VAROLISTA_MERET 10
#define FLOTTA_MERET 6
#define A_CHECK_CIKLUS_ORA 100
#define C_CHECK_CIKLUS_ORA 500
#define A_CHECK_AOG_MP 15               /* A-Check hangar AOG ido (s) */
#define C_CHECK_AOG_MP 45               /* C-Check nagyjavitas hangar AOG ido (s) */
#define PREDIKTIV_AOG_MP        10      /* Celzott prediktiv alkatresz-csere AOG ido (s) */
#define ALKATRESZ_DB            4
#define PREDIKTIV_KRITIKUS_SZAZ 30.0f   /* % - biztonsagi minimum kuszob RUL szamitashoz */
#define PREDIKTIV_AJANLOTT_SZAZ 50.0f   /* % - celzott prediktiv csere ajanlasa */
#define PREDIKTIV_HORIZONT_UT   5       /* db jarat - tobbjaratos kockazati elorejelzes */
#define UNDO_KAPACITAS 100
#define FORDULOIDO_MP (45 * 60)
#define SLOT_ABLAK_MP (15 * 60)         /* +/- 15 min futopalya idosav */
#define MAX_PARHUZAMOS_INDULAS 2        /* max 2 parhuzamos indulas egy idosavban */
#define CELALLOMAS_ABLAK_MP (60 * 60)   /* +/- 60 min ugyanarra a celallomasra */
#define MAX_CELALLOMAS_SLOT 1           /* max 1 indulas ugyanarra a celallomasra az ablakban */
#define SLOT_LEPES_MP (5 * 60)          /* 5 min lepeskoz szabad slot keresesehez */
#define GATE_CLOSED_MP (30 * 60)
#define CHECKIN_NYITAS_MP (24 * 3600)   /* Online check-in nyitasa: indulas elott 24 h */
#define ADMIN_JELSZO "1234"
#define MAX_ADMIN_PROBA 3
#define ADMIN_ZAROLAS_MP 30
#define DEFAULT_REGRESSZIOS_SEED 42U
#define EXIT_ROW_IDX 4
#define EXIT_ROW_MIN_KOR 18
#define UMNR_MAX_KOR     18 /* Kiseret nelkuli kiskoru felso korhatara (ev) */
#define ABLAK_FELAR_HUF 3000
#define EU261_KESES_KUSZOB_PERC 180
#define KESOI_FOGLALAS_MP (90 * 60)
#define FOGLALAS_LEJARAT_MP (15 * 60) /* 15 min (900 s) - gyors teszthez ird at pl. 15-re */
#define RAKTER_MAX_TOMEG_FWD   1200.0f  /* kg */
#define RAKTER_MAX_TOMEG_AFT   1200.0f  /* kg */
#define RAKTER_MAX_TOMEG_BULK   600.0f  /* kg */
#define RAKTER_MAX_TERF_FWD       1.80f /* m^3 */
#define RAKTER_MAX_TERF_AFT       2.20f /* m^3 */
#define RAKTER_MAX_TERF_BULK      1.20f /* m^3 */
#define MAX_ROSTER_MERET      20
#define MAX_CREW_PER_JARAT    4
#define MIN_CABIN_CREW        1
#define OPT_CABIN_CREW        2
#define MIN_PIHENOIDO_SEC     (10 * 3600) /* 10 h = 36000 s */
#define JELENTKEZES_MP        (1 * 3600)  /* 1 h (3600 s) report time indulas elott */
#define MAX_FDP_ORA           13.0f       /* h - max napi szolgalati ido (FDP) */
#define SZEKTOR_BUNTETES_ORA  0.5f        /* h - 3. szektor felett szektoronkent */
#define WOCL_BUNTETES_ORA     1.0f        /* h - ejszakai ablak (02:00 - 05:59) */
#define MAX_NAPI_REPULES_ORA  9.0f        /* h - max tenyleges repules egy muszakban */
#define MAX_HETI_REPULES_ORA  60.0f       /* h - 7 napos csuszoablak */
#define MAX_HAVI_REPULES_ORA  100.0f      /* h - 28 napos csuszoablak */
#define OCC_NAPLO_KAPACITAS   200
#define FDR_ESEMENY_KAPACITAS  24
#define KESES_OK_DB            5
#define FLOTTA_NAPI_KAP_ORA    12.0f    /* h - napi tervezheto uzemido-referencia */
#define ALAP_UTAZO_SEBESSEG_KMH 800.0f  /* km/h - valodi legisebesseg (TAS) */
#define MIN_GROUND_SPEED_KMH    450.0f  /* km/h - also biztonsagi korlat GS-re */
#define MAX_SZEL_KMH            180.0f  /* km/h - max szembe- (-) vagy hatszel (+) */
#define UTAZO_BUFFER_ORA        0.5f    /* h - fel-/leszallas es gurulas */

/* ==================== ENUMOK ==================== */

typedef enum
{
    TERVEZETT = 0,
    BESZALLAS,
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

typedef enum
{
    SZERVIZ_NINCS = 0,
    SZERVIZ_A_CHECK,
    SZERVIZ_C_CHECK,
    SZERVIZ_PREDIKTIV
} SzervizTipus;

typedef enum
{
    ALK_HIDRAULIKA = 0,
    ALK_HAJTOMU    = 1,
    ALK_FUTOMU     = 2,
    ALK_ELEKTRONIKA = 3
} AlkatreszTipus;

typedef enum
{
    PRED_OK = 0,
    PRED_FIGYELES,
    PRED_AJANLOTT,
    PRED_KRITIKUS
} PrediktivSzint;

typedef enum
{
    ROLE_CAPTAIN = 0,
    ROLE_FIRST_OFFICER,
    ROLE_CABIN_CREW
} CrewRole;

typedef enum
{
    OCC_KESES = 0,
    OCC_HIBA,
    OCC_KITERO,
    OCC_SZEMELYZET,
    OCC_KARBANTARTAS,
    OCC_UTAS
} OccEsemenyTipus;

typedef enum
{
    SSR_NINCS = 0,
    SSR_WCHR,                       /* Kerekesszek a kapuig (Ramp) */
    SSR_WCHC,                       /* Teljes kerekesszekes segitseg ulesig (Cabin) */
    SSR_BLND,                       /* Latasserult utas kiserete */
    SSR_UMNR,                       /* Kiseret nelkuli kiskoru (<18 ev) */
    SSR_MEDA                        /* Orvosi asszisztencia / fedelzeti oxigen */
} SpecialisSegitsegTipus;

typedef enum
{
    OCC_INFO = 0,
    OCC_WARN,
    OCC_CRIT
} OccSulyossag;

typedef enum
{
    KESES_OK_IDOJARAS = 0,          /* Vihar / turbulencia */
    KESES_OK_MUSZAKI  = 1,          /* Futomu holding / muszaki javitas */
    KESES_OK_ATC_SLOT = 2,          /* Legiforgalmi palyaslot-eltolas */
    KESES_OK_DOMINO   = 3,          /* Elozo jarat kesese / forduloido-lanc */
    KESES_OK_OPERATIV = 4           /* Kezi / foldi kiszolgalasi keses */
} KesesOk;

/* ==================== STRUKTURAK ==================== */

typedef struct
{
    char nev[50];
    int eletkor;
    float utas_tomeg;               /* kg */
    float poggyasz_tomeg;           /* kg */
    float poggyasz_terfogat;        /* m^3 */
    int poggyasz_prioritas;         /* 0 = Normal, 1 = Priority (VIP) */
    PoggyaszKezeles poggyasz_kezeles;
    RakterZona rakter_zona;
    int fizetett_ar;                /* HUF */
    char foglalasi_kod[32];
    int foglalt;                    /* 0 = szabad, 1 = foglalt */
    FizetesiAllapot fiz_allapot;
    int vip_kupon;                  /* 1 = VIP2026 kupon hasznalva */
    int mozgaskorlatozott;          /* 1 = PRM / specialis segitseg */
    int kisgyerekes;                /* 1 = kisgyermekkel utazik */
    time_t foglalasi_ido;           /* foglalasi idobelyeg (kesoi foglalashoz) */
    SpecialisSegitsegTipus ssr_tipus;
    int becsekkolt;                 /* 0 = nem, 1 = online check-in kesz */
    time_t checkin_ido;             /* check-in idobelyeg */
    int beszallasi_szekvencia;      /* SEQ #001, #002 ... */
    char poggyasz_cimke[24];        /* pl. BAG-FRA-368-2 */
    int atfoglalva;                 /* 1 = EU 261 automatikus atfoglalassal erkezett */
    char eredeti_jarat[10];         /* eredeti jaratszam atfoglalas eseten */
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
    float allapot_szaz[ALKATRESZ_DB];   /* 0.0 - 100.0 % (100% = ujszeru) */
    float kopas_rata_ora[ALKATRESZ_DB]; /* % / h - adaptiv (EMA) kopasi sebesseg */
} AlkatreszProfil;

typedef struct
{
    PrediktivSzint szint;
    int leggyengebb_idx;                /* 0..3 AlkatreszTipus */
    float min_allapot_szaz;             /* % */
    float becsult_rul_ora;              /* h - becsult hatralevo biztonsagos uzemora */
    float egy_jarat_hiba_esely;         /* 0.0 - 1.0 */
    float ot_jarat_hiba_esely;          /* 0.0 - 1.0 */
    SzervizTipus ajanlott_szerviz;
} PrediktivElorejelzes;

typedef struct
{
    int teljesitett_utak_db;
    float munkamenet_repult_ora;    /* h */
    float munkamenet_tav_km;        /* km */
    int szallitott_utas_db;         /* fo */
    int felkinalt_hely_db;          /* fo */
    int meghibasodasok_db;
    int aog_esemenyek_db;
} GepStatisztika;

typedef struct
{
    char lajstromjel[10];
    char tipus[25];
    int max_utas;
    float ures_tomeg;               /* kg (OEW) */
    float mtow;                     /* kg */
    float fogyasztas_kg_km;         /* kg/km */
    float aktualis_tomeg;           /* kg */
    int uzemkepes;                  /* 1 = OK, 0 = AOG */
    int repulesi_orak;              /* h */
    int utolso_szerviz_ora;         /* h */
    int karbantartasig_hatra;       /* h (100 oras A-Check ciklus) */
    int utolso_c_check_ora;         /* h (utolso C-Check) */
    int c_check_hatra;              /* h (500 oras C-Check ciklus) */
    SzervizTipus aktiv_szerviz;     /* Folyamatban levo hangar-szerviz */
    time_t szerviz_vege;            /* 0 = nincs aktiv szerviz */
    float hibavaloszinuseg;         /* 0.00 - 1.00 */
    HibaTipus aktiv_hiba;
    AlkatreszProfil alkatreszek;
    GepStatisztika stat;
} Repulogep;

typedef struct
{
    int id;
    char nev[64];
    CrewRole szerep;
    char aktualis_repter[5];        /* IATA/ICAO kod (pl. "BUD", "FRA") */
    time_t utolso_szolgalat_vege;   /* Utolso muszak vege */
    time_t aktualis_fdp_kezdete;    /* Aktiv FDP kezdete; 0, ha pihenon van */
    float napi_repult_ora;          /* h */
    float heti_repult_ora;          /* h (7 napos csuszoablak) */
    float havi_repult_ora;          /* h (28 napos csuszoablak) */
    int napi_szektorok_szama;       /* db le- es felszallas az adott muszakban */
    int elerheto;                   /* 1 = aktiv, 0 = szabadsag/beteg/piheno */
} CrewMember;

typedef struct
{
    unsigned int sorszam;
    time_t idobelyeg;
    char fazis[12];                 /* KESES, FELSZALL, HIBA, HOLDING, KITERO, LANDOLAS, TOROLVE */
    char leiras[96];
} FdrEsemeny;

typedef struct
{
    int teljesitett_utak_db;
    float ossz_megtett_km;                  /* km */
    float ossz_uzemanyag_kg;                /* kg - tenyleges elegetett kerozin */
    float ossz_tervezett_uzemanyag_kg;      /* kg - alapterv szerinti kerozin */
    float utolso_tervezett_uzemanyag_kg;    /* kg */
    float utolso_tenyleges_uzemanyag_kg;    /* kg */
    float ossz_tervezett_rep_ora;           /* h */
    float ossz_tenyleges_rep_ora;           /* h */
    float utolso_tervezett_rep_ora;         /* h */
    float utolso_tenyleges_rep_ora;         /* h */
    int ossz_keses_perc;                    /* min */
    int kesesek_esetszama;
    int max_keses_perc;                     /* min */
    int keses_ok_perc[KESES_OK_DB];         /* min - bontas kesesi okonkent */
    int keses_ok_db[KESES_OK_DB];           /* db  - esetszam kesesi okonkent */
    float osszegzett_kihasznaltsag;         /* % osszeg atlagolashoz */
    int meghibasodasok_szama;
    int lemondott_jaratok_szama;
    FdrEsemeny esemenyek[FDR_ESEMENY_KAPACITAS];
    int esemeny_idx;
    int esemeny_db;
    unsigned int esemeny_ossz_db;
} RepulesiNaplo;

typedef struct
{
    char celallomas[24];
    char indulo_repter[5];
    char erkezo_repter[5];
    float tavolsag_km;              /* km - eredeti tervezett tavolsag */
    float repulesi_ido_ora;         /* h  - eredeti tervezett repulesi ido */
    float alap_fogyasztas_kg_km;    /* kg/km - gep eredeti alapfogyasztasa */
} JaratTerv;

typedef struct
{
    char jaratszam[10];
    char celallomas[24];
    time_t indulasi_ido;
    time_t tenyleges_erkezes_ido;   /* 0 = meg nem szallt le; landolaskor kitoltve */
    int alap_ar;                    /* HUF */
    Utas ulesek[SOROK][OSZLOPOK];
    int hoterkep[SOROK][OSZLOPOK];
    JaratAllapot allapot;
    float tavolsag_km;              /* km */
    float fogyasztas_kg_km;         /* kg/km */
    float ures_tomeg;               /* kg */
    float mtow;                     /* kg */
    int gep_idx;
    char lajstromjel[10];
    char gep_tipus[25];
    Varolista varolista;
    float varhato_noshow_arany;     /* pl. 0.08 = 8% */
    int max_overbooking;            /* fo */
    int karteritesi_alap;           /* HUF */
    int lemondasi_dij_bevetel;      /* HUF - megtartott lemondasi dijak */
    int visszateritett_osszeg;      /* HUF - utasoknak visszautalt jegyarak osszege (tajekoztato) */
    int lemaradt_utasok_db;         /* fo */
    int aktualis_keses_perc;        /* min - aktualis jarat kumulalt kesese */
    int eu261_keses_kifizetve;      /* 0 = nem, 1 = 180 min kuszob mar elszamolva */
    int kapuzaras_elvegezve;        /* 0 = nyitott kapu, 1 = No-Show/kapuzaras mar lefutott */
    char indulo_repter[5];          /* pl. "BUD" */
    char erkezo_repter[5];          /* pl. "FRA" */
    float repulesi_ido_ora;         /* h - tervezett repulesi ido */
    float szel_kmh;                 /* km/h: + hatszel (tailwind), - szembeszel (headwind) */
    float extra_repulesi_ido_ora;   /* h: pl. futomu holding (+0.75 h), szeltol fuggetlenul */
    int crew_ids[MAX_CREW_PER_JARAT];
    int crew_db;
    char kapu[6];                   /* pl. A01, B02, R01 */
    int kovetkezo_seq;              /* kovetkezo beszallokartya szekvenciaszam */
    JaratTerv terv;                 /* Eredeti, valtozatlan jaratterv (fordulo-reset alapja) */
    RepulesiNaplo naplo;
} Jarat;

typedef struct
{
    int tipus;                      /* 1 = foglalas, 2 = lemondas, 3 = csere */
    int jarat_idx;
    int r1, c1;
    int r2, c2;
    Utas regi_utas1;
    Utas regi_utas2;
    int volt_varolistas_behuzas;    /* 1 = lemondaskor standby kerult a helyere */
    Utas behuzott_standby;          /* A behuzott standby utas visszaallitashoz */
    int lemondasi_dij;              /* HUF - Undo eseten visszavonando dij */
    int visszateritett_osszeg;      /* HUF - Undo eseten visszavonando visszaterites */
    char leiras[128];
} UndoElem;

typedef struct
{
    UndoElem *adatok;
    int teteje;
    int kapacitas;
} UndoStack;

typedef struct
{
    int sor;
    int oszlop;
    int pont;
    int kesoi_foglalas;
    const Utas *utas;
} BeszallasElem;

typedef struct
{
    int sor;
    int oszlop;
    Utas utas;
} UtasListaElem;

typedef struct
{
    unsigned int sorszam;
    time_t idobelyeg;
    OccEsemenyTipus tipus;
    OccSulyossag sulyossag;
    char hivatkozas[16];            /* Jaratszam (pl. W6-201), lajstrom (HA-LZA) vagy #ID */
    char leiras[160];
} OccEsemeny;

typedef struct
{
    OccEsemeny elemek[OCC_NAPLO_KAPACITAS];
    int kovetkezo_idx;              /* Korpuffer irasi pozicio */
    int darab;                      /* Aktualisan tarolt elemek (max 200) */
    unsigned int osszes_sorszam;    /* Monoton sorszam a futas alatt */
    int szuneteltetve;              /* 1 = regresszios sandbox alatt nem naploz */
} OccNaplo;

/* ==================== PROTOTIPUSOK ==================== */

time_t szimMost(void);
int szimOraAktivE(void);
void szimOraBeallit(time_t t);
void szimOraElore(long masodperc);
void szimOraValosra(void);
time_t szimOraReferenciaIdo(void);
int szimKovetkezoEsemenyreUgras(const Jarat jaratok[], int jaratok_szama, const Repulogep flotta[]);
void szimOraMenu(Jarat jaratok[], int jaratok_szama, Repulogep flotta[]);

void regisztralKilepesiTisztitast(Jarat **jaratok_ptr, UndoStack *verem);
void felszabaditRendszerMemoria(void);
void pufferUrites(void);
int veletlen_szam(int min, int max);
void beolvasString(const char *uzenet, char *dest, int max_len);
int beolvasInt(const char *uzenet, int min, int max);
float beolvasFloat(const char *uzenet, float min, float max);

const char* hibaSzoveg(HibaTipus h);
const char* allapotSzoveg(JaratAllapot st);
const char* zonaSzovegRovid(RakterZona z);
const char* kezelesSzoveg(PoggyaszKezeles k);
int kiszamolKodChecksum(const char *prefix, int szam);
void generalFoglalasiKod(char *dest, size_t dest_meret, const char *prefix);
int foglalasiKodErvenyes(const char *kod);
int szabadHelyekSzama(const Jarat *j);
int jaratModosithatoE(const Jarat *j);
int utasUlhetEAzUlesbe(const Utas *u, int sor, int csendes);

int undoFoglalHelyet(UndoStack *verem, int plusz_db);
int undoPush(UndoStack *verem, UndoElem elem);
void undoVegrehajtas(UndoStack *verem, Jarat jaratok[], int jaratok_szama);
void undoNaploKiir(const UndoStack *verem);

const char* occTipusSzoveg(OccEsemenyTipus t);
const char* occSulyossagSzoveg(OccSulyossag s);
void occNaploSzuneteltet(int aktiv);
#ifdef __GNUC__
__attribute__((format(printf, 4, 5)))
#endif
void occNaploRogzit(OccEsemenyTipus tipus, OccSulyossag sulyossag, const char *hivatkozas, const char *fmt, ...);
void occNaploMegjelenit(int tipus_szuro, const char *hiv_szuro);
int occNaploExportFajlba(const char *fajlnev);
void occNaploMenu(void);

void flottaInicializalasa(Repulogep flotta[]);
void flottaSzervizAllapotFrissites(Repulogep flotta[]);
void inditKarbantartas(Repulogep *g, SzervizTipus tipus);
const char* alkatreszNev(int idx);
const char* prediktivSzintSzoveg(PrediktivSzint sz);
const char* szervizTipusSzoveg(SzervizTipus st);
void alkatreszProfilInicializalas(Repulogep flotta[]);
float alkatreszHibaKockazat(float allapot_szaz);
void kiszamolPrediktivElorejelzes(const Repulogep *g, PrediktivElorejelzes *out);
void frissitGepHibaesely(Repulogep *g);
HibaTipus sorsolHibaTipusAllapotAlapjan(const Repulogep *g);
void frissitAlkatreszKopas(Repulogep *g, float rep_ora, float terheles_arany, HibaTipus tortent_hiba);
void prediktivKarbantartasJelentes(const Repulogep flotta[]);
float jaratRepulesiIdoOra(const Jarat *j);
float szelGroundSpeedKmh(float szel_kmh);
float szelUzemanyagSzorzo(float szel_kmh);
void beallitJaratSzel(Jarat jaratok[], int jaratok_szama, int idx, float uj_szel_kmh);
int gepSzabadE(const Jarat jaratok[], int jaratok_szama, int gep_idx, time_t cel_ido, float cel_repulesi_ora, int kiveve_jarat_idx);
int szovegEgyezikCI(const char *a, const char *b);
int slotEllenorzes(const Jarat jaratok[], int jaratok_szama, time_t cel_ido, const char *celallomas, int kiveve_idx, int csendes);
time_t kovetkezoSzabadSlot(const Jarat jaratok[], int jaratok_szama, time_t kezdo_ido, const char *celallomas, int kiveve_idx);
void gepHozzarendeleseJarathoz(Jarat *j, const Repulogep flotta[], int gep_idx);
void jaratTervMentese(Jarat *j);
void jaratForduloVisszaallitas(Jarat *j, const Repulogep flotta[], time_t uj_indulasi_ido);
void jaratokInicializalasa(Jarat jaratok[], int jaratok_szama, const Repulogep flotta[]);
void ujJaratHozzaadasa(Jarat **jaratok_ptr, int *jaratok_szama_ptr, const Repulogep flotta[]);
void flottaKezeloMenu(Repulogep flotta[], Jarat jaratok[], int jaratok_szama);
void gepSpecifikacioMegtekintese(const Jarat *j, const Repulogep flotta[]);

void beallitPoggyaszAlap(Utas *u, int r_idx, int kerdezz_kezelest);
void kiszamolRakterTerheles(const Jarat *j, float akt_tomeg[4], float akt_terfogat[4], int akt_db[4]);
int rakterElhelyezPoggyasz(const Jarat *j, Utas *u, int csendes);
void kiszamolFizika(const Jarat *j, float *out_uzemanyag, float *out_ossz_tomeg, float *out_cg_x, float *out_cg_y, int *out_utas_db);
void sulypontEsUzemanyagSzamitas(const Jarat *j);
void sulypontElorejelzes(Jarat *j, int s, int c, const Utas *jelolt);
void terkepKirajzolasa(const Jarat *j);
void rakterOptimalizalas(Jarat *j);
void automatikusKiegyensulyozas(Jarat *j);

int kiszamolUlesAr(const Jarat *j, int sor, int oszlop, float poggyasz_tomeg, const char *kedvezmeny_kod);
void jegyFoglalas(Jarat *j, int jarat_idx, UndoStack *verem);
void csoportosFoglalas(Jarat *j, int jarat_idx, UndoStack *verem);
void varolistaHozzaad(Jarat *j);
int varolistaKiveszEsBeultet(Jarat *j, int target_r, int target_c, Utas *out_beultetett);
int varolistaVisszateszElejere(Jarat *j, Utas u);
void foglalasLemondas(Jarat *j, int jarat_idx, UndoStack *verem);
void ulesCsere(Jarat *j, int jarat_idx, UndoStack *verem);
int lejartFoglalasokEllenorzese(Jarat jaratok[], int jaratok_szama);
void foglalasiKodEllenorzes(Jarat jaratok[], int jaratok_szama);
void jaratokRendezeseEsSzurese(Jarat jaratok[], int jaratok_szama);

void alkalmazKesesEsDomino(Jarat jaratok[], int jaratok_szama, int forras_idx, int keses_perc, KesesOk forras_ok);
const char* kesesOkSzoveg(KesesOk ok);
#ifdef __GNUC__
__attribute__((format(printf, 3, 4)))
#endif
void fdrEsemenyRogzit(Jarat *j, const char *fazis, const char *fmt, ...);
void fdrKesesOkRogzit(Jarat *j, KesesOk ok, int perc);
float kiszamolTervezettUzemanyagKg(const Jarat *j);
void fdrReszletesJaratJelentes(const Jarat *j);
void kesesiOkokOsszesito(const Jarat jaratok[], int jaratok_szama);
void flottaKihasznaltsagJelentes(const Repulogep flotta[], const Jarat jaratok[], int jaratok_szama);
int fdrRiportExportFajlba(const char *fajlnev, const Jarat jaratok[], int jaratok_szama, const Repulogep flotta[]);
void fdrStatisztikaMenu(const Jarat jaratok[], int jaratok_szama, const Repulogep flotta[]);
void monteCarloOverbookingOptimalizalas(Jarat *j);
void noShowKezeles(Jarat *j);
void repulesSzimulator(Jarat *j, const Jarat jaratok[], int jaratok_szama, Repulogep flotta[], CrewMember roster[], int roster_db);
void hoterkepMegjelenites(const Jarat *j);
void utaslistaRendezve(const Jarat *j);
int kiszamolBeszallasiPont(const Jarat *j, int sor, const Utas *u, int *out_kesoi);
void prioritasosBeszallas(Jarat *j);
void gyorsUtasFeltoltes(Jarat *j);
void automataStresszTeszt(Jarat *j, const Jarat jaratok[], int jaratok_szama, Repulogep flotta[], CrewMember roster[], int roster_db);
unsigned int kiszamolRegressziosAlairas(const Jarat *j, const Repulogep *g, float cg_x, float cg_y, float tow, float kerozin, int utas_db);
int ellenorizInvariansok(const Jarat jaratok[], int jaratok_szama, int csendes);
void automataTesztCsomag(void);
void regressziosModMenu(void);
void dodgeMinijatek(void);
void adminMenu(Jarat **jaratok_ptr, int *jaratok_szama_ptr, UndoStack *verem, Repulogep flotta[], CrewMember roster[], int roster_db);

const char* szerepSzovegRovid(CrewRole r);
void kinyerRepterKod(const char *celallomas, char dest[5]);
void rosterInicializalasa(CrewMember roster[], int *roster_db);
int ellenorizCrewTagLegality(const CrewMember *c, const Jarat *j, int csendes);
int ellenorizCrewBeosztasLegality(const CrewMember *c, const Jarat *j, const Jarat jaratok[], int jaratok_szama, int csendes);
int autoAssignCrew(Jarat *j, const Jarat jaratok[], int jaratok_szama, CrewMember *roster, int roster_db, int csendes);
void frissitCrewJaratUtan(const Jarat *j, CrewMember *roster, int roster_db);
void szimulalIdoMulast(CrewMember *roster, int roster_db, int napok);
void crewKezeloMenu(CrewMember roster[], int roster_db, Jarat jaratok[], int jaratok_szama);

const char* ssrKodSzoveg(SpecialisSegitsegTipus ssr);
const char* ssrLeirasSzoveg(SpecialisSegitsegTipus ssr);
void generalPoggyaszCimke(char *dest, size_t dest_meret, const Jarat *j, int seq);
void beszallokartyaNyomtatasa(const Jarat *j, int r, int c, FILE *out);
void poggyaszCimkeNyomtatasa(const Jarat *j, int r, int c, FILE *out);
void beszallokartyaExportFajlba(const Jarat *j, int r, int c);
int keresUtasKodAlapjan(const Jarat jaratok[], int jaratok_szama, const char *kod, int *out_j, int *out_r, int *out_c);
int onlineCheckInVegrehajtas(Jarat *j, int r, int c);
int specialisSegitsegBeallitas(Jarat *j, int *r_io, int *c_io, SpecialisSegitsegTipus uj_ssr);
void ssrManifestKiiras(const Jarat *j);
int automatikusAtfoglalasMag(Jarat **jaratok_ptr, int *jaratok_szama_ptr, int forras_idx, const Repulogep flotta[], int enged_potjaratot, int eu261_maradekra);
void automatikusAtfoglalasInteraktiv(Jarat **jaratok_ptr, int *jaratok_szama_ptr, int forras_idx, const Repulogep flotta[]);
void utaskezelesiMenu(Jarat **jaratok_ptr, int *jaratok_szama_ptr, Repulogep flotta[]);

/* ==================== SZIMULACIOS ORA MODUL ==================== */

static int    g_szim_ora_aktiv = 0;
static time_t g_szim_ora_ido   = 0;

time_t szimMost(void)
{
    return g_szim_ora_aktiv ? g_szim_ora_ido : time(NULL);
}

int szimOraAktivE(void)
{
    return g_szim_ora_aktiv;
}

void szimOraBeallit(time_t t)
{
    g_szim_ora_ido   = t;
    g_szim_ora_aktiv = 1;
}

void szimOraElore(long masodperc)
{
    if (masodperc <= 0) return;
    if (!g_szim_ora_aktiv)
    {
        g_szim_ora_ido   = time(NULL);
        g_szim_ora_aktiv = 1;
    }
    g_szim_ora_ido += (time_t)masodperc;
}

void szimOraValosra(void)
{
    g_szim_ora_aktiv = 0;
}

time_t szimOraReferenciaIdo(void)
{
    struct tm ref;
    memset(&ref, 0, sizeof(ref));
    ref.tm_year  = 2026 - 1900;
    ref.tm_mon   = 5; /* Junius (0-tol indexelt) */
    ref.tm_mday  = 1;
    ref.tm_hour  = 10;
    ref.tm_min   = 0;
    ref.tm_sec   = 0;
    ref.tm_isdst = -1;
    return mktime(&ref);
}

int szimKovetkezoEsemenyreUgras(const Jarat jaratok[], int jaratok_szama, const Repulogep flotta[])
{
    time_t most = szimMost();
    time_t legkorabbi = 0;
    char esemeny_nev[128] = "";

    /* 1. Hangar szervizek vege */
    if (flotta != NULL)
    {
        for (int i = 0; i < FLOTTA_MERET; i++)
        {
            if (flotta[i].aktiv_szerviz != SZERVIZ_NINCS && flotta[i].szerviz_vege > most)
            {
                if (legkorabbi == 0 || flotta[i].szerviz_vege < legkorabbi)
                {
                    legkorabbi = flotta[i].szerviz_vege;
                    snprintf(esemeny_nev, sizeof(esemeny_nev), "Hangar szerviz vege (%s)", flotta[i].lajstromjel);
                }
            }
        }
    }

    /* 2. Foglalas-lejarat, kapuzaras, jaratindulas */
    for (int k = 0; k < jaratok_szama; k++)
    {
        const Jarat *j = &jaratok[k];
        if (j->allapot == LEVEGOBEN || j->allapot == LESZALLT || j->allapot == ELMARADT) continue;

        if (!j->kapuzaras_elvegezve)
        {
            for (int r = 0; r < SOROK; r++)
            {
                for (int c = 0; c < OSZLOPOK; c++)
                {
                    const Utas *u = &j->ulesek[r][c];
                    if (u->foglalt && u->fiz_allapot == FIZETESRE_VAR && u->foglalasi_ido > 0)
                    {
                        time_t lejarat = u->foglalasi_ido + FOGLALAS_LEJARAT_MP;
                        if (lejarat > most && (legkorabbi == 0 || lejarat < legkorabbi))
                        {
                            legkorabbi = lejarat;
                            snprintf(esemeny_nev, sizeof(esemeny_nev), "Foglalas lejarata (%s, %s)", j->jaratszam, u->nev);
                        }
                    }
                }
            }

            time_t kapuzaras = j->indulasi_ido - GATE_CLOSED_MP + 1;
            if (kapuzaras > most && (legkorabbi == 0 || kapuzaras < legkorabbi))
            {
                legkorabbi = kapuzaras;
                snprintf(esemeny_nev, sizeof(esemeny_nev), "Kapuzaras (%s)", j->jaratszam);
            }
        }

        if (j->indulasi_ido > most && (legkorabbi == 0 || j->indulasi_ido < legkorabbi))
        {
            legkorabbi = j->indulasi_ido;
            snprintf(esemeny_nev, sizeof(esemeny_nev), "Jarat indulasa (%s)", j->jaratszam);
        }
    }

    if (legkorabbi == 0)
    {
        printf("[SZIM ORA] Nincs kovetkezo jovobeli esemeny a rendszerben.\n");
        return 0;
    }

    long ugras_mp = (long)difftime(legkorabbi, most);
    szimOraBeallit(legkorabbi);
    struct tm t_uj = *localtime(&legkorabbi);
    printf("[SZIM ORA] Ugras -> %02d:%02d:%02d (+%ld min %02ld s) | Esemeny: %s\n",
           t_uj.tm_hour, t_uj.tm_min, t_uj.tm_sec, ugras_mp / 60, ugras_mp % 60, esemeny_nev);
    return 1;
}

void szimOraMenu(Jarat jaratok[], int jaratok_szama, Repulogep flotta[])
{
    while (1)
    {
        lejartFoglalasokEllenorzese(jaratok, jaratok_szama);
        flottaSzervizAllapotFrissites(flotta);

        time_t most = szimMost();
        struct tm t = *localtime(&most);

        printf("\n======================= SZIMULACIOS ORA VEZERLO =======================\n");
        printf(" Aktualis ido: %04d-%02d-%02d %02d:%02d:%02d [%s]\n",
               t.tm_year + 1900, t.tm_mon + 1, t.tm_mday,
               t.tm_hour, t.tm_min, t.tm_sec,
               szimOraAktivE() ? "SZIMULALT" : "VALOS RENDSZERORA");
        printf("-----------------------------------------------------------------------\n");
        printf("  1. Elore +15 perc (900 s - foglalas-lejarat teszt)\n");
        printf("  2. Elore +1 ora (3600 s)\n");
        printf("  3. Egyedi idoleptetes (1 - 1440 perc)\n");
        printf("  4. Ugras a kovetkezo esemenyre (lejarat / kapuzaras / hangar / indulas)\n");
        printf("  5. Visszaallas valos rendszerorara\n");
        printf("  6. Vissza a fomenube\n");
        printf("=======================================================================\n");

        int op = beolvasInt("Valasztas (1-6): ", 1, 6);
        if (op == 6) break;

        if (op == 1)      szimOraElore(15 * 60);
        else if (op == 2) szimOraElore(60 * 60);
        else if (op == 3)
        {
            int perc = beolvasInt("Hany percet ugorjunk elore? (1 - 1440): ", 1, 1440);
            szimOraElore((long)perc * 60L);
        }
        else if (op == 4) szimKovetkezoEsemenyreUgras(jaratok, jaratok_szama, flotta);
        else if (op == 5)
        {
            szimOraValosra();
            printf("[SZIM ORA] Valos rendszerora visszaallitva.\n");
        }
    }
}

/* ==================== ALAP SEGEDFUGGVENYEK ==================== */

int veletlen_szam(int min, int max)
{
    if (max <= min) return min;
    return min + rand() % (max - min + 1);
}

static Jarat **g_cleanup_jaratok = NULL;
static UndoStack *g_cleanup_undo = NULL;

void felszabaditRendszerMemoria(void)
{
    if (g_cleanup_jaratok != NULL)
    {
        if (*g_cleanup_jaratok != NULL)
        {
            free(*g_cleanup_jaratok);
            *g_cleanup_jaratok = NULL;
        }
        g_cleanup_jaratok = NULL;
    }
    if (g_cleanup_undo != NULL)
    {
        if (g_cleanup_undo->adatok != NULL)
        {
            free(g_cleanup_undo->adatok);
            g_cleanup_undo->adatok = NULL;
        }
        g_cleanup_undo->teteje = -1;
        g_cleanup_undo->kapacitas = 0;
        g_cleanup_undo = NULL;
    }
}

void regisztralKilepesiTisztitast(Jarat **jaratok_ptr, UndoStack *verem)
{
    g_cleanup_jaratok = jaratok_ptr;
    g_cleanup_undo = verem;
    atexit(felszabaditRendszerMemoria);
}

static void kezelEofKilepes(void)
{
    printf("\n[EOF] A bemenet veget ert — szabalyos leallitas.\n");
    fflush(stdout);
    exit(EXIT_SUCCESS);
}

void pufferUrites(void)
{
    int ch;
    while ((ch = getchar()) != '\n' && ch != EOF) { }
}

static void beolvasSor(const char *uzenet, char *buffer, size_t meret)
{
    printf("%s", uzenet);
    fflush(stdout);
    if (fgets(buffer, (int)meret, stdin) == NULL)
    {
        kezelEofKilepes();
    }
    if (strchr(buffer, '\n') == NULL && !feof(stdin))
    {
        pufferUrites();
    }
}

void beolvasString(const char *uzenet, char *dest, int max_len)
{
    char sor[256];
    char fmt[16];
    snprintf(fmt, sizeof(fmt), "%%%ds", max_len - 1);

    while (1)
    {
        beolvasSor(uzenet, sor, sizeof(sor));
        if (sscanf(sor, fmt, dest) == 1)
        {
            return;
        }
        printf("[!] Hiba: Ures bemenet, adjon meg egy szoveget!\n");
    }
}

int beolvasInt(const char *uzenet, int min, int max)
{
    char sor[128];
    while (1)
    {
        beolvasSor(uzenet, sor, sizeof(sor));

        char *p = sor;
        while (*p != '\0' && isspace((unsigned char)*p)) p++;

        if (*p != '\0')
        {
            errno = 0;
            char *endptr = NULL;
            long val = strtol(p, &endptr, 10);
            while (*endptr != '\0' && isspace((unsigned char)*endptr)) endptr++;

            if (errno == 0 && *endptr == '\0' && val >= min && val <= max)
            {
                return (int)val;
            }
        }
        printf("[!] Hiba: Adjon meg egy egesz szamot %d es %d kozott!\n", min, max);
    }
}

float beolvasFloat(const char *uzenet, float min, float max)
{
    char sor[128];
    while (1)
    {
        beolvasSor(uzenet, sor, sizeof(sor));

        char *p = sor;
        while (*p != '\0' && isspace((unsigned char)*p)) p++;

        if (*p != '\0')
        {
            errno = 0;
            char *endptr = NULL;
            float val = strtof(p, &endptr);
            while (*endptr != '\0' && isspace((unsigned char)*endptr)) endptr++;

            if (errno == 0 && *endptr == '\0' && isfinite(val) && val >= min && val <= max)
            {
                return val;
            }
        }
        printf("[!] Hiba: Adjon meg egy valos szamot %.1f es %.1f kozott!\n", min, max);
    }
}

const char* hibaSzoveg(HibaTipus h)
{
    switch (h)
    {
    case HIBA_NINCS:
        return "NINCS (OK)";
    case HIBA_HIDRAULIKAI:
        return "HIDRAULIKA";
    case HIBA_HAJTOMU:
        return "HAJTOMU";
    case HIBA_FUTOMU:
        return "FUTOMU";
    case HIBA_ELEKTRONIKAI:
        return "ELEKTRONIKA";
    default:
        return "ISMERETLEN";
    }
}

const char* allapotSzoveg(JaratAllapot st)
{
    switch (st)
    {
    case TERVEZETT:
        return "TERVEZETT";
    case BESZALLAS:
        return "BESZALLAS";
    case KESIK:
        return "KESIK";
    case LEVEGOBEN:
        return "LEVEGOBEN";
    case LESZALLT:
        return "LESZALLT";
    case ELMARADT:
        return "ELMARADT";
    default:
        return "ISMERETLEN";
    }
}

const char* zonaSzovegRovid(RakterZona z)
{
    switch (z)
    {
    case ZONA_KEZIPOGGYASZ:
        return "KABIN";
    case ZONA_ELSO_FWD:
        return "1-FWD";
    case ZONA_HATSO_AFT:
        return "2-AFT";
    case ZONA_BULK_SPEC:
        return "3-BULK";
    default:
        return "N/A";
    }
}

const char* kezelesSzoveg(PoggyaszKezeles k)
{
    switch (k)
    {
    case KEZELES_NORMAL:
        return "Normal";
    case KEZELES_TOREKENY:
        return "Torekeny";
    case KEZELES_TULMERETES:
        return "Tulmeretes";
    default:
        return "Ismeretlen";
    }
}

/* Sulyozott modulo-10 ellenorzo szamjegy (ulescsere eseten is ervenyes marad) */
int kiszamolKodChecksum(const char *prefix, int szam)
{
    int osszeg = 0;
    for (int i = 0; prefix[i] != '\0'; i++)
    {
        osszeg += (int)(unsigned char)prefix[i] * (i + 1);
    }
    int d1 = (szam / 100) % 10;
    int d2 = (szam / 10) % 10;
    int d3 = szam % 10;
    osszeg += d1 * 3 + d2 * 7 + d3 * 9;
    return osszeg % 10;
}

void generalFoglalasiKod(char *dest, size_t dest_meret, const char *prefix)
{
    static unsigned int kod_szamlalo = 0;
    int szam = 100 + (int)(kod_szamlalo % 900U);
    kod_szamlalo++;
    int chk = kiszamolKodChecksum(prefix, szam);
    snprintf(dest, dest_meret, "%s-%03d-%d", prefix, szam, chk);
}

int foglalasiKodErvenyes(const char *kod)
{
    if (kod == NULL) return 0;

    char prefix[8];
    int szam = 0;
    int chk = -1;
    char extra = '\0';

    if (sscanf(kod, "%7[^-]-%d-%d%c", prefix, &szam, &chk, &extra) != 3)
    {
        return 0;
    }

    if (strcmp(prefix, "BK") != 0 &&
            strcmp(prefix, "CS") != 0 &&
            strcmp(prefix, "WL") != 0 &&
            strcmp(prefix, "OB") != 0 &&
            strcmp(prefix, "TST") != 0)
    {
        return 0;
    }

    if (szam < 100 || szam > 999 || chk < 0 || chk > 9)
    {
        return 0;
    }

    char vissza[32];
    snprintf(vissza, sizeof(vissza), "%s-%03d-%d", prefix, szam, chk);
    if (strcmp(kod, vissza) != 0)
    {
        return 0;
    }

    return (chk == kiszamolKodChecksum(prefix, szam)) ? 1 : 0;
}

int szabadHelyekSzama(const Jarat *j)
{
    int szabad = 0;
    for (int r = 0; r < SOROK; r++)
    {
        for (int c = 0; c < OSZLOPOK; c++)
        {
            if (!j->ulesek[r][c].foglalt) szabad++;
        }
    }
    return szabad;
}

/* Ellenorzi, hogy a jarat nyitott-e foglalasi/modositasi muveletre (Allapot + 30 perces Gate Closed) */
int jaratModosithatoE(const Jarat *j)
{
    if (j->allapot == LEVEGOBEN || j->allapot == LESZALLT || j->allapot == ELMARADT)
    {
        printf("[!] MUVELET MEGTAGADVA: A(z) %s jarat allapota [%s], mar nem modosithato!\n",
               j->jaratszam, allapotSzoveg(j->allapot));
        return 0;
    }

    if (j->kapuzaras_elvegezve)
    {
        printf("[!] KAPUZARAS LEZARVA: A(z) %s jarat kapuzarasa (No-Show/Overbooking) mar lefutott, nem modosithato!\n",
               j->jaratszam);
        return 0;
    }

    double hatra_mp = difftime(j->indulasi_ido, szimMost());
    if (hatra_mp < (double)GATE_CLOSED_MP)
    {
        double perc = (hatra_mp > 0.0) ? (hatra_mp / 60.0) : 0.0;
        printf("[!] KAPUZARAS (GATE CLOSED): A(z) %s jarat indulasig %.0f perc van hatra (30 perces zaras)!\n",
               j->jaratszam, perc);
        return 0;
    }
    return 1;
}

/* Kozos veszkijarati (5. sor) biztonsagi szabaly-ellenorzo:
 * Minden foglalas, ulescsere es standby-beultetes ezt hasznalja.
 * Visszateres: 1 = szabalyos, 0 = tiltott.
 */
int utasUlhetEAzUlesbe(const Utas *u, int sor, int csendes)
{
    if (u == NULL) return 0;

    if (sor == EXIT_ROW_IDX)
    {
        const char *nev = (u->nev[0] != '\0') ? u->nev : "Az utas";
        if (u->eletkor < EXIT_ROW_MIN_KOR)
        {
            if (!csendes)
                printf("[!] BIZTONSAGI SZABALY: %s (%d ev) nem ulhet a(z) %d. sorba (Veszkijarat, min. %d ev)!\n",
                       nev, u->eletkor, EXIT_ROW_IDX + 1, EXIT_ROW_MIN_KOR);
            return 0;
        }
        if (u->kisgyerekes)
        {
            if (!csendes)
                printf("[!] BIZTONSAGI SZABALY: %s (kisgyermekkel utazik) nem ulhet a(z) %d. sorba (Veszkijarat)!\n",
                       nev, EXIT_ROW_IDX + 1);
            return 0;
        }
        if (u->mozgaskorlatozott || u->ssr_tipus != SSR_NINCS)
        {
            if (!csendes)
                printf("[!] BIZTONSAGI SZABALY: %s (PRM / SSR: %s) nem ulhet a(z) %d. sorba (Veszkijarat)!\n",
                       nev, ssrKodSzoveg(u->ssr_tipus), EXIT_ROW_IDX + 1);
            return 0;
        }
    }
    return 1;
}

/* ==================== UNDO VEREM ==================== */

int undoFoglalHelyet(UndoStack *verem, int plusz_db)
{
    if (verem == NULL || plusz_db <= 0) return 0;
    int szukseges = verem->teteje + 1 + plusz_db;
    if (szukseges <= verem->kapacitas) return 1;

    int uj_kap = (verem->kapacitas == 0) ? UNDO_KAPACITAS : verem->kapacitas;
    while (uj_kap < szukseges)
    {
        uj_kap *= 2;
    }

    UndoElem *uj_tomb = (UndoElem *)realloc(verem->adatok, (size_t)uj_kap * sizeof(UndoElem));
    if (uj_tomb == NULL)
    {
        printf("[HIBA] Az Undo verem bovitese sikertelen! A muvelet megszakitva.\n");
        return 0;
    }
    verem->adatok = uj_tomb;
    verem->kapacitas = uj_kap;
    return 1;
}

int undoPush(UndoStack *verem, UndoElem elem)
{
    if (!undoFoglalHelyet(verem, 1))
    {
        return 0;
    }
    verem->adatok[++verem->teteje] = elem;
    return 1;
}


void undoVegrehajtas(UndoStack *verem, Jarat jaratok[], int jaratok_szama)
{
    if (verem->teteje < 0)
    {
        printf("\n[UNDO] Nincs visszavonhato muvelet a veremben.\n");
        return;
    }

    UndoElem e = verem->adatok[verem->teteje];
    if (e.jarat_idx < 0 || e.jarat_idx >= jaratok_szama)
    {
        verem->teteje--;
        printf("[UNDO] Ervenytelen jarat-hivatkozas a visszavonasnal.\n");
        return;
    }

    Jarat *j = &jaratok[e.jarat_idx];
    if (!jaratModosithatoE(j))
    {
        printf("[UNDO] A visszavonas sikertelen, mert a jarat mar lezarult.\n");
        return;
    }

    verem->teteje--;

    if (e.tipus == 1)
    {
        j->ulesek[e.r1][e.c1] = e.regi_utas1;
        printf("\n[UNDO OK] Foglalas visszavonva (%s): %s\n", j->jaratszam, e.leiras);
    }
    else if (e.tipus == 2)
    {
        if (e.volt_varolistas_behuzas)
        {
            if (varolistaVisszateszElejere(j, e.behuzott_standby))
            {
                printf("\n[UNDO - VAROLISTA] %s (%s) visszakerult a standby varolista elejere!\n",
                       e.behuzott_standby.nev, e.behuzott_standby.foglalasi_kod);
            }
            else
            {
                printf("\n[UNDO FIGYELEM] A varolista megtelt, %s nem fert vissza a sorba!\n",
                       e.behuzott_standby.nev);
            }
        }
        if (e.lemondasi_dij > 0)
        {
            j->lemondasi_dij_bevetel -= e.lemondasi_dij;
            if (j->lemondasi_dij_bevetel < 0) j->lemondasi_dij_bevetel = 0;
            printf("[UNDO - PENZUGY] %d HUF lemondasi dij visszakonyvelve.\n", e.lemondasi_dij);
        }
        if (e.visszateritett_osszeg > 0)
        {
            j->visszateritett_osszeg -= e.visszateritett_osszeg;
            if (j->visszateritett_osszeg < 0) j->visszateritett_osszeg = 0;
            printf("[UNDO - PENZUGY] %d HUF visszaterites sztornozva.\n", e.visszateritett_osszeg);
        }
        j->ulesek[e.r1][e.c1] = e.regi_utas1;
        printf("[UNDO OK] Lemondas visszavonva (%s): %s\n", j->jaratszam, e.leiras);
    }
    else if (e.tipus == 3)
    {
        j->ulesek[e.r1][e.c1] = e.regi_utas1;
        j->ulesek[e.r2][e.c2] = e.regi_utas2;
        printf("\n[UNDO OK] Ulescsere/athelyezes visszavonva (%s): %s\n", j->jaratszam, e.leiras);
    }
    sulypontEsUzemanyagSzamitas(j);
}

void undoNaploKiir(const UndoStack *verem)
{
    printf("\n=== UNDO / VISSZAVONASI NAPLO (%d elem) ===\n", verem->teteje + 1);
    if (verem->teteje < 0)
    {
        printf("  (Ures - meg nem tortent rogzitett foglalasi/lemondasi muvelet.)\n");
        return;
    }
    for (int i = verem->teteje; i >= 0; i--)
    {
        const char *tip = (verem->adatok[i].tipus == 1) ? "FOGLALAS" :
                          (verem->adatok[i].tipus == 2) ? "LEMONDAS" : "ULESCSERE";
        printf("  #%02d [%-9s] %s%s\n", i + 1, tip, verem->adatok[i].leiras,
               verem->adatok[i].volt_varolistas_behuzas ? " (+Standby visszatoltheto)" : "");
    }
}

/* ==================== KOZPONTI OCC ESEMENYNAPLO ==================== */

static OccNaplo g_occ_naplo = { {{0}}, 0, 0, 0U, 0 };

const char* occTipusSzoveg(OccEsemenyTipus t)
{
    switch (t)
    {
    case OCC_KESES:
        return "KESES";
    case OCC_HIBA:
        return "HIBA";
    case OCC_KITERO:
        return "KITERO";
    case OCC_SZEMELYZET:
        return "CREW";
    case OCC_KARBANTARTAS:
        return "MRO";
    case OCC_UTAS:
        return "PAX";
    default:
        return "EGYEB";
    }
}

const char* occSulyossagSzoveg(OccSulyossag s)
{
    switch (s)
    {
    case OCC_INFO:
        return "INFO";
    case OCC_WARN:
        return "WARN";
    case OCC_CRIT:
        return "CRIT";
    default:
        return "INFO";
    }
}

void occNaploSzuneteltet(int aktiv)
{
    g_occ_naplo.szuneteltetve = (aktiv != 0) ? 1 : 0;
}

void occNaploRogzit(OccEsemenyTipus tipus, OccSulyossag sulyossag, const char *hivatkozas, const char *fmt, ...)
{
    if (g_occ_naplo.szuneteltetve) return;

    OccEsemeny *e = &g_occ_naplo.elemek[g_occ_naplo.kovetkezo_idx];
    g_occ_naplo.osszes_sorszam++;

    e->sorszam   = g_occ_naplo.osszes_sorszam;
    e->idobelyeg = szimMost();
    e->tipus     = tipus;
    e->sulyossag = sulyossag;

    if (hivatkozas != NULL && hivatkozas[0] != '\0')
    {
        snprintf(e->hivatkozas, sizeof(e->hivatkozas), "%s", hivatkozas);
    }
    else
    {
        snprintf(e->hivatkozas, sizeof(e->hivatkozas), "RENDSZER");
    }

    va_list args;
    va_start(args, fmt);
    vsnprintf(e->leiras, sizeof(e->leiras), fmt, args);
    va_end(args);

    g_occ_naplo.kovetkezo_idx = (g_occ_naplo.kovetkezo_idx + 1) % OCC_NAPLO_KAPACITAS;
    if (g_occ_naplo.darab < OCC_NAPLO_KAPACITAS)
    {
        g_occ_naplo.darab++;
    }
}

static int szovegTartalmazCI(const char *szoveg, const char *minta)
{
    if (minta == NULL || minta[0] == '\0') return 1;
    size_t m_len = strlen(minta);
    for (size_t i = 0; szoveg[i] != '\0'; i++)
    {
        size_t j = 0;
        while (j < m_len && szoveg[i + j] != '\0' &&
                tolower((unsigned char)szoveg[i + j]) == tolower((unsigned char)minta[j]))
        {
            j++;
        }
        if (j == m_len) return 1;
    }
    return 0;
}

void occNaploMegjelenit(int tipus_szuro, const char *hiv_szuro)
{
    printf("\n============================================== KOZPONTI OCC ESEMENYNAPLO ==============================================\n");
    printf(" Tarolt bejegyzesek: %d / %d (Osszes rogzitett esemeny: %u)\n",
           g_occ_naplo.darab, OCC_NAPLO_KAPACITAS, g_occ_naplo.osszes_sorszam);
    printf("-----------------------------------------------------------------------------------------------------------------------\n");
    printf(" #    | Idobelyeg           | Szint | Tipus  | Hivatkozas | Esemeny leirasa\n");
    printf("------+---------------------+-------+--------+------------+------------------------------------------------------------\n");

    if (g_occ_naplo.darab == 0)
    {
        printf(" (Az OCC esemenynaplo meg ures.)\n");
        printf("=======================================================================================================================\n");
        return;
    }

    int kezdo_idx = (g_occ_naplo.darab == OCC_NAPLO_KAPACITAS) ? g_occ_naplo.kovetkezo_idx : 0;
    int megjelenitett = 0;

    for (int i = 0; i < g_occ_naplo.darab; i++)
    {
        int idx = (kezdo_idx + i) % OCC_NAPLO_KAPACITAS;
        const OccEsemeny *e = &g_occ_naplo.elemek[idx];

        if (tipus_szuro >= 0 && (int)e->tipus != tipus_szuro) continue;
        if (hiv_szuro != NULL && hiv_szuro[0] != '\0' &&
                !szovegTartalmazCI(e->hivatkozas, hiv_szuro) &&
                !szovegTartalmazCI(e->leiras, hiv_szuro))
        {
            continue;
        }

        struct tm *t_ptr = localtime(&e->idobelyeg);
        char ido_str[24];
        if (t_ptr != NULL)
            strftime(ido_str, sizeof(ido_str), "%Y-%m-%d %H:%M:%S", t_ptr);
        else
            strcpy(ido_str, "N/A");

        printf(" %4u | %-19s | %-5s | %-6s | %-10s | %s\n",
               e->sorszam, ido_str,
               occSulyossagSzoveg(e->sulyossag),
               occTipusSzoveg(e->tipus),
               e->hivatkozas, e->leiras);
        megjelenitett++;
    }

    if (megjelenitett == 0)
    {
        printf(" (Nincs a szuresi felteteleknek megfelelo bejegyzes.)\n");
    }
    printf("=======================================================================================================================\n");
}

int occNaploExportFajlba(const char *fajlnev)
{
    FILE *fp = fopen(fajlnev, "w");
    if (fp == NULL)
    {
        printf("[HIBA] Nem sikerult megnyitni a fajlt irasra: %s\n", fajlnev);
        return 0;
    }

    fprintf(fp, "=== KOZPONTI OCC ESEMENYNAPLO (Tarolt: %d / Osszes: %u) ===\n",
            g_occ_naplo.darab, g_occ_naplo.osszes_sorszam);
    fprintf(fp, "Sorszam;Idobelyeg;Szint;Tipus;Hivatkozas;Leiras\n");

    int kezdo_idx = (g_occ_naplo.darab == OCC_NAPLO_KAPACITAS) ? g_occ_naplo.kovetkezo_idx : 0;
    for (int i = 0; i < g_occ_naplo.darab; i++)
    {
        int idx = (kezdo_idx + i) % OCC_NAPLO_KAPACITAS;
        const OccEsemeny *e = &g_occ_naplo.elemek[idx];
        struct tm *t_ptr = localtime(&e->idobelyeg);
        char ido_str[24];
        if (t_ptr != NULL)
            strftime(ido_str, sizeof(ido_str), "%Y-%m-%d %H:%M:%S", t_ptr);
        else
            strcpy(ido_str, "N/A");

        fprintf(fp, "%u;%s;%s;%s;%s;%s\n",
                e->sorszam, ido_str,
                occSulyossagSzoveg(e->sulyossag),
                occTipusSzoveg(e->tipus),
                e->hivatkozas, e->leiras);
    }

    fclose(fp);
    printf("[OK] OCC esemenynaplo exportalva: %s (%d bejegyzes)\n", fajlnev, g_occ_naplo.darab);
    return 1;
}

void occNaploMenu(void)
{
    while (1)
    {
        printf("\n================== KOZPONTI OCC ESEMENYNAPLO (%d / %d bejegyzes) ==================\n",
               g_occ_naplo.darab, OCC_NAPLO_KAPACITAS);
        printf("  1. Teljes esemenynaplo megtekintese (idorendben)\n");
        printf("  2. Szures kategoria szerint (KESES / HIBA / KITERO / CREW / MRO)\n");
        printf("  3. Kereses jaratszam, lajstromjel vagy kulcsszo alapjan\n");
        printf("  4. Exportalas fajlba (occ_esemenynaplo.log)\n");
        printf("  5. Vissza az Admin menube\n");
        printf("===================================================================================\n");

        int op = beolvasInt("Valasztas (1-5): ", 1, 5);
        if (op == 5) break;

        if (op == 1)
        {
            occNaploMegjelenit(-1, NULL);
        }
        else if (op == 2)
        {
            printf("  Kategoriak: 0=KESES | 1=HIBA | 2=KITERO | 3=CREW | 4=MRO | 5=PAX\n");
            int kat = beolvasInt("Kategoria (0-5): ", 0, 5);
            occNaploMegjelenit(kat, NULL);
        }
        else if (op == 3)
        {
            char keres[32];
            beolvasString("Keresendo hivatkozas/kulcsszo (pl. W6-201, HA-LZA, MAYDAY): ", keres, (int)sizeof(keres));
            occNaploMegjelenit(-1, keres);
        }
        else if (op == 4)
        {
            occNaploExportFajlba("occ_esemenynaplo.log");
        }
    }
}

/* ==================== FLOTTA ES MRO MODUL ==================== */

const char* alkatreszNev(int idx)
{
    switch (idx)
    {
    case ALK_HIDRAULIKA:
        return "Hidraulika";
    case ALK_HAJTOMU:
        return "Hajtomu";
    case ALK_FUTOMU:
        return "Futomu";
    case ALK_ELEKTRONIKA:
        return "Elektronika";
    default:
        return "Ismeretlen";
    }
}

const char* prediktivSzintSzoveg(PrediktivSzint sz)
{
    switch (sz)
    {
    case PRED_OK:
        return "OK (ZOLD)";
    case PRED_FIGYELES:
        return "FIGYELES";
    case PRED_AJANLOTT:
        return "AJANLOTT";
    case PRED_KRITIKUS:
        return "KRITIKUS!";
    default:
        return "ISMERETLEN";
    }
}

const char* szervizTipusSzoveg(SzervizTipus st)
{
    switch (st)
    {
    case SZERVIZ_PREDIKTIV:
        return "PREDIKTIV CSERE";
    case SZERVIZ_A_CHECK:
        return "A-CHECK";
    case SZERVIZ_C_CHECK:
        return "C-CHECK";
    default:
        return "NINCS";
    }
}

/* Nemlinearis egyeni alkatresz-kockazat egy jaratra:
 * 0-100% kozott vegig negyzetesen no a kopassal, 35% alatt extra kritikus taggal (max 65%). */
float alkatreszHibaKockazat(float allapot_szaz)
{
    if (allapot_szaz > 100.0f) allapot_szaz = 100.0f;
    if (allapot_szaz < 0.0f)   allapot_szaz = 0.0f;

    float kopas = (100.0f - allapot_szaz) / 100.0f;
    float kockazat = 0.001f + 0.07f * kopas * kopas;
    if (allapot_szaz < 35.0f)
    {
        float deficit = (35.0f - allapot_szaz) / 35.0f;
        kockazat += 0.20f * deficit * deficit;
    }
    if (kockazat > 0.65f) kockazat = 0.65f;
    return kockazat;
}

void kiszamolPrediktivElorejelzes(const Repulogep *g, PrediktivElorejelzes *out)
{
    if (g == NULL || out == NULL) return;

    float tuleles_esely = 1.0f;
    int leggyengebb = 0;
    float min_allapot = 101.0f;
    float min_rul = 9999.0f;

    for (int i = 0; i < ALKATRESZ_DB; i++)
    {
        float h = g->alkatreszek.allapot_szaz[i];
        float rata = g->alkatreszek.kopas_rata_ora[i];
        if (rata < 0.15f) rata = 0.15f;

        float r_i = alkatreszHibaKockazat(h);
        tuleles_esely *= (1.0f - r_i);

        float rul_i = (h > PREDIKTIV_KRITIKUS_SZAZ) ? ((h - PREDIKTIV_KRITIKUS_SZAZ) / rata) : 0.0f;
        if (rul_i < min_rul)
        {
            min_rul = rul_i;
            leggyengebb = i;
        }
        if (h < min_allapot)
        {
            min_allapot = h;
        }
    }

    int c_ota = C_CHECK_CIKLUS_ORA - g->c_check_hatra;
    if (c_ota < 0) c_ota = 0;
    float kor_kockazat = 0.002f + ((float)c_ota / (float)C_CHECK_CIKLUS_ORA) * 0.015f;
    tuleles_esely *= (1.0f - kor_kockazat);

    float p1 = 1.0f - tuleles_esely;
    if (p1 < 0.005f) p1 = 0.005f;
    if (p1 > 0.85f) p1 = 0.85f;

    float p5 = 1.0f - powf(1.0f - p1, (float)PREDIKTIV_HORIZONT_UT);

    out->leggyengebb_idx      = leggyengebb;
    out->min_allapot_szaz     = min_allapot;
    out->becsult_rul_ora      = min_rul;
    out->egy_jarat_hiba_esely = p1;
    out->ot_jarat_hiba_esely  = p5;

    if (!g->uzemkepes || g->aktiv_hiba != HIBA_NINCS ||
            min_allapot <= PREDIKTIV_KRITIKUS_SZAZ || p1 >= 0.18f || min_rul <= 5.0f)
    {
        out->szint = PRED_KRITIKUS;
    }
    else if (min_allapot <= PREDIKTIV_AJANLOTT_SZAZ || p1 >= 0.10f || min_rul <= 15.0f)
    {
        out->szint = PRED_AJANLOTT;
    }
    else if (min_allapot <= 65.0f || p1 >= 0.05f || min_rul <= 25.0f)
    {
        out->szint = PRED_FIGYELES;
    }
    else
    {
        out->szint = PRED_OK;
    }

    if (g->c_check_hatra <= 20)
    {
        out->ajanlott_szerviz = SZERVIZ_C_CHECK;
    }
    else if (g->karbantartasig_hatra <= 10)
    {
        out->ajanlott_szerviz = SZERVIZ_A_CHECK;
    }
    else if (out->szint == PRED_KRITIKUS || out->szint == PRED_AJANLOTT)
    {
        int gyenge_db = 0;
        for (int i = 0; i < ALKATRESZ_DB; i++)
        {
            if (g->alkatreszek.allapot_szaz[i] < 55.0f) gyenge_db++;
        }
        out->ajanlott_szerviz = (gyenge_db >= 3) ? SZERVIZ_A_CHECK : SZERVIZ_PREDIKTIV;
    }
    else
    {
        out->ajanlott_szerviz = SZERVIZ_NINCS;
    }
}

void frissitGepHibaesely(Repulogep *g)
{
    if (g == NULL) return;
    PrediktivElorejelzes pred;
    kiszamolPrediktivElorejelzes(g, &pred);
    g->hibavaloszinuseg = pred.egy_jarat_hiba_esely;
}

HibaTipus sorsolHibaTipusAllapotAlapjan(const Repulogep *g)
{
    if (g == NULL) return (HibaTipus)veletlen_szam(1, 4);

    float sulyok[ALKATRESZ_DB];
    float osszeg = 0.0f;
    for (int i = 0; i < ALKATRESZ_DB; i++)
    {
        sulyok[i] = alkatreszHibaKockazat(g->alkatreszek.allapot_szaz[i]);
        osszeg += sulyok[i];
    }
    if (osszeg <= 0.0f) return (HibaTipus)veletlen_szam(1, 4);

    float cel = ((float)rand() / ((float)RAND_MAX + 1.0f)) * osszeg;
    float halmozott = 0.0f;
    for (int i = 0; i < ALKATRESZ_DB; i++)
    {
        halmozott += sulyok[i];
        if (cel <= halmozott)
        {
            return (HibaTipus)(i + 1);
        }
    }
    return HIBA_ELEKTRONIKAI;
}

void frissitAlkatreszKopas(Repulogep *g, float rep_ora, float terheles_arany, HibaTipus tortent_hiba)
{
    if (g == NULL) return;
    if (rep_ora < 0.5f) rep_ora = 0.5f;
    if (terheles_arany < 0.5f) terheles_arany = 0.5f;
    if (terheles_arany > 1.2f) terheles_arany = 1.2f;

    const float alap_kopas[ALKATRESZ_DB]   = { 1.10f, 0.90f, 1.35f, 0.70f };
    const float ciklus_kopas[ALKATRESZ_DB] = { 0.40f, 0.30f, 1.20f, 0.20f };

    for (int i = 0; i < ALKATRESZ_DB; i++)
    {
        float szoras = 0.85f + ((float)veletlen_szam(0, 30) / 100.0f);
        float kopas = (alap_kopas[i] * rep_ora + ciklus_kopas[i]) * terheles_arany * szoras;

        if ((int)tortent_hiba == i + 1)
        {
            kopas += 22.0f; /* Meghibasodas miatti extra karosodas */
        }

        g->alkatreszek.allapot_szaz[i] -= kopas;
        if (g->alkatreszek.allapot_szaz[i] < 0.0f) g->alkatreszek.allapot_szaz[i] = 0.0f;

        float mert_rata = kopas / rep_ora;
        if (mert_rata > 8.0f) mert_rata = 8.0f;
        g->alkatreszek.kopas_rata_ora[i] = 0.55f * g->alkatreszek.kopas_rata_ora[i] + 0.45f * mert_rata;
    }

    frissitGepHibaesely(g);
}

void alkatreszProfilInicializalas(Repulogep flotta[])
{
    /* { Hidraulika %, Hajtomu %, Futomu %, Elektronika % } */
    const float kezdo_allapot[FLOTTA_MERET][ALKATRESZ_DB] =
    {
        { 84.0f, 88.0f, 79.0f, 91.0f }, /* HA-LZA: OK */
        { 64.0f, 71.0f, 52.0f, 78.0f }, /* HA-LZB: futomu AJANLOTT szinten */
        { 36.0f, 62.0f, 41.0f, 68.0f }, /* HA-LZC: hidraulika + futomu KRITIKUS */
        { 90.0f, 92.0f, 86.0f, 89.0f }, /* HA-LZD: OK */
        { 94.0f, 96.0f, 92.0f, 95.0f }, /* HA-LZE: ujszeru */
        { 97.0f, 98.0f, 96.0f, 97.0f }  /* HA-LZF: tartalekgep */
    };
    const float kezdo_rata[ALKATRESZ_DB] = { 1.25f, 1.00f, 1.85f, 0.80f };

    for (int g = 0; g < FLOTTA_MERET; g++)
    {
        for (int i = 0; i < ALKATRESZ_DB; i++)
        {
            flotta[g].alkatreszek.allapot_szaz[i]   = kezdo_allapot[g][i];
            flotta[g].alkatreszek.kopas_rata_ora[i] = kezdo_rata[i];
        }
        frissitGepHibaesely(&flotta[g]);
    }
}

void prediktivKarbantartasJelentes(const Repulogep flotta[])
{
    printf("\n======================================== PREDIKTIV KARBANTARTASI ELOREJELZES (PHM) ========================================\n");
    printf(" Lajstrom | Hidr. | Hajt. | Futom | Elekt | P(1 ut) | P(%d ut) | Min RUL  | Leggyengebb | Kockazat  | Ajanlott szerviz\n",
           PREDIKTIV_HORIZONT_UT);
    printf("----------+-------+-------+-------+-------+---------+---------+----------+-------------+-----------+-----------------\n");

    int riasztas_db = 0;
    for (int i = 0; i < FLOTTA_MERET; i++)
    {
        PrediktivElorejelzes p;
        kiszamolPrediktivElorejelzes(&flotta[i], &p);

        printf(" %-8s | %4.0f%% | %4.0f%% | %4.0f%% | %4.0f%% | %6.1f%% | %6.1f%% | %6.1f h | %-11s | %-9s | %s\n",
               flotta[i].lajstromjel,
               flotta[i].alkatreszek.allapot_szaz[ALK_HIDRAULIKA],
               flotta[i].alkatreszek.allapot_szaz[ALK_HAJTOMU],
               flotta[i].alkatreszek.allapot_szaz[ALK_FUTOMU],
               flotta[i].alkatreszek.allapot_szaz[ALK_ELEKTRONIKA],
               p.egy_jarat_hiba_esely * 100.0f,
               p.ot_jarat_hiba_esely * 100.0f,
               p.becsult_rul_ora,
               alkatreszNev(p.leggyengebb_idx),
               prediktivSzintSzoveg(p.szint),
               szervizTipusSzoveg(p.ajanlott_szerviz));

        if (p.szint == PRED_AJANLOTT || p.szint == PRED_KRITIKUS)
        {
            riasztas_db++;
        }
    }
    printf("===========================================================================================================================\n");
    printf(" RUL kuszob: %.0f%% alkatresz-allapot | Aktiv prediktiv riasztasok: %d / %d gep\n",
           PREDIKTIV_KRITIKUS_SZAZ, riasztas_db, FLOTTA_MERET);
}

void flottaInicializalasa(Repulogep flotta[])
{
    flotta[0] = (Repulogep)
    {"HA-LZA", "Airbus A321neo",  40,  46000.0f,  55000.0f, 2.8f,  46000.0f, 1, 1420, 1400,  80, 1000,  80, SZERVIZ_NINCS, 0, 0.05f, HIBA_NINCS, {{0}, {0}}, {0, 0.0f, 0.0f, 0, 0, 0, 0}
    };
    flotta[1] = (Repulogep)
    {"HA-LZB", "Boeing 737-800",  40,  41400.0f,  52000.0f, 3.1f,  41400.0f, 1, 3155, 3100,  45, 3000, 345, SZERVIZ_NINCS, 0, 0.08f, HIBA_NINCS, {{0}, {0}}, {0, 0.0f, 0.0f, 0, 0, 0, 0}
    };
    flotta[2] = (Repulogep)
    {"HA-LZC", "Airbus A320",     40,  42000.0f,  50000.0f, 2.9f,  42000.0f, 1, 2988, 2900,  12, 2500,  12, SZERVIZ_NINCS, 0, 0.14f, HIBA_NINCS, {{0}, {0}}, {0, 0.0f, 0.0f, 0, 0, 0, 0}
    };
    flotta[3] = (Repulogep)
    {"HA-LZD", "Boeing 787-8",    40, 119000.0f, 140000.0f, 4.8f, 119000.0f, 1,  840,  800,  60,  500, 160, SZERVIZ_NINCS, 0, 0.04f, HIBA_NINCS, {{0}, {0}}, {0, 0.0f, 0.0f, 0, 0, 0, 0}
    };
    flotta[4] = (Repulogep)
    {"HA-LZE", "Airbus A220-300", 40,  37000.0f,  44000.0f, 2.1f,  37000.0f, 1,  510,  500,  90,  500, 490, SZERVIZ_NINCS, 0, 0.03f, HIBA_NINCS, {{0}, {0}}, {0, 0.0f, 0.0f, 0, 0, 0, 0}
    };
    flotta[5] = (Repulogep)
    {"HA-LZF", "Airbus A320",     40,  42000.0f,  50000.0f, 2.9f,  42000.0f, 1, 1100, 1100, 100, 1000, 400, SZERVIZ_NINCS, 0, 0.02f, HIBA_NINCS, {{0}, {0}}, {0, 0.0f, 0.0f, 0, 0, 0, 0}
    };
    alkatreszProfilInicializalas(flotta);
}

void flottaSzervizAllapotFrissites(Repulogep flotta[])
{
    time_t most = szimMost();
    for (int i = 0; i < FLOTTA_MERET; i++)
    {
        Repulogep *g = &flotta[i];
        if (g->aktiv_szerviz != SZERVIZ_NINCS && g->szerviz_vege > 0 && most >= g->szerviz_vege)
        {
            if (g->aktiv_szerviz == SZERVIZ_PREDIKTIV)
            {
                int javitott_db = 0;
                for (int k = 0; k < ALKATRESZ_DB; k++)
                {
                    if (g->alkatreszek.allapot_szaz[k] < 70.0f || (int)g->aktiv_hiba == k + 1)
                    {
                        g->alkatreszek.allapot_szaz[k] = 95.0f;
                        javitott_db++;
                    }
                }
                if (javitott_db == 0)
                {
                    PrediktivElorejelzes p;
                    kiszamolPrediktivElorejelzes(g, &p);
                    g->alkatreszek.allapot_szaz[p.leggyengebb_idx] = 95.0f;
                    javitott_db = 1;
                }
                g->aktiv_hiba = HIBA_NINCS;
                frissitGepHibaesely(g);
                g->uzemkepes = (g->karbantartasig_hatra > 0 && g->c_check_hatra > 0) ? 1 : 0;

                printf("[MRO KESZ - PREDIKTIV CSERE] %s elhagyta a hangart! (%d alkatresz 95%%-ra cserelve | Uj hibaesely: %.1f %%)\n",
                       g->lajstromjel, javitott_db, g->hibavaloszinuseg * 100.0f);
                occNaploRogzit(OCC_KARBANTARTAS, OCC_INFO, g->lajstromjel,
                               "Prediktiv alkatresz-csere befejezve (%d komponens 95%%, uj hibaesely: %.1f%%)",
                               javitott_db, g->hibavaloszinuseg * 100.0f);
            }
            else if (g->aktiv_szerviz == SZERVIZ_A_CHECK)
            {
                g->utolso_szerviz_ora = g->repulesi_orak;
                g->karbantartasig_hatra = A_CHECK_CIKLUS_ORA;
                for (int k = 0; k < ALKATRESZ_DB; k++)
                {
                    if ((int)g->aktiv_hiba == k + 1)
                    {
                        g->alkatreszek.allapot_szaz[k] = 88.0f;
                    }
                    else
                    {
                        g->alkatreszek.allapot_szaz[k] += 22.0f;
                        if (g->alkatreszek.allapot_szaz[k] > 90.0f)
                            g->alkatreszek.allapot_szaz[k] = 90.0f;
                    }
                }
                g->aktiv_hiba = HIBA_NINCS;
                frissitGepHibaesely(g);
                g->uzemkepes = (g->c_check_hatra > 0) ? 1 : 0;

                printf("[MRO KESZ - A-CHECK] %s elhagyta a hangart! A-ciklus: 100 h | Uj hibaesely: %.1f %%\n",
                       g->lajstromjel, g->hibavaloszinuseg * 100.0f);
                occNaploRogzit(OCC_KARBANTARTAS, OCC_INFO, g->lajstromjel,
                               "A-Check befejezve (100 h ciklus, uj hibaesely: %.1f%%)", g->hibavaloszinuseg * 100.0f);
            }
            else if (g->aktiv_szerviz == SZERVIZ_C_CHECK)
            {
                g->utolso_szerviz_ora = g->repulesi_orak;
                g->karbantartasig_hatra = A_CHECK_CIKLUS_ORA;
                g->utolso_c_check_ora = g->repulesi_orak;
                g->c_check_hatra = C_CHECK_CIKLUS_ORA;
                for (int k = 0; k < ALKATRESZ_DB; k++)
                {
                    g->alkatreszek.allapot_szaz[k] = 100.0f;
                }
                g->aktiv_hiba = HIBA_NINCS;
                frissitGepHibaesely(g);
                g->uzemkepes = 1;

                printf("[MRO KESZ - C-CHECK] %s nagyjavitasa kesz! A: 100 h | C: 500 h | Alkatreszek: 100%% | Hibaesely: %.1f %%\n",
                       g->lajstromjel, g->hibavaloszinuseg * 100.0f);
                occNaploRogzit(OCC_KARBANTARTAS, OCC_INFO, g->lajstromjel,
                               "C-Check nagyjavitas befejezve (500 h + minden alkatresz 100%%, hibaesely: %.1f%%)",
                               g->hibavaloszinuseg * 100.0f);
            }
            g->aktiv_szerviz = SZERVIZ_NINCS;
            g->szerviz_vege = 0;
        }
    }
}

void inditKarbantartas(Repulogep *g, SzervizTipus tipus)
{
    if (g->aktiv_szerviz != SZERVIZ_NINCS)
    {
        int hatra_s = (int)difftime(g->szerviz_vege, szimMost());
        if (hatra_s < 0) hatra_s = 0;
        printf("[!] %s mar a hangarban van (%s, hatralevo ido: %d s)!\n",
               g->lajstromjel, szervizTipusSzoveg(g->aktiv_szerviz), hatra_s);
        return;
    }

    if (tipus != SZERVIZ_C_CHECK && g->c_check_hatra <= 0)
    {
        printf("[!] ELUTASITVA: %s elerte az 500 oras C-Check hatart! C-Check nagyjavitas kotelezo!\n",
               g->lajstromjel);
        return;
    }

    if (tipus == SZERVIZ_PREDIKTIV && g->karbantartasig_hatra <= 0)
    {
        printf("[!] ELUTASITVA: %s elerte a 100 oras A-Check hatart! Legalabb A-Check szukseges!\n",
               g->lajstromjel);
        return;
    }

    int aog_mp = (tipus == SZERVIZ_C_CHECK)   ? C_CHECK_AOG_MP :
                 (tipus == SZERVIZ_A_CHECK)   ? A_CHECK_AOG_MP : PREDIKTIV_AOG_MP;
    g->uzemkepes = 0;
    g->stat.aog_esemenyek_db++;
    g->aktiv_szerviz = tipus;
    g->szerviz_vege = szimMost() + aog_mp;

    printf("[MRO INDITVA] %s hangarba vonult (%s) | AOG idotartam: %d s.\n",
           g->lajstromjel, szervizTipusSzoveg(tipus), aog_mp);
    occNaploRogzit(OCC_KARBANTARTAS, OCC_WARN, g->lajstromjel,
                   "%s inditva (hangar AOG: %d s)", szervizTipusSzoveg(tipus), aog_mp);
}

/* Ketiranyu intervallum-atfedes ellenorzese:
 * Egy jarat az [indulasi_ido, indulasi_ido + repulesi_ido + FORDULOIDO_MP) savban foglalja a gepet.
 */
int gepSzabadE(const Jarat jaratok[], int jaratok_szama, int gep_idx,
               time_t cel_ido, float cel_repulesi_ora, int kiveve_jarat_idx)
{
    time_t cel_rep_mp = (cel_repulesi_ora > 0.0f) ? (time_t)(cel_repulesi_ora * 3600.0f + 0.5f) : 0;
    time_t cel_kesz   = cel_ido + cel_rep_mp + FORDULOIDO_MP;

    for (int i = 0; i < jaratok_szama; i++)
    {
        if (i == kiveve_jarat_idx) continue;
        if (jaratok[i].gep_idx == gep_idx &&
                jaratok[i].allapot != LESZALLT &&
                jaratok[i].allapot != ELMARADT)
        {
            time_t masik_start  = jaratok[i].indulasi_ido;
            time_t masik_rep_mp = (time_t)(jaratRepulesiIdoOra(&jaratok[i]) * 3600.0f + 0.5f);
            time_t masik_kesz   = masik_start + masik_rep_mp + FORDULOIDO_MP;

            if (cel_ido < masik_kesz && masik_start < cel_kesz)
            {
                return 0;
            }
        }
    }
    return 1;
}

int szovegEgyezikCI(const char *a, const char *b)
{
    while (*a != '\0' && *b != '\0')
    {
        if (tolower((unsigned char)*a) != tolower((unsigned char)*b))
            return 0;
        a++;
        b++;
    }
    return (*a == '\0' && *b == '\0');
}

/* Eroforras-korlat ellenorzese:
 * 1) Futopalya slot: max MAX_PARHUZAMOS_INDULAS aktiv jarat +/- SLOT_ABLAK_MP ablakon belul
 * 2) Celallomas slot: max MAX_CELALLOMAS_SLOT aktiv jarat ugyanarra a celallomasra +/- CELALLOMAS_ABLAK_MP belul
 * Visszateres: 1 = szabad a slot, 0 = utkozes
 */
int slotEllenorzes(const Jarat jaratok[], int jaratok_szama, time_t cel_ido, const char *celallomas, int kiveve_idx, int csendes)
{
    int palya_db = 0;
    int cel_db = 0;

    for (int i = 0; i < jaratok_szama; i++)
    {
        if (i == kiveve_idx) continue;
        if (jaratok[i].allapot == LESZALLT || jaratok[i].allapot == ELMARADT) continue;

        double diff = fabs(difftime(jaratok[i].indulasi_ido, cel_ido));

        if (diff < (double)SLOT_ABLAK_MP)
        {
            palya_db++;
        }
        if (celallomas != NULL && szovegEgyezikCI(jaratok[i].celallomas, celallomas) &&
                diff < (double)CELALLOMAS_ABLAK_MP)
        {
            cel_db++;
        }
    }

    int ok = 1;
    if (palya_db >= MAX_PARHUZAMOS_INDULAS)
    {
        if (!csendes)
        {
            printf("[SLOT UTKOZES - PALYA] Az idosavban (+/-%d min) mar %d/%d parhuzamos indulas foglalt!\n",
                   SLOT_ABLAK_MP / 60, palya_db, MAX_PARHUZAMOS_INDULAS);
        }
        ok = 0;
    }
    if (cel_db >= MAX_CELALLOMAS_SLOT)
    {
        if (!csendes)
        {
            printf("[SLOT UTKOZES - CELALLOMAS] '%s' iranyaba (+/-%d min) mar %d/%d aktiv indulas van!\n",
                   celallomas, CELALLOMAS_ABLAK_MP / 60, cel_db, MAX_CELALLOMAS_SLOT);
        }
        ok = 0;
    }
    return ok;
}

time_t kovetkezoSzabadSlot(const Jarat jaratok[], int jaratok_szama, time_t kezdo_ido, const char *celallomas, int kiveve_idx)
{
    time_t jelolt = kezdo_ido;
    for (int lepes = 0; lepes < 288; lepes++) /* max +24 h keresese 5 min lepesekkel */
    {
        if (slotEllenorzes(jaratok, jaratok_szama, jelolt, celallomas, kiveve_idx, 1))
        {
            return jelolt;
        }
        jelolt += SLOT_LEPES_MP;
    }
    return kezdo_ido;
}

void gepHozzarendeleseJarathoz(Jarat *j, const Repulogep flotta[], int gep_idx)
{
    j->gep_idx = gep_idx;
    strcpy(j->lajstromjel, flotta[gep_idx].lajstromjel);
    strcpy(j->gep_tipus, flotta[gep_idx].tipus);
    j->fogyasztas_kg_km = flotta[gep_idx].fogyasztas_kg_km;
    j->terv.alap_fogyasztas_kg_km = flotta[gep_idx].fogyasztas_kg_km;
    j->ures_tomeg = flotta[gep_idx].ures_tomeg;
    j->mtow = flotta[gep_idx].mtow;
}

void jaratTervMentese(Jarat *j)
{
    if (j == NULL) return;
    strcpy(j->terv.celallomas, j->celallomas);
    strcpy(j->terv.indulo_repter, j->indulo_repter);
    strcpy(j->terv.erkezo_repter, j->erkezo_repter);
    j->terv.tavolsag_km = j->tavolsag_km;
    j->terv.repulesi_ido_ora = (j->tavolsag_km / ALAP_UTAZO_SEBESSEG_KMH) + UTAZO_BUFFER_ORA;
    j->terv.alap_fogyasztas_kg_km = j->fogyasztas_kg_km;
}

void jaratForduloVisszaallitas(Jarat *j, const Repulogep flotta[], time_t uj_indulasi_ido)
{
    if (j == NULL) return;

    /* 1. Eredeti utvonal- es fizikai tervadatok visszaallitasa */
    strcpy(j->celallomas, j->terv.celallomas);
    strcpy(j->indulo_repter, j->terv.indulo_repter);
    strcpy(j->erkezo_repter, j->terv.erkezo_repter);
    j->tavolsag_km = j->terv.tavolsag_km;
   j->extra_repulesi_ido_ora = 0.0f;
    j->szel_kmh = 0.0f;
    j->repulesi_ido_ora = jaratRepulesiIdoOra(j);

    if (flotta != NULL && j->gep_idx >= 0 && j->gep_idx < FLOTTA_MERET)
    {
        j->fogyasztas_kg_km = flotta[j->gep_idx].fogyasztas_kg_km;
        j->terv.alap_fogyasztas_kg_km = flotta[j->gep_idx].fogyasztas_kg_km;
    }
    else
    {
        j->fogyasztas_kg_km = j->terv.alap_fogyasztas_kg_km;
    }

    /* 2. Futasi / szimulacios allapot nullazasa az uj fordulohoz (FDR naplo megmarad) */
    j->allapot = TERVEZETT;
    j->indulasi_ido = uj_indulasi_ido;
    j->tenyleges_erkezes_ido = 0;
    j->aktualis_keses_perc = 0;
    j->eu261_keses_kifizetve = 0;
    j->kapuzaras_elvegezve = 0;
    j->lemaradt_utasok_db = 0;
    j->crew_db = 0;
    j->kovetkezo_seq = 0;
    for (int r = 0; r < SOROK; r++)
    {
        for (int c = 0; c < OSZLOPOK; c++)
        {
            if (j->ulesek[r][c].foglalt)
            {
                j->ulesek[r][c].becsekkolt = 0;
                j->ulesek[r][c].checkin_ido = 0;
                j->ulesek[r][c].beszallasi_szekvencia = 0;
                j->ulesek[r][c].poggyasz_cimke[0] = '\0';
            }
        }
    }
    memset(j->crew_ids, 0, sizeof(j->crew_ids));
}

void jaratokInicializalasa(Jarat jaratok[], int jaratok_szama, const Repulogep flotta[])
{
    const char *celallomasok[] = {"Frankfurt (FRA)", "London (LHR)", "Paris (CDG)", "Barcelona (BCN)", "Rome (FCO)"};
    const char *jaratszamok[]  = {"W6-201", "W6-402", "LH-1342", "BA-870", "AF-124"};

    for (int k = 0; k < jaratok_szama; k++)
    {
        memset(&jaratok[k], 0, sizeof(Jarat));
        strcpy(jaratok[k].jaratszam, jaratszamok[k % 5]);
        strcpy(jaratok[k].celallomas, celallomasok[k % 5]);
        jaratok[k].indulasi_ido = szimMost() + (time_t)(k + 1) * 3600;
        jaratok[k].alap_ar = 25000 + (k * 5000);
        jaratok[k].allapot = TERVEZETT;
        jaratok[k].tavolsag_km = 1000.0f + (k * 350.0f);
        strcpy(jaratok[k].indulo_repter, "BUD");
        kinyerRepterKod(jaratok[k].celallomas, jaratok[k].erkezo_repter);
        jaratok[k].repulesi_ido_ora = jaratok[k].tavolsag_km / 800.0f + 0.5f;
        jaratok[k].crew_db = 0;
        snprintf(jaratok[k].kapu, sizeof(jaratok[k].kapu), "A%02d", (k % 9) + 1);

        gepHozzarendeleseJarathoz(&jaratok[k], flotta, k % FLOTTA_MERET);
        jaratTervMentese(&jaratok[k]);
        jaratok[k].szel_kmh = (float)(veletlen_szam(-20, 20) * 5);
        jaratok[k].repulesi_ido_ora = jaratRepulesiIdoOra(&jaratok[k]);
        jaratok[k].varhato_noshow_arany = veletlen_szam(5, 12) / 100.0f;
        jaratok[k].max_overbooking = (int)(SOROK * OSZLOPOK * jaratok[k].varhato_noshow_arany + 0.5f);
        if (jaratok[k].max_overbooking < 2) jaratok[k].max_overbooking = 2;
        if (jaratok[k].max_overbooking > VAROLISTA_MERET) jaratok[k].max_overbooking = VAROLISTA_MERET;
    }
}

void ujJaratHozzaadasa(Jarat **jaratok_ptr, int *jaratok_szama_ptr, const Repulogep flotta[])
{
    Jarat uj;
    memset(&uj, 0, sizeof(Jarat));

    beolvasString("Jarat szama (pl. W6-999): ", uj.jaratszam, (int)sizeof(uj.jaratszam));
    beolvasString("Celallomas (szokoz nelkul, pl. Milan_MXP): ", uj.celallomas, (int)sizeof(uj.celallomas));
    uj.alap_ar = beolvasInt("Alap jegyar (HUF, 5000-500000): ", 5000, 500000);
    uj.tavolsag_km = beolvasFloat("Tavolsag (km, 100-10000): ", 100.0f, 10000.0f);
    uj.szel_kmh = beolvasFloat("Szel komponens (km/h, -180 szembeszel .. +180 hatszel): ", -MAX_SZEL_KMH, MAX_SZEL_KMH);
    strcpy(uj.indulo_repter, "BUD");
    kinyerRepterKod(uj.celallomas, uj.erkezo_repter);
    uj.repulesi_ido_ora = jaratRepulesiIdoOra(&uj);
    uj.crew_db = 0;
    snprintf(uj.kapu, sizeof(uj.kapu), "B%02d", (*jaratok_szama_ptr % 9) + 1);
    int indulas_perc = beolvasInt("Indulas hany perc mulva? (45 - 720 min): ", 45, 720);
    uj.indulasi_ido = szimMost() + (time_t)indulas_perc * 60;
    uj.allapot = TERVEZETT;

    /* 1. Palya- es celallomas-slot ellenorzes */
    if (!slotEllenorzes(*jaratok_ptr, *jaratok_szama_ptr, uj.indulasi_ido, uj.celallomas, -1, 0))
    {
        time_t javasolt = kovetkezoSzabadSlot(*jaratok_ptr, *jaratok_szama_ptr, uj.indulasi_ido, uj.celallomas, -1);
        struct tm t_jav = *localtime(&javasolt);
        int eltolas_perc = (int)(difftime(javasolt, uj.indulasi_ido) / 60.0);
        printf(" -> [ATC JAVASLAT] Legkorabbi szabad slot: %02d:%02d (+%d min eltolas)\n",
               t_jav.tm_hour, t_jav.tm_min, eltolas_perc);
        if (beolvasInt("Elfogadja az atutemezett szabad slotot? (1 = Igen, 0 = Megsem): ", 0, 1) == 0)
        {
            printf("[INFO] Jarat letrehozasa megszakitva slot-utkozes miatt.\n");
            return;
        }
        uj.indulasi_ido = javasolt;
    }

    /* 2. Gep kivalasztasa (AOG + 45 min forduloido-ellenorzes) */
    int g_idx = beolvasInt("Kijelolt repulogep sorszama a flottabol (1-6, 6 = HA-LZF tartalek): ", 1, FLOTTA_MERET) - 1;
    if (!flotta[g_idx].uzemkepes || flotta[g_idx].aktiv_hiba != HIBA_NINCS)
    {
        printf("[!] ELUTASITVA: A(z) %s gep AOG szervizallapotban van!\n", flotta[g_idx].lajstromjel);
        return;
    }
    if (!gepSzabadE(*jaratok_ptr, *jaratok_szama_ptr, g_idx, uj.indulasi_ido, uj.repulesi_ido_ora, -1))
    {
        printf("[!] ELUTASITVA: A(z) %s gep foglalt (repulesi ido + %d min forduloido utkozes)!\n", flotta[g_idx].lajstromjel, FORDULOIDO_MP / 60);
        return;
    }
    gepHozzarendeleseJarathoz(&uj, flotta, g_idx);
    jaratTervMentese(&uj);
    uj.varhato_noshow_arany = 0.08f;
    uj.max_overbooking = 3;

    int uj_meret = *jaratok_szama_ptr + 1;
    Jarat *uj_tomb = (Jarat *)realloc(*jaratok_ptr, (size_t)uj_meret * sizeof(Jarat));
    if (uj_tomb == NULL)
    {
        printf("[HIBA] Sikertelen memoriafoglalas (realloc)!\n");
        return;
    }
    *jaratok_ptr = uj_tomb;
    (*jaratok_ptr)[*jaratok_szama_ptr] = uj;
    *jaratok_szama_ptr = uj_meret;

    struct tm t_ok = *localtime(&uj.indulasi_ido);
    printf("[OK] Uj jarat (%s -> %s | %02d:%02d | gep: %s) hozzaadva!\n",
           uj.jaratszam, uj.celallomas, t_ok.tm_hour, t_ok.tm_min, uj.lajstromjel);
}

void flottaKezeloMenu(Repulogep flotta[], Jarat jaratok[], int jaratok_szama)
{
    while (1)
    {
        flottaSzervizAllapotFrissites(flotta);
        time_t most = szimMost();

        printf("\n========================================= LEGITARSASAGI FLOTTA ES MRO KARBANTARTAS =========================================\n");
        printf("No | Lajstrom | Tipus            | Rep.Ora | A-Hatra | C-Hatra | HibaEsely | Aktiv Hiba     | Statusz\n");
        printf("---+----------+------------------+---------+---------+---------+-----------+----------------+------------------\n");
        for (int i = 0; i < FLOTTA_MERET; i++)
        {
            char statusz_str[32];
            if (flotta[i].aktiv_szerviz != SZERVIZ_NINCS)
            {
                int hatra_s = (int)difftime(flotta[i].szerviz_vege, most);
                if (hatra_s < 0) hatra_s = 0;
                const char *sz_cimke = (flotta[i].aktiv_szerviz == SZERVIZ_C_CHECK) ? "C-CHK AOG" :
                                       (flotta[i].aktiv_szerviz == SZERVIZ_A_CHECK) ? "A-CHK AOG" : "PRED AOG";
                snprintf(statusz_str, sizeof(statusz_str), "[%s %2d s]", sz_cimke, hatra_s);
            }
            else if (!flotta[i].uzemkepes)
            {
                strcpy(statusz_str, (flotta[i].c_check_hatra <= 0) ? "[AOG - C-CHK!]" : "[AOG - SZERVIZ]");
            }
            else
            {
                strcpy(statusz_str, "[OK - AKTIV]");
            }

            printf("%2d | %-8s | %-16s | %5d h | %5d h | %5d h | %7.1f %% | %-14s | %s\n",
                   i + 1, flotta[i].lajstromjel, flotta[i].tipus,
                   flotta[i].repulesi_orak, flotta[i].karbantartasig_hatra, flotta[i].c_check_hatra,
                   flotta[i].hibavaloszinuseg * 100.0f, hibaSzoveg(flotta[i].aktiv_hiba),
                   statusz_str);
        }
        printf("============================================================================================================================\n");
        printf("  1. Jarat hozzarendelese masik repulogephez (repulesi ido + 45 min forduloido)\n");
        printf("  2. A-Check rutin karbantartas (100 h ciklus | %d s AOG | alkatreszek +22%%)\n", A_CHECK_AOG_MP);
        printf("  3. C-Check nagyjavitas (500 h + 100 h ciklus | %d s AOG | alkatreszek 100%%)\n", C_CHECK_AOG_MP);
        printf("  4. Prediktiv karbantartasi elorejelzes (PHM riport: alkatreszek, P(1/5 ut), RUL)\n");
        printf("  5. Celzott prediktiv alkatresz-csere (<70%% komponensek -> 95%% | %d s AOG)\n", PREDIKTIV_AOG_MP);
        printf("  6. Allapot frissitese (hangar visszaszamlalo)\n");
        printf("  7. Vissza a fomenube\n");

        int op = beolvasInt("Valasztas (1-7): ", 1, 7);
        if (op == 7) break;
        if (op == 6) continue;

        if (op == 1)
        {
            int j_idx = beolvasInt("Melyik jarat gepet csereljuk?: ", 1, jaratok_szama) - 1;
            int g_idx = beolvasInt("Melyik repulogepre osztjuk ra (1-6)?: ", 1, FLOTTA_MERET) - 1;

            flottaSzervizAllapotFrissites(flotta);
            if (!flotta[g_idx].uzemkepes || flotta[g_idx].aktiv_hiba != HIBA_NINCS || flotta[g_idx].aktiv_szerviz != SZERVIZ_NINCS)
            {
                printf("[!] HOZZARENDELES ELUTASITVA (AOG): A(z) %s gep muszakilag letiltva vagy hangarban van, NEM oszthato be!\n",
                       flotta[g_idx].lajstromjel);
            }
            else if (!gepSzabadE(jaratok, jaratok_szama, g_idx, jaratok[j_idx].indulasi_ido, jaratRepulesiIdoOra(&jaratok[j_idx]), j_idx))
            {
                printf("[!] HOZZARENDELES ELUTASITVA (UTKOZES): A(z) %s gep masik jaratra van beosztva (repulesi ido + %d min forduloido)!\n",
                       flotta[g_idx].lajstromjel, FORDULOIDO_MP / 60);
            }
            else
            {
                char regi_lajstrom[10];
                strcpy(regi_lajstrom, jaratok[j_idx].lajstromjel);
                gepHozzarendeleseJarathoz(&jaratok[j_idx], flotta, g_idx);
                occNaploRogzit(OCC_KARBANTARTAS, OCC_INFO, jaratok[j_idx].jaratszam, "Gepcsere: %s -> %s (%s)", regi_lajstrom, flotta[g_idx].lajstromjel, flotta[g_idx].tipus);
                printf("[OK] A(z) %s jarat uj gepe: %s (%s)\n", jaratok[j_idx].jaratszam, flotta[g_idx].lajstromjel, flotta[g_idx].tipus);
            }
        }
        else if (op == 2)
        {
            int g_idx = beolvasInt("Melyik gepre inditsunk A-Check-et (1-6)?: ", 1, FLOTTA_MERET) - 1;
            inditKarbantartas(&flotta[g_idx], SZERVIZ_A_CHECK);
        }
        else if (op == 3)
        {
            int g_idx = beolvasInt("Melyik gepre inditsunk C-Check nagyjavitast (1-6)?: ", 1, FLOTTA_MERET) - 1;
            inditKarbantartas(&flotta[g_idx], SZERVIZ_C_CHECK);
        }
        else if (op == 4)
        {
            prediktivKarbantartasJelentes(flotta);
        }
        else if (op == 5)
        {
            int g_idx = beolvasInt("Melyik gepre inditsunk celzott prediktiv cseret (1-6)?: ", 1, FLOTTA_MERET) - 1;
            inditKarbantartas(&flotta[g_idx], SZERVIZ_PREDIKTIV);
        }
    }
}

void gepSpecifikacioMegtekintese(const Jarat *j, const Repulogep flotta[])
{
    printf("\n==================== REPULOGEP SPECIFIKACIO ES RAKTER ADATOK ====================\n");
    printf(" Jarat:               %s -> %s (%.1f km)\n", j->jaratszam, j->celallomas, j->tavolsag_km);
    if (strcmp(j->celallomas, j->terv.celallomas) != 0)
        printf(" Eredeti terv:        %s -> %s (%.1f km | %.2f h)\n",
               j->terv.indulo_repter, j->terv.celallomas, j->terv.tavolsag_km, j->terv.repulesi_ido_ora);
    printf(" Lajstromjel / Tipus: %s | %s\n", j->lajstromjel, j->gep_tipus);
    printf(" Ures tomeg (OEW):    %.1f kg\n", j->ures_tomeg);
    printf(" Max. felszallotomeg: %.1f kg (MTOW)\n", j->mtow);
    printf(" Fajlagos fogyasztas: %.2f kg/km\n", j->fogyasztas_kg_km);
    if (fabsf(j->fogyasztas_kg_km - j->terv.alap_fogyasztas_kg_km) > 1e-3f)
        printf(" Alap fogyasztas:     %.2f kg/km (eredeti terv)\n", j->terv.alap_fogyasztas_kg_km);
    printf(" Utaster kapacitas:   %d fo (%d sor x %d ules) + max %d fo Overbooking\n", SOROK * OSZLOPOK, SOROK, OSZLOPOK, j->max_overbooking);
    printf(" Arazasi szabalyok:   First Class (1-2. sor): +40%% | Exit Row (5. sor, 18+): +15%% | Ablak (A,D): +%d HUF\n", ABLAK_FELAR_HUF);
    printf(" Rakter zonak:\n");
    printf("   - 1. Elso (FWD):      X = 2.0 m | Max: %6.1f kg | Max: %4.2f m^3 (Priority)\n", RAKTER_MAX_TOMEG_FWD, RAKTER_MAX_TERF_FWD);
    printf("   - 2. Hatso (AFT):     X = 6.8 m | Max: %6.1f kg | Max: %4.2f m^3 (Normal)\n", RAKTER_MAX_TOMEG_AFT, RAKTER_MAX_TERF_AFT);
    printf("   - 3. Specialis(BULK): X = 4.4 m | Max: %6.1f kg | Max: %4.2f m^3 (Torekeny/Tulmeretes)\n", RAKTER_MAX_TOMEG_BULK, RAKTER_MAX_TERF_BULK);

    if (j->gep_idx >= 0 && j->gep_idx < FLOTTA_MERET)
    {
        const Repulogep *g = &flotta[j->gep_idx];
        printf(" MRO Allapot:         %s | Aktiv hiba: %s\n", g->uzemkepes ? "UZEMKEPES (OK)" : "AOG - LETILTVA", hibaSzoveg(g->aktiv_hiba));
        printf(" Uzemorak:            %d h | A-Check hatra: %d h | C-Check hatra: %d h | Hibaesely: %.1f %%\n", g->repulesi_orak, g->karbantartasig_hatra, g->c_check_hatra, g->hibavaloszinuseg * 100.0f);
        PrediktivElorejelzes pred;
        kiszamolPrediktivElorejelzes(g, &pred);
        printf(" Alkatreszek:         Hidr: %.0f%% | Hajt: %.0f%% | Futomu: %.0f%% | Elektr: %.0f%%\n",
               g->alkatreszek.allapot_szaz[ALK_HIDRAULIKA],
               g->alkatreszek.allapot_szaz[ALK_HAJTOMU],
               g->alkatreszek.allapot_szaz[ALK_FUTOMU],
               g->alkatreszek.allapot_szaz[ALK_ELEKTRONIKA]);
        printf(" Prediktiv MRO (PHM): [%s] | Min RUL: %.1f h (%s) | P(1 ut): %.1f%% | P(%d ut): %.1f%% | Javaslat: %s\n",
               prediktivSzintSzoveg(pred.szint), pred.becsult_rul_ora,
               alkatreszNev(pred.leggyengebb_idx),
               pred.egy_jarat_hiba_esely * 100.0f,
               PREDIKTIV_HORIZONT_UT, pred.ot_jarat_hiba_esely * 100.0f,
               szervizTipusSzoveg(pred.ajanlott_szerviz));
    }
    printf("=================================================================================\n");
}

/* ==================== CREW ROSTER ES FTL LEGALITY MODUL ==================== */

const char* szerepSzovegRovid(CrewRole r)
{
    switch (r)
    {
    case ROLE_CAPTAIN:
        return "CPT";
    case ROLE_FIRST_OFFICER:
        return "FO";
    case ROLE_CABIN_CREW:
        return "CC";
    default:
        return "N/A";
    }
}

/* Kinyeri a 3-4 betus IATA/ICAO kodot (pl. "Frankfurt (FRA)" -> "FRA", "Milan_MXP" -> "MXP") */
void kinyerRepterKod(const char *celallomas, char dest[5])
{
    const char *nyito = strchr(celallomas, '(');
    if (nyito != NULL)
    {
        const char *zaro = strchr(nyito + 1, ')');
        if (zaro != NULL && (zaro - (nyito + 1)) >= 3 && (zaro - (nyito + 1)) <= 4)
        {
            size_t len = (size_t)(zaro - (nyito + 1));
            memcpy(dest, nyito + 1, len);
            dest[len] = '\0';
            for (size_t i = 0; i < len; i++)
                dest[i] = (char)toupper((unsigned char)dest[i]);
            return;
        }
    }
    const char *alavonas = strrchr(celallomas, '_');
    const char *forras = (alavonas != NULL && strlen(alavonas + 1) >= 3) ? (alavonas + 1) : celallomas;
    size_t i;
    for (i = 0; i < 3 && forras[i] != '\0'; i++)
        dest[i] = (char)toupper((unsigned char)forras[i]);
    dest[i] = '\0';
}

/* WOCL (Window of Circadian Low): hajnali 02:00 - 05:59 kozotti indulas vagy erkezes */
static int erintiWOCL(time_t indulas, time_t erkezes)
{
    if (erkezes < indulas) return 0;

    /* 30 perces lepeskoz: a 4 oras (nyari oraallitaskor 3 oras) 02:00-05:59 ablakot nem ugorhatja at */
    for (time_t t = indulas; t <= erkezes; t += 1800)
    {
        const struct tm *lt = localtime(&t);
        if (lt != NULL && lt->tm_hour >= 2 && lt->tm_hour <= 5)
        {
            return 1;
        }
    }

    const struct tm *le = localtime(&erkezes);
    return (le != NULL && le->tm_hour >= 2 && le->tm_hour <= 5);
}

void rosterInicializalasa(CrewMember roster[], int *roster_db)
{
    time_t most = szimMost();
    int n = 0;

    /* Kapitanyok (4 fo) */
    roster[n++] = (CrewMember)
    {
        101, "Kovacs Janos",   ROLE_CAPTAIN,       "BUD", most - 14 * 3600, 0,                0.0f, 18.5f, 52.0f, 0, 1
    };
    roster[n++] = (CrewMember)
    {
        102, "Szabo Gabor",    ROLE_CAPTAIN,       "BUD", most - 12 * 3600, 0,                0.0f, 34.0f, 74.0f, 0, 1
    };
    roster[n++] = (CrewMember)
    {
        103, "Varga Laszlo",   ROLE_CAPTAIN,       "BUD", most -  1 * 3600, most - 11 * 3600, 6.5f, 41.0f, 82.0f, 3, 1
    }; /* Aktiv FDP: 11 h + 3 szektor */
    roster[n++] = (CrewMember)
    {
        104, "Toth Miklos",    ROLE_CAPTAIN,       "FRA", most - 16 * 3600, 0,                0.0f, 22.0f, 60.0f, 0, 1
    }; /* Masik repteren (FRA) */

    /* Elso tisztek (4 fo) */
    roster[n++] = (CrewMember)
    {
        201, "Nagy Peter",     ROLE_FIRST_OFFICER, "BUD", most - 15 * 3600, 0,                0.0f, 14.0f, 44.0f, 0, 1
    };
    roster[n++] = (CrewMember)
    {
        202, "Kiss Balazs",    ROLE_FIRST_OFFICER, "BUD", most - 11 * 3600, 0,                0.0f, 27.5f, 65.0f, 0, 1
    };
    roster[n++] = (CrewMember)
    {
        203, "Molnar David",   ROLE_FIRST_OFFICER, "BUD", most - 18 * 3600, 0,                0.0f, 58.5f, 94.0f, 0, 1
    }; /* Heti 60 h hataran */
    roster[n++] = (CrewMember)
    {
        204, "Takacs Marton",  ROLE_FIRST_OFFICER, "BUD", most -  4 * 3600, 0,                0.0f, 20.0f, 48.0f, 0, 1
    }; /* Csak 4 h piheno */

    /* Utaskiserok (4 fo) */
    roster[n++] = (CrewMember)
    {
        301, "Horvath Anna",   ROLE_CABIN_CREW,    "BUD", most - 13 * 3600, 0,                0.0f, 16.0f, 49.0f, 0, 1
    };
    roster[n++] = (CrewMember)
    {
        302, "Farkas Eszter",  ROLE_CABIN_CREW,    "BUD", most - 16 * 3600, 0,                0.0f, 24.0f, 58.0f, 0, 1
    };
    roster[n++] = (CrewMember)
    {
        303, "Papp Borbala",   ROLE_CABIN_CREW,    "BUD", most - 12 * 3600, 0,                0.0f, 31.0f, 99.0f, 0, 1
    }; /* Havi 100 h hataran */
    roster[n++] = (CrewMember)
    {
        304, "Vincze Dora",    ROLE_CABIN_CREW,    "BUD", most - 24 * 3600, 0,                0.0f, 12.0f, 38.0f, 0, 0
    }; /* Betegallomanyban */

    *roster_db = n;
}

int ellenorizCrewTagLegality(const CrewMember *c, const Jarat *j, int csendes)
{
    if (c == NULL || j == NULL) return 0;

    const char *sz = szerepSzovegRovid(c->szerep);
    float rep_ora = jaratRepulesiIdoOra(j);
    time_t erkezes_ido = j->indulasi_ido + (time_t)(rep_ora * 3600.0f);
    time_t jelentkezes_ido = j->indulasi_ido - JELENTKEZES_MP; /* <-- UJ */

    /* 1. Elerhetoseg */
    if (!c->elerheto)
    {
        if (!csendes)
            printf("[CREW ILLEGAL - NEM ELERHETO] %s (%s) szabadsagon/betegallomanyban van!\n", c->nev, sz);
        return 0;
    }

    /* 2. Pozicio-ellenorzes */
    if (strcmp(c->aktualis_repter, j->indulo_repter) != 0)
    {
        if (!csendes)
            printf("[CREW ILLEGAL - POZICIO] %s (%s) jelenleg %s repteren van, a jarat %s repterrol indul!\n",
                   c->nev, sz, c->aktualis_repter, j->indulo_repter);
        return 0;
    }

    /* 3. Idobeli atfedes az elozo muszakkal */
    if (c->utolso_szolgalat_vege > 0 && j->indulasi_ido < c->utolso_szolgalat_vege)
    {
        if (!csendes)
            printf("[CREW ILLEGAL - ATFEDES] %s (%s) elozo szolgalata meg nem ert veget a jarat indulasakor!\n",
                   c->nev, sz);
        return 0;
    }

    /* 4. 10 oras kotelezo pihenoido vs. futo FDP */
    int uj_muszak = 0;
    double piheno_mp = (c->utolso_szolgalat_vege > 0)
                       ? difftime(jelentkezes_ido, c->utolso_szolgalat_vege) /* <-- ATIRVA */
                       : (double)MIN_PIHENOIDO_SEC;

    if (c->aktualis_fdp_kezdete == 0)
    {
        if (piheno_mp < (double)MIN_PIHENOIDO_SEC)
        {
            if (!csendes)
                printf("[CREW ILLEGAL - PIHENOIDO] %s (%s) pihenoideje jelentkezesig csak %.1f h (minimum %.1f h szukseges)!\n",
                       c->nev, sz, piheno_mp / 3600.0, (double)MIN_PIHENOIDO_SEC / 3600.0);
            return 0;
        }
        uj_muszak = 1;
    }
    else if (piheno_mp >= (double)MIN_PIHENOIDO_SEC)
    {
        uj_muszak = 1;
    }

    time_t eff_fdp_kezdet = uj_muszak ? jelentkezes_ido : c->aktualis_fdp_kezdete; /* <-- ATIRVA */
    float eff_napi_ora    = uj_muszak ? 0.0f : c->napi_repult_ora;
    int eff_szektorok     = uj_muszak ? 0 : c->napi_szektorok_szama;

    int uj_szektorok = eff_szektorok + 1;
    float tervezett_fdp_ora = (float)(difftime(erkezes_ido, eff_fdp_kezdet) / 3600.0);

    /* 5. Max FDP (13.0 h - 0.5 h minden 3. szektor felett - 1.0 h WOCL ejszakai buntetes) */
    float max_fdp = MAX_FDP_ORA;
    if (uj_szektorok > 3)
    {
        max_fdp -= (float)(uj_szektorok - 3) * SZEKTOR_BUNTETES_ORA;
    }

    int wocl = erintiWOCL(eff_fdp_kezdet, erkezes_ido); /* <-- ATIRVA */
    if (wocl)
    {
        max_fdp -= WOCL_BUNTETES_ORA;
    }

    if (tervezett_fdp_ora > max_fdp + 1e-3f)
    {
        if (!csendes)
            printf("[CREW ILLEGAL - FDP LIMIT] %s (%s) tullepi a %.1f oras szolgalati idot (%.1f h | szektor: %d%s)!\n",
                   c->nev, sz, max_fdp, tervezett_fdp_ora, uj_szektorok, wocl ? ", WOCL -1.0 h" : "");
        return 0;
    }

    /* 6. Napi repulesi ido limit (9.0 h) */
    if (eff_napi_ora + rep_ora > MAX_NAPI_REPULES_ORA + 1e-3f)
    {
        if (!csendes)
            printf("[CREW ILLEGAL - NAPI LIMIT] %s (%s) tullepi a %.1f oras napi repulesi limitet (%.1f h)!\n",
                   c->nev, sz, MAX_NAPI_REPULES_ORA, eff_napi_ora + rep_ora);
        return 0;
    }

    /* 7. Heti (7 napos) kumulativ limit (60.0 h) */
    if (c->heti_repult_ora + rep_ora > MAX_HETI_REPULES_ORA + 1e-3f)
    {
        if (!csendes)
            printf("[CREW ILLEGAL - HETI LIMIT] %s (%s) tullepi a %.1f oras heti limitet (%.1f h)!\n",
                   c->nev, sz, MAX_HETI_REPULES_ORA, c->heti_repult_ora + rep_ora);
        return 0;
    }

    /* 8. Havi (28 napos) kumulativ limit (100.0 h) */
    if (c->havi_repult_ora + rep_ora > MAX_HAVI_REPULES_ORA + 1e-3f)
    {
        if (!csendes)
            printf("[CREW ILLEGAL - HAVI LIMIT] %s (%s) tullepi a %.1f oras havi limitet (%.1f h)!\n",
                   c->nev, sz, MAX_HAVI_REPULES_ORA, c->havi_repult_ora + rep_ora);
        return 0;
    }

    return 1;
}

float szelGroundSpeedKmh(float szel_kmh)
{
    if (szel_kmh < -MAX_SZEL_KMH) szel_kmh = -MAX_SZEL_KMH;
    if (szel_kmh >  MAX_SZEL_KMH) szel_kmh =  MAX_SZEL_KMH;
    float gs = ALAP_UTAZO_SEBESSEG_KMH + szel_kmh;
    if (gs < MIN_GROUND_SPEED_KMH) gs = MIN_GROUND_SPEED_KMH;
    return gs;
}

float szelUzemanyagSzorzo(float szel_kmh)
{
    /* Allando TAS mellett a legi es foldi tavolsag aranya: TAS / GS */
    return ALAP_UTAZO_SEBESSEG_KMH / szelGroundSpeedKmh(szel_kmh);
}

float jaratRepulesiIdoOra(const Jarat *j)
{
    if (j == NULL) return 0.0f;
    float gs = szelGroundSpeedKmh(j->szel_kmh);
    float tav = (j->tavolsag_km > 0.0f) ? j->tavolsag_km : j->terv.tavolsag_km;
    return (tav / gs) + UTAZO_BUFFER_ORA + j->extra_repulesi_ido_ora;
}

void beallitJaratSzel(Jarat jaratok[], int jaratok_szama, int idx, float uj_szel_kmh)
{
    if (jaratok == NULL || idx < 0 || idx >= jaratok_szama) return;

    Jarat *j = &jaratok[idx];
    if (uj_szel_kmh < -MAX_SZEL_KMH) uj_szel_kmh = -MAX_SZEL_KMH;
    if (uj_szel_kmh >  MAX_SZEL_KMH) uj_szel_kmh =  MAX_SZEL_KMH;

    float regi_ora = jaratRepulesiIdoOra(j);
    float regi_uzem = 0.0f, uj_uzem = 0.0f;
    kiszamolFizika(j, &regi_uzem, NULL, NULL, NULL, NULL);

    j->szel_kmh = uj_szel_kmh;
    float uj_ora = jaratRepulesiIdoOra(j);
    j->repulesi_ido_ora = uj_ora;
    kiszamolFizika(j, &uj_uzem, NULL, NULL, NULL, NULL);

    const char *irany = (uj_szel_kmh > 1.0f) ? "Hatszel" :
                        (uj_szel_kmh < -1.0f) ? "Szembeszel" : "Szelcsend";
    printf("\n[SZELMODELL - %s] %s (%+.0f km/h) | GS: %.0f km/h\n",
           j->jaratszam, irany, uj_szel_kmh, szelGroundSpeedKmh(uj_szel_kmh));
    printf("   Repulesi ido: %.2f h -> %.2f h (%+.1f min)\n",
           regi_ora, uj_ora, (uj_ora - regi_ora) * 60.0f);
    printf("   Kerozin:      %.1f kg -> %.1f kg (%+.1f kg)\n",
           regi_uzem, uj_uzem, uj_uzem - regi_uzem);

    occNaploRogzit(OCC_KESES, (uj_szel_kmh <= -100.0f) ? OCC_WARN : OCC_INFO,
                   j->jaratszam, "Szel frissitve: %+.0f km/h (%s | GS %.0f km/h | %.2f h)",
                   uj_szel_kmh, irany, szelGroundSpeedKmh(uj_szel_kmh), uj_ora);
    fdrEsemenyRogzit(j, "SZEL", "%s %+.0f km/h -> GS %.0f km/h, ido %.2f h",
                     irany, uj_szel_kmh, szelGroundSpeedKmh(uj_szel_kmh), uj_ora);

    /* Ha a szembeszel meghosszabbitotta az utat, ellenorizzuk ugyanazon gep kovetkezo aktiv jaratat */
    if (j->gep_idx >= 0 && j->allapot != LESZALLT && j->allapot != ELMARADT)
    {
        time_t legkorabbi_kov = j->indulasi_ido + (time_t)(uj_ora * 3600.0f + 0.5f) + FORDULOIDO_MP;
        int kov_idx = -1;
        for (int k = 0; k < jaratok_szama; k++)
        {
            if (k == idx) continue;
            if (jaratok[k].gep_idx == j->gep_idx &&
                    jaratok[k].allapot != LESZALLT &&
                    jaratok[k].allapot != ELMARADT &&
                    jaratok[k].indulasi_ido >= j->indulasi_ido)
            {
                if (kov_idx == -1 || jaratok[k].indulasi_ido < jaratok[kov_idx].indulasi_ido)
                {
                    kov_idx = k;
                }
            }
        }
        if (kov_idx != -1 && jaratok[kov_idx].indulasi_ido < legkorabbi_kov)
        {
            int csuszas = (int)((difftime(legkorabbi_kov, jaratok[kov_idx].indulasi_ido) + 59.0) / 60.0);
            if (csuszas > 0)
            {
                printf("[SZEL -> DOMINO] %s kesobbi erkezese miatt %s +%d min forduloido-csuszast kap!\n",
                       j->jaratszam, jaratok[kov_idx].jaratszam, csuszas);
                alkalmazKesesEsDomino(jaratok, jaratok_szama, kov_idx, csuszas, KESES_OK_DOMINO);
            }
        }
    }
}

static int crewTagBenneVanE(const Jarat *j, int crew_id)
{
    for (int i = 0; i < j->crew_db; i++)
    {
        if (j->crew_ids[i] == crew_id) return 1;
    }
    return 0;
}

static void alkalmazSzimulaltJarat(CrewMember *szim, const Jarat *j)
{
    float rep_ora = jaratRepulesiIdoOra(j);
    time_t erkezes_ido = j->indulasi_ido + (time_t)(rep_ora * 3600.0f);
    time_t jelentkezes_ido = j->indulasi_ido - JELENTKEZES_MP; /* <-- UJ */
    double piheno_mp = (szim->utolso_szolgalat_vege > 0)
                       ? difftime(jelentkezes_ido, szim->utolso_szolgalat_vege) /* <-- ATIRVA */
                       : (double)MIN_PIHENOIDO_SEC;

    if (szim->aktualis_fdp_kezdete == 0 || piheno_mp >= (double)MIN_PIHENOIDO_SEC)
    {
        szim->aktualis_fdp_kezdete = jelentkezes_ido; /* <-- ATIRVA */
        szim->napi_repult_ora = 0.0f;
        szim->napi_szektorok_szama = 0;
    }

    strcpy(szim->aktualis_repter, j->erkezo_repter);
    szim->napi_repult_ora += rep_ora;
    szim->heti_repult_ora += rep_ora;
    szim->havi_repult_ora += rep_ora;
    szim->napi_szektorok_szama += 1;
    szim->utolso_szolgalat_vege = erkezes_ido;
}

static int cmpJaratPtrIdo(const void *a, const void *b)
{
    const Jarat *ja = *(const Jarat *const *)a;
    const Jarat *jb = *(const Jarat *const *)b;
    if (ja->indulasi_ido < jb->indulasi_ido) return -1;
    if (ja->indulasi_ido > jb->indulasi_ido) return 1;
    return 0;
}

/* Teljes beosztas-szintu FTL ellenorzes: figyelembe veszi a mar kiosztott, meg el nem indult jaratokat is */
int ellenorizCrewBeosztasLegality(const CrewMember *c, const Jarat *j, const Jarat jaratok[], int jaratok_szama, int csendes)
{
    if (c == NULL || j == NULL) return 0;

    if (jaratok == NULL || jaratok_szama <= 0)
    {
        return ellenorizCrewTagLegality(c, j, csendes);
    }

    const char *sz = szerepSzovegRovid(c->szerep);
    float j_ora = jaratRepulesiIdoOra(j);
    time_t j_veg = j->indulasi_ido + (time_t)(j_ora * 3600.0f);

    const Jarat **sorrend = (const Jarat **)malloc((size_t)(jaratok_szama + 1) * sizeof(const Jarat *));
    if (sorrend == NULL) return 0;
    int db = 0;

    /* 1. Atfedes- es 45 perces forduloido-ellenorzes a masik mar kiosztott aktiv jaratokkal */
    for (int k = 0; k < jaratok_szama; k++)
    {
        const Jarat *masik = &jaratok[k];
        if (masik == j) continue;
        if (masik->allapot == LESZALLT || masik->allapot == ELMARADT) continue;
        if (!crewTagBenneVanE(masik, c->id)) continue;

        float m_ora = jaratRepulesiIdoOra(masik);
        time_t m_veg = masik->indulasi_ido + (time_t)(m_ora * 3600.0f);

        if (j->indulasi_ido < m_veg && masik->indulasi_ido < j_veg)
        {
            if (!csendes)
            {
                struct tm t_ms = *localtime(&masik->indulasi_ido);
                struct tm t_me = *localtime(&m_veg);
                printf("[CREW ILLEGAL - BEOSZTAS ATFEDES] %s (%s) mar be van osztva a(z) %s jaratra (%02d:%02d-%02d:%02d)!\n",
                       c->nev, sz, masik->jaratszam, t_ms.tm_hour, t_ms.tm_min, t_me.tm_hour, t_me.tm_min);
            }
            free(sorrend);
            return 0;
        }

        if (j->indulasi_ido < m_veg + FORDULOIDO_MP && masik->indulasi_ido < j_veg + FORDULOIDO_MP)
        {
            if (!csendes)
            {
                double res_perc = (j->indulasi_ido >= m_veg)
                                  ? difftime(j->indulasi_ido, m_veg) / 60.0
                                  : difftime(masik->indulasi_ido, j_veg) / 60.0;
                printf("[CREW ILLEGAL - FORDULOIDO] %s (%s) a(z) %s es %s jarat kozott csak %.0f min van (min. %d min)!\n",
                       c->nev, sz, masik->jaratszam, j->jaratszam, res_perc, FORDULOIDO_MP / 60);
            }
            free(sorrend);
            return 0;
        }

        sorrend[db++] = masik;
    }

    if (db == 0)
    {
        free(sorrend);
        return ellenorizCrewTagLegality(c, j, csendes);
    }

    /* 2. Idorendi szimulacio a teljes betervezett lancon (pozicio + pihenoido + FDP + kumulativ orak) */
    sorrend[db++] = j;
    qsort(sorrend, (size_t)db, sizeof(const Jarat *), cmpJaratPtrIdo);

    CrewMember szim = *c;
    for (int i = 0; i < db; i++)
    {
        if (!ellenorizCrewTagLegality(&szim, sorrend[i], csendes))
        {
            if (!csendes && sorrend[i] != j)
            {
                printf("   -> (A(z) %s jarat beszurasa megsertene a mar betervezett %s jarat FTL/pozicio szabalyait!)\n",
                       j->jaratszam, sorrend[i]->jaratszam);
            }
            free(sorrend);
            return 0;
        }
        alkalmazSzimulaltJarat(&szim, sorrend[i]);
    }

    free(sorrend);
    return 1;
}

typedef struct
{
    int idx;
    float heti_ora;
    float havi_ora;
    int id;
} CrewJelolt;


static int cmpCrewTerheles(const void *a, const void *b)
{
    const CrewJelolt *ca = (const CrewJelolt *)a;
    const CrewJelolt *cb = (const CrewJelolt *)b;
    if (ca->heti_ora < cb->heti_ora) return -1;
    if (ca->heti_ora > cb->heti_ora) return 1;
    if (ca->havi_ora < cb->havi_ora) return -1;
    if (ca->havi_ora > cb->havi_ora) return 1;
    return ca->id - cb->id;
}

int autoAssignCrew(Jarat *j, const Jarat jaratok[], int jaratok_szama, CrewMember *roster, int roster_db, int csendes)
{
    if (j == NULL || roster == NULL || roster_db <= 0) return 0;

    CrewJelolt *jeloltek = (CrewJelolt *)malloc((size_t)roster_db * sizeof(CrewJelolt));
    if (jeloltek == NULL) return 0;

    for (int i = 0; i < roster_db; i++)
    {
        float tervezett_plusz = 0.0f;
        if (jaratok != NULL && jaratok_szama > 0)
        {
            for (int k = 0; k < jaratok_szama; k++)
            {
                if (&jaratok[k] != j &&
                        jaratok[k].allapot != LESZALLT &&
                        jaratok[k].allapot != ELMARADT &&
                        crewTagBenneVanE(&jaratok[k], roster[i].id))
                {
                    tervezett_plusz += jaratRepulesiIdoOra(&jaratok[k]);
                }
            }
        }
        jeloltek[i].idx = i;
        jeloltek[i].heti_ora = roster[i].heti_repult_ora + tervezett_plusz;
        jeloltek[i].havi_ora = roster[i].havi_repult_ora + tervezett_plusz;
        jeloltek[i].id = roster[i].id;
    }

    qsort(jeloltek, (size_t)roster_db, sizeof(CrewJelolt), cmpCrewTerheles);

    int cpt_id = -1;
    int fo_id  = -1;
    int cc_ids[OPT_CABIN_CREW] = {-1, -1};
    int cc_db  = 0;

    if (!csendes)
    {
        printf("\n--- [CREW AUTO-ASSIGN & FTL LEGALITY: %s (%s -> %s | %.2f h)] ---\n",
               j->jaratszam, j->indulo_repter, j->erkezo_repter, jaratRepulesiIdoOra(j));
    }

    for (int i = 0; i < roster_db; i++)
    {
        const CrewMember *c = &roster[jeloltek[i].idx];

        if (c->szerep == ROLE_CAPTAIN && cpt_id != -1) continue;
        if (c->szerep == ROLE_FIRST_OFFICER && fo_id != -1) continue;
        if (c->szerep == ROLE_CABIN_CREW && cc_db >= OPT_CABIN_CREW) continue;

        if (ellenorizCrewBeosztasLegality(c, j, jaratok, jaratok_szama, csendes))
        {
            if (c->szerep == ROLE_CAPTAIN)            cpt_id = c->id;
            else if (c->szerep == ROLE_FIRST_OFFICER) fo_id = c->id;
            else if (c->szerep == ROLE_CABIN_CREW)    cc_ids[cc_db++] = c->id;
        }
    }

    free(jeloltek);

    if (cpt_id == -1 || fo_id == -1 || cc_db < MIN_CABIN_CREW)
    {
        j->crew_db = 0;
        for (int i = 0; i < MAX_CREW_PER_JARAT; i++) j->crew_ids[i] = 0;

        if (!csendes)
        {
            printf("[!!! CREW LEGALITY HIBA !!!] Nem allithato ossze legalis szemelyzet a(z) %s jarathoz!\n", j->jaratszam);
            printf("   Hianyzo szerepkorok:%s%s%s\n",
                   (cpt_id == -1) ? " [Kapitany]" : "",
                   (fo_id == -1) ? " [Elso tiszt]" : "",
                   (cc_db < MIN_CABIN_CREW) ? " [Utaskisero]" : "");
        }
        occNaploRogzit(OCC_SZEMELYZET, OCC_CRIT, j->jaratszam, "Szemelyzet-beosztas sikertelen (nincs FTL-legalis csapat)");
        return 0;
    }

    j->crew_db = 0;
    j->crew_ids[j->crew_db++] = cpt_id;
    j->crew_ids[j->crew_db++] = fo_id;
    for (int i = 0; i < cc_db; i++)
    {
        j->crew_ids[j->crew_db++] = cc_ids[i];
    }

    if (!csendes)
    {
        printf("[CREW OK] Legalis szemelyzet osszeallitva (%d fo):\n", j->crew_db);
        for (int k = 0; k < j->crew_db; k++)
        {
            for (int r = 0; r < roster_db; r++)
            {
                if (roster[r].id == j->crew_ids[k])
                {
                    printf("   -> [%-3s] #%-3d %-20s | Repter: %s | Heti: %4.1f h | Havi: %5.1f h\n",
                           szerepSzovegRovid(roster[r].szerep), roster[r].id, roster[r].nev,
                           roster[r].aktualis_repter, roster[r].heti_repult_ora, roster[r].havi_repult_ora);
                    break;
                }
            }
        }
    }
    occNaploRogzit(OCC_SZEMELYZET, OCC_INFO, j->jaratszam, "Szemelyzet beosztva (%d fo: CPT=#%d, FO=#%d, CC=%d fo)", j->crew_db, cpt_id, fo_id, cc_db);
    return 1;
}

void frissitCrewJaratUtan(const Jarat *j, CrewMember *roster, int roster_db)
{
    if (j == NULL || roster == NULL || j->crew_db <= 0) return;

    float rep_ora = jaratRepulesiIdoOra(j);
    time_t erkezes_ido = (j->tenyleges_erkezes_ido > 0) ? j->tenyleges_erkezes_ido : (j->indulasi_ido + (time_t)(rep_ora * 3600.0f + 0.5f));
    time_t jelentkezes_ido = j->indulasi_ido - JELENTKEZES_MP; /* <-- UJ */

    printf("\n[CREW NAPLO FRISSITES] %s leszallt (%s -> %s | +%.2f h):\n",
           j->jaratszam, j->indulo_repter, j->erkezo_repter, rep_ora);

    for (int k = 0; k < j->crew_db; k++)
    {
        for (int r = 0; r < roster_db; r++)
        {
            if (roster[r].id == j->crew_ids[k])
            {
                CrewMember *c = &roster[r];
                double piheno_mp = (c->utolso_szolgalat_vege > 0)
                                   ? difftime(jelentkezes_ido, c->utolso_szolgalat_vege) /* <-- ATIRVA */
                                   : (double)MIN_PIHENOIDO_SEC;

                if (c->aktualis_fdp_kezdete == 0 || piheno_mp >= (double)MIN_PIHENOIDO_SEC)
                {
                    c->aktualis_fdp_kezdete = jelentkezes_ido; /* <-- ATIRVA */
                    c->napi_repult_ora = 0.0f;
                    c->napi_szektorok_szama = 0;
                }

                strcpy(c->aktualis_repter, j->erkezo_repter);
                c->napi_repult_ora += rep_ora;
                c->heti_repult_ora += rep_ora;
                c->havi_repult_ora += rep_ora;
                c->napi_szektorok_szama += 1;
                c->utolso_szolgalat_vege = erkezes_ido;

                printf("   -> %-18s (%-3s) | Pozicio: %s | Napi: %.1f h (%d szek) | Heti: %.1f h | Havi: %.1f h\n",
                       c->nev, szerepSzovegRovid(c->szerep), c->aktualis_repter,
                       c->napi_repult_ora, c->napi_szektorok_szama,
                       c->heti_repult_ora, c->havi_repult_ora);
                break;
            }
        }
    }
    occNaploRogzit(OCC_SZEMELYZET, OCC_INFO, j->jaratszam, "Leszallas utani crew frissites: %d fo pozicioja -> %s (+%.2f h)", j->crew_db, j->erkezo_repter, rep_ora);
}

void szimulalIdoMulast(CrewMember *roster, int roster_db, int napok)
{
    if (roster == NULL || roster_db <= 0 || napok <= 0) return;

    float heti_szorzo = (napok >= 7)  ? 0.0f : ((7.0f - (float)napok) / 7.0f);
    float havi_szorzo = (napok >= 28) ? 0.0f : ((28.0f - (float)napok) / 28.0f);

    for (int i = 0; i < roster_db; i++)
    {
        CrewMember *c = &roster[i];
        c->aktualis_fdp_kezdete = 0;
        c->napi_repult_ora = 0.0f;
        c->napi_szektorok_szama = 0;
        if (c->utolso_szolgalat_vege > 0)
        {
            c->utolso_szolgalat_vege -= (time_t)napok * 86400;
        }
        c->heti_repult_ora *= heti_szorzo;
        c->havi_repult_ora *= havi_szorzo;
    }

    printf("[IDO SZIMULACIO] +%d nap eltelt: napi FDP/szektorok nullazva, 7 napos es 28 napos ablak frissitve.\n", napok);
}

void crewKezeloMenu(CrewMember roster[], int roster_db, Jarat jaratok[], int jaratok_szama)
{
    while (1)
    {
        time_t most = szimMost();
        printf("\n============================================= CREW ROSTER & FTL LEGALITY =============================================\n");
        printf("ID  | Nev                  | Sz. | Repter | Muszak / Piheno  | Napi (Szek) | Heti / 60h | Havi / 100h | Allapot\n");
        printf("----+----------------------+-----+--------+------------------+-------------+------------+-------------+----------\n");
        for (int i = 0; i < roster_db; i++)
        {
            const CrewMember *c = &roster[i];
            char fdp_str[32];
            if (c->aktualis_fdp_kezdete > 0)
            {
                double fdp_h = difftime(most, c->aktualis_fdp_kezdete) / 3600.0;
                if (fdp_h < 0.0) fdp_h = 0.0;
                snprintf(fdp_str, sizeof(fdp_str), "FDP: %4.1f h", fdp_h);
            }
            else if (c->utolso_szolgalat_vege > 0)
            {
                double pih_h = difftime(most, c->utolso_szolgalat_vege) / 3600.0;
                if (pih_h < 0.0) pih_h = 0.0;
                snprintf(fdp_str, sizeof(fdp_str), "Pih: %4.1f h", pih_h);
            }
            else
            {
                strcpy(fdp_str, "Pihent (OK)");
            }

            printf("%3d | %-20s | %-3s |  %-4s  | %-16s | %4.1f h (%d)  |  %5.1f h   |   %6.1f h  | %s\n",
                   c->id, c->nev, szerepSzovegRovid(c->szerep), c->aktualis_repter,
                   fdp_str, c->napi_repult_ora, c->napi_szektorok_szama,
                   c->heti_repult_ora, c->havi_repult_ora,
                   c->elerheto ? "[AKTIV]" : "[INAKTIV]");
        }
        printf("======================================================================================================================\n");
        printf("  1. Automatikus szemelyzet-beosztas jaratra (autoAssignCrew)\n");
        printf("  2. Teljes FTL Legality audit egy jaratra (minden tag ellenorzese)\n");
        printf("  3. Szemelyzeti tag pozicionalasa (Deadhead repter) vagy elerhetoseg valtasa\n");
        printf("  4. Idomulas szimulacioja (1 - 28 nap -> 7/28 napos ablak es pihenoido)\n");
        printf("  5. Vissza a fomenube\n");

        int op = beolvasInt("Valasztas (1-5): ", 1, 5);
        if (op == 5) break;

        if (op == 1)
        {
            int j_idx = beolvasInt("Melyik jarathoz osszunk be szemelyzetet?: ", 1, jaratok_szama) - 1;
            autoAssignCrew(&jaratok[j_idx], jaratok, jaratok_szama, roster, roster_db, 0);
        }
        else if (op == 2)
        {
            int j_idx = beolvasInt("Melyik jaratra fusson a teljes FTL audit?: ", 1, jaratok_szama) - 1;
            printf("\n--- TELJES FTL AUDIT: %s (%s -> %s | %.2f h) ---\n",
                   jaratok[j_idx].jaratszam, jaratok[j_idx].indulo_repter,
                   jaratok[j_idx].erkezo_repter, jaratRepulesiIdoOra(&jaratok[j_idx]));
            int legal_db = 0;
            for (int i = 0; i < roster_db; i++)
            {
                if (ellenorizCrewBeosztasLegality(&roster[i], &jaratok[j_idx], jaratok, jaratok_szama, 0))
                {
                    printf("[CREW LEGAL  - OK] %s (%s) beoszthato.\n",
                           roster[i].nev, szerepSzovegRovid(roster[i].szerep));
                    legal_db++;
                }
            }
            printf("Osszesites: %d / %d szemelyzeti tag legalis erre a jaratra.\n", legal_db, roster_db);
        }
        else if (op == 3)
        {
            int c_id = beolvasInt("Modositando szemelyzeti tag ID (pl. 101-304): ", 100, 999);
            int talalt = -1;
            for (int i = 0; i < roster_db; i++)
                if (roster[i].id == c_id)
                {
                    talalt = i;
                    break;
                }

            if (talalt == -1)
            {
                printf("[!] Ismeretlen ID (%d)!\n", c_id);
                continue;
            }
            int alop = beolvasInt("Muvelet (1 = Deadhead repter-athelyezes, 2 = Elerhetoseg 0/1 valtasa): ", 1, 2);
            if (alop == 1)
            {
                char uj_repter[5];
                beolvasString("Uj repter IATA/ICAO kod (pl. BUD, FRA): ", uj_repter, (int)sizeof(uj_repter));
                for (int k = 0; uj_repter[k] != '\0'; k++)
                    uj_repter[k] = (char)toupper((unsigned char)uj_repter[k]);
                strcpy(roster[talalt].aktualis_repter, uj_repter);
                printf("[OK] %s uj tartozkodasi helye: %s\n", roster[talalt].nev, roster[talalt].aktualis_repter);
                occNaploRogzit(OCC_SZEMELYZET, OCC_INFO, roster[talalt].aktualis_repter, "Deadhead pozicionalas: #%d %s (%s) -> %s", roster[talalt].id,
                               roster[talalt].nev, szerepSzovegRovid(roster[talalt].szerep), roster[talalt].aktualis_repter);
            }
            else
            {
                roster[talalt].elerheto = !roster[talalt].elerheto;
                printf("[OK] %s uj statusza: %s\n", roster[talalt].nev, roster[talalt].elerheto ? "AKTIV" : "INAKTIV");
                occNaploRogzit(OCC_SZEMELYZET, OCC_WARN, roster[talalt].aktualis_repter, "Elerhetoseg valtas: #%d %s (%s) -> %s",
                               roster[talalt].id, roster[talalt].nev, szerepSzovegRovid(roster[talalt].szerep), roster[talalt].elerheto ? "AKTIV" : "INAKTIV");
            }
        }
        else if (op == 4)
        {
            int napok = beolvasInt("Hany nap teljen el? (1 - 28 nap): ", 1, 28);
            szimulalIdoMulast(roster, roster_db, napok);
        }
    }
}

/* ==================== FIZIKA, ULESTERKEP ES CARGO LOADMASTER ==================== */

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

    /* Fajlagos terfogat: normal 0.004, torekeny 0.005, tulmeretes 0.006 m^3/kg */
    float suruseg = (u->poggyasz_kezeles == KEZELES_TULMERETES) ? 0.006f :
                    (u->poggyasz_kezeles == KEZELES_TOREKENY)   ? 0.005f : 0.004f;
    u->poggyasz_terfogat = u->poggyasz_tomeg * suruseg;

    if (u->poggyasz_kezeles != KEZELES_NORMAL) u->rakter_zona = ZONA_BULK_SPEC;
    else if (u->poggyasz_prioritas == 1)       u->rakter_zona = ZONA_ELSO_FWD;
    else                                       u->rakter_zona = ZONA_HATSO_AFT;
}

static const float RAKTER_MAX_TOMEG[4] =
{
    0.0f, RAKTER_MAX_TOMEG_FWD, RAKTER_MAX_TOMEG_AFT, RAKTER_MAX_TOMEG_BULK
};
static const float RAKTER_MAX_TERF[4] =
{
    0.0f, RAKTER_MAX_TERF_FWD, RAKTER_MAX_TERF_AFT, RAKTER_MAX_TERF_BULK
};

void kiszamolRakterTerheles(const Jarat *j, float akt_tomeg[4], float akt_terfogat[4], int akt_db[4])
{
    for (int z = 0; z < 4; z++)
    {
        akt_tomeg[z] = 0.0f;
        akt_terfogat[z] = 0.0f;
        akt_db[z] = 0;
    }

    for (int r = 0; r < SOROK; r++)
    {
        for (int c = 0; c < OSZLOPOK; c++)
        {
            const Utas *u = &j->ulesek[r][c];
            if (u->foglalt && u->poggyasz_tomeg > 0.0f)
            {
                int z = (int)u->rakter_zona;
                if (z >= 1 && z <= 3)
                {
                    float terf = (u->poggyasz_terfogat > 0.0f) ? u->poggyasz_terfogat : (u->poggyasz_tomeg * 0.004f);
                    akt_tomeg[z]    += u->poggyasz_tomeg;
                    akt_terfogat[z] += terf;
                    akt_db[z]++;
                }
            }
        }
    }
}

/* Dinamikus CG-alapu Loadmaster elhelyezes:
 * 1) Zonanenti m^3 es kg limit ellenorzese
 * 2) Valos ideju X_CG alapjan egyensulyozza az 1-FWD es 2-AFT rakteret (faroknehezseg ellen)
 * Visszateres: 1 = elhelyezve, 0 = elutasitva (minden megengedett zona megtelt).
 */
int rakterElhelyezPoggyasz(const Jarat *j, Utas *u, int csendes)
{
    if (u->poggyasz_tomeg <= 0.0f)
    {
        u->poggyasz_terfogat = 0.0f;
        u->rakter_zona = ZONA_KEZIPOGGYASZ;
        return 1;
    }

    if (u->poggyasz_terfogat <= 0.0f)
    {
        float suruseg = (u->poggyasz_kezeles == KEZELES_TULMERETES) ? 0.006f :
                        (u->poggyasz_kezeles == KEZELES_TOREKENY)   ? 0.005f : 0.004f;
        u->poggyasz_terfogat = u->poggyasz_tomeg * suruseg;
    }

    float akt_tomeg[4], akt_terf[4];
    int akt_db[4];
    kiszamolRakterTerheles(j, akt_tomeg, akt_terf, akt_db);

    float akt_cg_x = 4.40f;
    kiszamolFizika(j, NULL, NULL, &akt_cg_x, NULL, NULL);

    RakterZona sorrend[3];
    int jeloltek_db = 0;
    int cg_kiegyensulyozas_aktiv = 0;

    if (u->poggyasz_kezeles != KEZELES_NORMAL)
    {
        /* Torekeny / tulmeretes poggyasz kizarolag a 3-BULK specialis zonaba mehet */
        sorrend[0] = ZONA_BULK_SPEC;
        jeloltek_db = 1;
    }
    else if (u->poggyasz_prioritas == 1)
    {
        /* First Class Priority: alapbol 1-FWD, de eros orrnehezsegnel (< 4.30 m) 2-AFT-ba terel */
        if (akt_cg_x < 4.30f)
        {
            sorrend[0] = ZONA_HATSO_AFT;
            sorrend[1] = ZONA_ELSO_FWD;
            sorrend[2] = ZONA_BULK_SPEC;
            cg_kiegyensulyozas_aktiv = 1;
        }
        else
        {
            sorrend[0] = ZONA_ELSO_FWD;
            sorrend[1] = ZONA_HATSO_AFT;
            sorrend[2] = ZONA_BULK_SPEC;
        }
        jeloltek_db = 3;
    }
    else
    {
        /* Economy: dinamikus Loadmaster CG-szabalyozas faroknehezseg ellen.
         * Ha X_CG > 4.40 m (vagy egyensulyban a 2-AFT mar nehezebb), az 1-FWD kap elsobbseget. */
        if (akt_cg_x > 4.4005f ||
                (fabsf(akt_cg_x - 4.40f) <= 0.0005f && akt_tomeg[ZONA_HATSO_AFT] > akt_tomeg[ZONA_ELSO_FWD]))
        {
            sorrend[0] = ZONA_ELSO_FWD;
            sorrend[1] = ZONA_HATSO_AFT;
            sorrend[2] = ZONA_BULK_SPEC;
            cg_kiegyensulyozas_aktiv = 1;
        }
        else
        {
            sorrend[0] = ZONA_HATSO_AFT;
            sorrend[1] = ZONA_ELSO_FWD;
            sorrend[2] = ZONA_BULK_SPEC;
        }
        jeloltek_db = 3;
    }

    RakterZona elsdleges = sorrend[0];
    for (int i = 0; i < jeloltek_db; i++)
    {
        int z = (int)sorrend[i];
        if (akt_tomeg[z] + u->poggyasz_tomeg <= RAKTER_MAX_TOMEG[z] + 1e-3f &&
                akt_terf[z] + u->poggyasz_terfogat <= RAKTER_MAX_TERF[z] + 1e-4f)
        {
            u->rakter_zona = sorrend[i];
            if (!csendes)
            {
                if (sorrend[i] != elsdleges)
                {
                    int ez = (int)elsdleges;
                    printf("[RAKTER - ATHELYEZES] %s megtelt (%.2f/%.2f m^3, %.0f/%.0f kg) -> atiranyitva: %s!\n",
                           zonaSzovegRovid(elsdleges), akt_terf[ez], RAKTER_MAX_TERF[ez],
                           akt_tomeg[ez], RAKTER_MAX_TOMEG[ez], zonaSzovegRovid(sorrend[i]));
                }
                else if (cg_kiegyensulyozas_aktiv)
                {
                    printf("[LOADMASTER AUTO-TRIM] X_CG = %.4f m -> poggyasz kiegyensulyozas celjabol a(z) %s zonaba kerult.\n",
                           akt_cg_x, zonaSzovegRovid(sorrend[i]));
                }
            }
            return 1;
        }
    }

    if (!csendes)
    {
        printf("[RAKTER TELE - ELUTASITVA] A poggyasz (%.1f kg | %.3f m^3) nem fer el a rakterben!\n",
               u->poggyasz_tomeg, u->poggyasz_terfogat);
        for (int i = 0; i < jeloltek_db; i++)
        {
            int z = (int)sorrend[i];
            printf("   -> %-6s: %.2f / %.2f m^3 | %.1f / %.1f kg\n",
                   zonaSzovegRovid(sorrend[i]), akt_terf[z], RAKTER_MAX_TERF[z],
                   akt_tomeg[z], RAKTER_MAX_TOMEG[z]);
        }
    }
    return 0;
}

void kiszamolFizika(const Jarat *j, float *out_uzemanyag, float *out_ossz_tomeg, float *out_cg_x, float *out_cg_y, int *out_utas_db)
{
    float ures_tomeg = (j->ures_tomeg > 0.0f) ? j->ures_tomeg : (j->mtow * 0.82f);
    float utas_nyomatek_x = 0.0f;
    float nyomatek_y = 0.0f;
    float hasznos_teher = 0.0f;
    int utas_db = 0;

    float y_koord[OSZLOPOK] = {-1.2f, -0.4f, 0.4f, 1.2f}; /* m */

    for (int r = 0; r < SOROK; r++)
    {
        float x_koord = 1.7f + (r * 0.60f); /* 1. sor = 1.7 m ... 10. sor = 7.1 m, kozep = 4.4 m */
        for (int c = 0; c < OSZLOPOK; c++)
        {
            if (j->ulesek[r][c].foglalt)
            {
                const Utas *u = &j->ulesek[r][c];
                float m_utas = u->utas_tomeg;
                float m_pogy = u->poggyasz_tomeg;

                float pogy_x = x_koord;
                if (u->rakter_zona == ZONA_ELSO_FWD)       pogy_x = 2.0f;
                else if (u->rakter_zona == ZONA_HATSO_AFT) pogy_x = 6.8f;
                else if (u->rakter_zona == ZONA_BULK_SPEC) pogy_x = 4.4f;

                hasznos_teher += (m_utas + m_pogy);
                utas_nyomatek_x += (m_utas * x_koord) + (m_pogy * pogy_x);
                nyomatek_y += m_utas * y_koord[c];
                utas_db++;
            }
        }
    }

    float terheles_szorzo = 1.0f + (hasznos_teher / 25000.0f);
    float szel_szorzo     = szelUzemanyagSzorzo(j->szel_kmh);
    float uzemanyag       = j->tavolsag_km * j->fogyasztas_kg_km * terheles_szorzo * szel_szorzo;
    float ossz_tomeg = ures_tomeg + hasznos_teher + uzemanyag;
    float cg_x = (ures_tomeg * 4.40f + utas_nyomatek_x + uzemanyag * 4.40f) / ossz_tomeg;
    float cg_y = (hasznos_teher > 0.0f) ? (nyomatek_y / hasznos_teher) : 0.0f;

    if (out_uzemanyag)  *out_uzemanyag  = uzemanyag;
    if (out_ossz_tomeg) *out_ossz_tomeg = ossz_tomeg;
    if (out_cg_x)       *out_cg_x       = cg_x;
    if (out_cg_y)       *out_cg_y       = cg_y;
    if (out_utas_db)    *out_utas_db    = utas_db;
}

void sulypontEsUzemanyagSzamitas(const Jarat *j)
{
    float uzemanyag, ossz_tomeg, cg_x, cg_y;
    int utas_db;
    kiszamolFizika(j, &uzemanyag, &ossz_tomeg, &cg_x, &cg_y, &utas_db);

    const char *x_status = (cg_x >= 4.25f && cg_x <= 4.55f) ? "[OK - ZOLD ZONA]" :
                           (cg_x < 4.25f ? "[FIGYELEM - ORRNEHEZ!]" : "[FIGYELEM - FAROKNEHEZ!]");
    const char *y_status = (fabsf(cg_y) <= 0.15f) ? "[OK - EGYENSULYBAN]" :
                           (cg_y < 0.0f ? "[BALRA BILLEN]" : "[JOBBRA BILLEN]");
    const char *mtow_st  = (ossz_tomeg <= j->mtow) ? "[OK]" : "[!!! MTOW TULLEPES !!!]";

    printf("\n--- FIZIKAI TELEMETRIA ES SULYPONT (WEIGHT & BALANCE) ---\n");
    printf(" Utasok: %d/%d fo | Overbooking/Varolista: %d/%d fo\n",
           utas_db, SOROK * OSZLOPOK, j->varolista.db, j->max_overbooking);
    printf(" Felszallotomeg (TOW): %.1f kg / MTOW: %.1f kg %s\n", ossz_tomeg, j->mtow, mtow_st);
    printf(" Szukseges kerozin:    %.1f kg (Tav: %.1f km | Fajlagos: %.2f kg/km)\n",
           uzemanyag, j->tavolsag_km, j->fogyasztas_kg_km);
    printf(" Szel / Ground Speed:  %+.0f km/h (%s) | GS: %.0f km/h | Rep.ido: %.2f h\n", j->szel_kmh,
           (j->szel_kmh > 1.0f) ? "Hatszel" : (j->szel_kmh < -1.0f) ? "Szembeszel" : "Szelcsend",
           szelGroundSpeedKmh(j->szel_kmh), jaratRepulesiIdoOra(j));
    printf(" Hossziranyu CG (X):   %.3f m (Cel: 4.400 m) %s\n", cg_x, x_status);
    printf(" Keresztiranyu CG (Y): %+.3f m (Cel: 0.000 m) %s\n", cg_y, y_status);
}

void sulypontElorejelzes(Jarat *j, int s, int c, const Utas *jelolt)
{
    float regi_uzem, regi_tomeg, regi_x, regi_y;
    float uj_uzem, uj_tomeg, uj_x, uj_y;

    /* 1. Jelenlegi allapot */
    kiszamolFizika(j, &regi_uzem, &regi_tomeg, &regi_x, &regi_y, NULL);

    /* 2. Ideiglenes beultetes -> szamitas -> eredeti allapot visszaallitasa */
    Utas eredeti = j->ulesek[s][c];
    Utas teszt = *jelolt;
    teszt.foglalt = 1;
    j->ulesek[s][c] = teszt;

    kiszamolFizika(j, &uj_uzem, &uj_tomeg, &uj_x, &uj_y, NULL);
    j->ulesek[s][c] = eredeti;

    float dx = uj_x - regi_x;
    float dy = uj_y - regi_y;
    float dtomeg = uj_tomeg - regi_tomeg;
    float duzem = uj_uzem - regi_uzem;

    printf("\n--- SULYPONT-ELOREJELZES (HA IDE UL: %d%c | Rakter: %s) ---\n",
           s + 1, 'A' + c, zonaSzovegRovid(jelolt->rakter_zona));
    printf(" X_CG (hosszirany):  %.4f m -> %.4f m  (Valtozas: %+.4f m / %+.1f mm)\n",
           regi_x, uj_x, dx, dx * 1000.0f);
    printf(" Y_CG (keresztirany): %+.3f m -> %+.3f m  (Valtozas: %+.3f m)\n",
           regi_y, uj_y, dy);
    printf(" Felszallotomeg:     %.1f kg -> %.1f kg (Valtozas: %+.1f kg | Kerozin: %+.1f kg)\n",
           regi_tomeg, uj_tomeg, dtomeg, duzem);

    if (uj_tomeg > j->mtow)
    {
        printf(" [!!! FIGYELEM !!!] Ezzel a foglalassal a gep atlepi az MTOW hatart (%.1f kg)!\n", j->mtow);
    }
    if (uj_x < 4.25f || uj_x > 4.55f)
    {
        printf(" [FIGYELEM] A hossziranyu sulypont (X_CG) kilep a zold zonabol (4.25 - 4.55 m)!\n");
    }
    if (fabsf(uj_y) > 0.15f)
    {
        printf(" [FIGYELEM] A keresztiranyu sulypont (Y_CG) erosebben billen (%s)!\n",
               (uj_y < 0.0f) ? "BALRA" : "JOBBRA");
    }
    printf("-----------------------------------------------------------\n");
}

void terkepKirajzolasa(const Jarat *j)
{
    printf("\n================ ULESTERKEP: %s -> %s (%s) ================\n",
           j->jaratszam, j->celallomas, j->lajstromjel);
    printf(" Jelmagyarazat: [  ] Szabad | [XX] Kifizetett | [??] Fizetesre var\n");
    printf(" Felarak: Ablak (A, D) +%d HUF | Folyoso (B, C) Alapar | 5. sor (18+) +15%%\n", ABLAK_FELAR_HUF);
    printf("--------------------------------------------------------------------------\n");
    printf(" Sor |   A    B   | Folyoso |   C    D   | Osztaly\n");
    printf("-----+------------+---------+------------+--------------------------------\n");
    for (int r = 0; r < SOROK; r++)
    {
        printf(" %2d  | ", r + 1);
        for (int c = 0; c < OSZLOPOK; c++)
        {
            if (c == 2) printf(" |  | |  | ");
            if (!j->ulesek[r][c].foglalt)
                printf("[  ] ");
            else if (j->ulesek[r][c].fiz_allapot == FIZETESRE_VAR)
                printf("[??] ");
            else
                printf("[XX] ");
        }
        const char *oszt = (r < 2) ? "First Class (VIP +40%)" :
                           (r == EXIT_ROW_IDX) ? "Veszkijarat (18+, +15%)" : "Economy";
        printf(" | %s\n", oszt);
    }
    printf("==========================================================================\n");
    sulypontEsUzemanyagSzamitas(j);
}

void rakterOptimalizalas(Jarat *j)
{

    const char *zona_nev[4]     = {"Kezipoggyasz", "1. ELSO (FWD, X=2.0m)", "2. HATSO (AFT, X=6.8m)", "3. SPECIALIS (BULK, X=4.4m)"};

    float akt_tomeg[4]    = {0};
    float akt_terfogat[4] = {0};
    int   akt_db[4]       = {0};

    kiszamolRakterTerheles(j, akt_tomeg, akt_terfogat, akt_db);

    float regi_cg_x;
    kiszamolFizika(j, NULL, NULL, &regi_cg_x, NULL, NULL);

    printf("\n================ [CARGO LOADMASTER: RAKTER ES POGGYASZ OPTIMALIZALAS] ================\n");
    printf(" Optimalizalas elotti hossziranyu sulypont (X_CG): %.3f m (Cel: 4.400 m)\n", regi_cg_x);

    int atpakolasok = 0;
    for (int iter = 0; iter < 40; iter++)
    {
        float cg_x;
        kiszamolFizika(j, NULL, NULL, &cg_x, NULL, NULL);
        float jelenlegi_hiba = fabsf(cg_x - 4.40f);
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
                        if (akt_tomeg[cel] + u->poggyasz_tomeg <= RAKTER_MAX_TOMEG[cel] + 1e-3f &&
                                akt_terfogat[cel] + u->poggyasz_terfogat <= RAKTER_MAX_TERF[cel] + 1e-4f)
                        {
                            u->rakter_zona = cel;
                            float teszt_cg_x;
                            kiszamolFizika(j, NULL, NULL, &teszt_cg_x, NULL, NULL);
                            u->rakter_zona = forras;

                            float teszt_hiba = fabsf(teszt_cg_x - 4.40f);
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

    printf("\n--- RAKTER ZONAK ALLAPOTA OPTIMALIZALAS UTAN (%d db atpakolas) ---\n", atpakolasok);
    printf("%-28s | %-7s | %-18s | %-26s\n", "Rakter Zona", "Darab", "Tomeg (kg)", "Terfogat (m^3 / %)");
    printf("-----------------------------+---------+--------------------+---------------------------\n");
    for (int z = 1; z <= 3; z++)
    {
        float terf_szaz = (RAKTER_MAX_TERF[z] > 0.0f) ? (akt_terfogat[z] / RAKTER_MAX_TERF[z]) * 100.0f : 0.0f;
        printf("%-28s | %4d db | %6.1f / %6.1f kg | %5.3f / %5.2f m^3 (%5.1f %%)\n",
               zona_nev[z], akt_db[z], akt_tomeg[z], RAKTER_MAX_TOMEG[z],
               akt_terfogat[z], RAKTER_MAX_TERF[z], terf_szaz);
    }
    printf("======================================================================================\n");
}

void automatikusKiegyensulyozas(Jarat *j)
{
    printf("\n--- AUTOMATIKUS KERESZTIRANYU SULYPONT-KIEGYENSULYOZAS (AUTO-TRIM Y_CG) ---\n");
    float cg_y;
    kiszamolFizika(j, NULL, NULL, NULL, &cg_y, NULL);
    int atultetesek = 0;

    for (int iter = 0; iter < 20; iter++)
    {
        kiszamolFizika(j, NULL, NULL, NULL, &cg_y, NULL);
        if (fabsf(cg_y) < 0.03f) break;

        int forras_c_start = (cg_y > 0.0f) ? 2 : 0;
        int cel_c_start    = (cg_y > 0.0f) ? 0 : 2;

        float legjobb_hiba = fabsf(cg_y);
        int br1 = -1, bc1 = -1, br2 = -1, bc2 = -1;

        for (int r = 0; r < SOROK; r++)
        {
            for (int c1 = forras_c_start; c1 < forras_c_start + 2; c1++)
            {
                if (!j->ulesek[r][c1].foglalt) continue;
                for (int c2 = cel_c_start; c2 < cel_c_start + 2; c2++)
                {
                    Utas tmp = j->ulesek[r][c1];
                    j->ulesek[r][c1] = j->ulesek[r][c2];
                    j->ulesek[r][c2] = tmp;

                    float teszt_y;
                    kiszamolFizika(j, NULL, NULL, NULL, &teszt_y, NULL);

                    tmp = j->ulesek[r][c1];
                    j->ulesek[r][c1] = j->ulesek[r][c2];
                    j->ulesek[r][c2] = tmp;

                    if (fabsf(teszt_y) < legjobb_hiba - 0.001f)
                    {
                        legjobb_hiba = fabsf(teszt_y);
                        br1 = r;
                        bc1 = c1;
                        br2 = r;
                        bc2 = c2;
                    }
                }
            }
        }

        if (br1 != -1)
        {
            Utas tmp = j->ulesek[br1][bc1];
            j->ulesek[br1][bc1] = j->ulesek[br2][bc2];
            j->ulesek[br2][bc2] = tmp;
            atultetesek++;
        }
        else break;
    }

    printf(" Keresztiranyu atultetesek / oldalcserek szama: %d db.\n", atultetesek);
    sulypontEsUzemanyagSzamitas(j);
}

/* ==================== JEGYKEZELES, OVERBOOKING, KERESES, RENDEZES ==================== */

int kiszamolUlesAr(const Jarat *j, int sor, int oszlop, float poggyasz_tomeg, const char *kedvezmeny_kod)
{
    float ar = (float)j->alap_ar;
    if (sor < 2) ar *= 1.40f;                                        /* First Class +40% */
    if (sor == EXIT_ROW_IDX) ar *= 1.15f;                            /* Veszkijarat extra labter +15% */
    if (oszlop == 0 || oszlop == OSZLOPOK - 1) ar += ABLAK_FELAR_HUF;/* Ablak melletti ules (A, D) +3000 HUF */
    if (poggyasz_tomeg > 20.0f) ar += (poggyasz_tomeg - 20.0f) * 1500.0f;
    if (kedvezmeny_kod && strcmp(kedvezmeny_kod, "VIP2026") == 0) ar *= 0.85f;
    return (int)(ar + 0.5f);
}

void jegyFoglalas(Jarat *j, int jarat_idx, UndoStack *verem)
{
    if (!jaratModosithatoE(j)) return;

    if (szabadHelyekSzama(j) == 0)
    {
        printf("[!] A(z) %s jarat 100%%-ban megtelt (40/40)!\n", j->jaratszam);
        int ob = beolvasInt("Szeretne Overbooking (Standby) jegyet foglalni? (1 = Igen, 0 = Nem): ", 0, 1);
        if (ob == 1) varolistaHozzaad(j);
        return;
    }

    terkepKirajzolasa(j);
    int s = beolvasInt("Valasszon sort (1-10): ", 1, SOROK) - 1;
    char oszlop_str[8];
    beolvasString("Valasszon oszlopot (A, B, C, D): ", oszlop_str, (int)sizeof(oszlop_str));
    int c = toupper((unsigned char)oszlop_str[0]) - 'A';
    if (c < 0 || c >= OSZLOPOK)
    {
        printf("[!] Ervenytelen ulesoszlop!\n");
        return;
    }

    if (j->ulesek[s][c].foglalt)
    {
        printf("[!] A(z) %d%c ules mar foglalt!\n", s + 1, 'A' + c);
        return;
    }

    Utas u;
    memset(&u, 0, sizeof(Utas));
    beolvasString("Utas neve (szokoz nelkul): ", u.nev, (int)sizeof(u.nev));
    u.eletkor = beolvasInt("Eletkor (1-120 ev): ", 1, 120);
    u.mozgaskorlatozott = beolvasInt("Mozgaskorlatozott / specialis segitsegnyujtas? (1 = Igen, 0 = Nem): ", 0, 1);
    if (u.mozgaskorlatozott) u.ssr_tipus = SSR_WCHR;
    u.kisgyerekes = (u.eletkor <= 6) ? 1 : beolvasInt("Kisgyermekkel utazik? (1 = Igen, 0 = Nem): ", 0, 1);

    if (!utasUlhetEAzUlesbe(&u, s, 0))
    {
        return;
    }

    u.utas_tomeg = beolvasFloat("Utas tomege (20.0 - 200.0 kg): ", 20.0f, 200.0f);
    u.poggyasz_tomeg = beolvasFloat("Poggyasz tomege (0.0 - 50.0 kg): ", 0.0f, 50.0f);
    beallitPoggyaszAlap(&u, s, 1);

    if (!rakterElhelyezPoggyasz(j, &u, 0))
    {
        int op = beolvasInt("Folytatja feladott poggyasz nelkul (csak kezipoggyasz, 0 kg)? (1 = Igen, 0 = Foglalas megsem): ", 0, 1);
        if (op == 0)
        {
            printf("[INFO] Foglalas megszakitva a rakter telitettsege miatt.\n");
            return;
        }
        u.poggyasz_tomeg = 0.0f;
        beallitPoggyaszAlap(&u, s, 0);
    }

    char kod[16];
    beolvasString("Kedvezmenykod (pl. VIP2026 vagy NINCS): ", kod, (int)sizeof(kod));
    u.vip_kupon = (strcmp(kod, "VIP2026") == 0) ? 1 : 0;
    u.foglalasi_ido = szimMost();
    u.fizetett_ar = kiszamolUlesAr(j, s, c, u.poggyasz_tomeg, kod);

    sulypontElorejelzes(j, s, c, &u);
    printf(" Kalkulalt jegyar: %d HUF\n", u.fizetett_ar);
    if (beolvasInt("Megerositi a foglalast erre az ulesre? (1 = Igen, 0 = Megsem): ", 0, 1) == 0)
    {
        printf("[INFO] Foglalas megszakitva a felhasznalo keresere.\n");
        return;
    }

    int fiz = beolvasInt("Fizetes modja (1 = Azonnal kifizetve, 0 = Fizetesre var): ", 0, 1);
    u.fiz_allapot = (fiz == 1) ? KIFIZETVE : FIZETESRE_VAR;

    generalFoglalasiKod(u.foglalasi_kod, sizeof(u.foglalasi_kod), "BK");
    u.foglalt = 1;

    UndoElem ue;
    memset(&ue, 0, sizeof(UndoElem));
    ue.tipus = 1;
    ue.jarat_idx = jarat_idx;
    ue.r1 = s;
    ue.c1 = c;
    ue.regi_utas1 = j->ulesek[s][c];
    snprintf(ue.leiras, sizeof(ue.leiras), "%s -> %d%c (%s)", u.nev, s + 1, 'A' + c, u.foglalasi_kod);
    if (!undoPush(verem, ue)) return;

    j->ulesek[s][c] = u;
    j->hoterkep[s][c]++;

    printf("[OK] Foglalas rogzitve! Ules: %d%c (%s) | Ar: %d HUF | Rakter: %s | Kod: %s\n",
           s + 1, 'A' + c, (c == 0 || c == OSZLOPOK - 1) ? "Ablak" : "Folyoso",
           u.fizetett_ar, zonaSzovegRovid(u.rakter_zona), u.foglalasi_kod);
    if (u.fiz_allapot == FIZETESRE_VAR)
    {
        printf("[INFO] Ideiglenes foglalas! Fizetesi hatarido: %d min %02d s (utana automatikusan felszabadul).\n",
               FOGLALAS_LEJARAT_MP / 60, FOGLALAS_LEJARAT_MP % 60);
    }
    sulypontEsUzemanyagSzamitas(j);
}

void csoportosFoglalas(Jarat *j, int jarat_idx, UndoStack *verem)
{
    if (!jaratModosithatoE(j)) return;

    int szabad = szabadHelyekSzama(j);
    if (szabad == 0)
    {
        printf("[!] Nincs szabad hely a jaraton!\n");
        return;
    }

    int db = beolvasInt("Hany fos csoportot foglaljunk (1-10)?: ", 1, 10);
    char csoport_nev[30];
    beolvasString("Csoport/csalad vezetekneve (szokoz nelkul): ", csoport_nev, (int)sizeof(csoport_nev));
    int min_kor = beolvasInt("Legfiatalabb csoporttag eletkora (1-120 ev): ", 1, 120);
    float alap_utas_tomeg = beolvasFloat("Atlagos utastomeg (20-150 kg): ", 20.0f, 150.0f);
    float alap_pogy_tomeg = beolvasFloat("Atlagos poggyasztomeg (0-40 kg): ", 0.0f, 40.0f);

    int kiskoru_van = (min_kor < EXIT_ROW_MIN_KOR);
    int elerheto_helyek = 0;
    for (int r = 0; r < SOROK; r++)
    {
        if (kiskoru_van && r == EXIT_ROW_IDX) continue;
        for (int c = 0; c < OSZLOPOK; c++)
        {
            if (!j->ulesek[r][c].foglalt) elerheto_helyek++;
        }
    }

    if (db > elerheto_helyek)
    {
        printf("[!] Csak %d megfelelo szabad hely van%s!\n",
               elerheto_helyek, kiskoru_van ? " (5. sor kiskoru miatt kizarva)" : "");
        return;
    }

    if (!undoFoglalHelyet(verem, db)) return;

    int lefoglalva = 0;

    if (db <= OSZLOPOK)
    {
        for (int r = 0; r < SOROK && lefoglalva == 0; r++)
        {
            if (kiskoru_van && r == EXIT_ROW_IDX) continue;

            int sor_szabad = 0;
            for (int c = 0; c < OSZLOPOK; c++)
                if (!j->ulesek[r][c].foglalt) sor_szabad++;

            if (sor_szabad >= db)
            {
                for (int c = 0; c < OSZLOPOK && lefoglalva < db; c++)
                {
                    if (!j->ulesek[r][c].foglalt)
                    {
                        Utas u;
                        memset(&u, 0, sizeof(Utas));
                        snprintf(u.nev, sizeof(u.nev), "%s_%d", csoport_nev, lefoglalva + 1);
                        u.eletkor = (lefoglalva == 0) ? min_kor : veletlen_szam(min_kor, (min_kor < 55) ? 55 : min_kor);
                        u.utas_tomeg = alap_utas_tomeg;
                        u.poggyasz_tomeg = alap_pogy_tomeg;
                        beallitPoggyaszAlap(&u, r, 0);
                        if (!rakterElhelyezPoggyasz(j, &u, 0))
                        {
                            printf("  -> [FIGYELEM] %s poggyasza nem fert el -> atallitva kezipoggyaszra (0 kg)!\n", u.nev);
                            u.poggyasz_tomeg = 0.0f;
                            beallitPoggyaszAlap(&u, r, 0);
                        }
                        u.fizetett_ar = kiszamolUlesAr(j, r, c, u.poggyasz_tomeg, NULL);
                        generalFoglalasiKod(u.foglalasi_kod, sizeof(u.foglalasi_kod), "CS");
                        u.foglalt = 1;
                        u.fiz_allapot = KIFIZETVE;
                        u.kisgyerekes = (min_kor <= 6) ? 1 : 0;
                        u.foglalasi_ido = szimMost();

                        UndoElem ue;
                        memset(&ue, 0, sizeof(UndoElem));
                        ue.tipus = 1;
                        ue.jarat_idx = jarat_idx;
                        ue.r1 = r;
                        ue.c1 = c;
                        ue.regi_utas1 = j->ulesek[r][c];
                        snprintf(ue.leiras, sizeof(ue.leiras), "Csoport %s -> %d%c (%s)", u.nev, r + 1, 'A' + c, u.foglalasi_kod);
                        undoPush(verem, ue);

                        j->ulesek[r][c] = u;
                        j->hoterkep[r][c]++;
                        printf("  -> [EGY SORBAN] %s (%d ev) elhelyezve: %d%c (%d HUF | %s)\n",
                               u.nev, u.eletkor, r + 1, 'A' + c, u.fizetett_ar, u.foglalasi_kod);
                        lefoglalva++;
                    }
                }
            }
        }
    }

    for (int r = 0; r < SOROK && lefoglalva < db; r++)
    {
        if (kiskoru_van && r == EXIT_ROW_IDX) continue;
        for (int c = 0; c < OSZLOPOK && lefoglalva < db; c++)
        {
            if (!j->ulesek[r][c].foglalt)
            {
                Utas u;
                memset(&u, 0, sizeof(Utas));
                snprintf(u.nev, sizeof(u.nev), "%s_%d", csoport_nev, lefoglalva + 1);
                u.eletkor = (lefoglalva == 0) ? min_kor : veletlen_szam(min_kor, (min_kor < 55) ? 55 : min_kor);
                u.utas_tomeg = alap_utas_tomeg;
                u.poggyasz_tomeg = alap_pogy_tomeg;
                beallitPoggyaszAlap(&u, r, 0);
                if (!rakterElhelyezPoggyasz(j, &u, 0))
                {
                    printf("  -> [FIGYELEM] %s poggyasza nem fert el -> atallitva kezipoggyaszra (0 kg)!\n", u.nev);
                    u.poggyasz_tomeg = 0.0f;
                    beallitPoggyaszAlap(&u, r, 0);
                }
                u.fizetett_ar = kiszamolUlesAr(j, r, c, u.poggyasz_tomeg, NULL);
                generalFoglalasiKod(u.foglalasi_kod, sizeof(u.foglalasi_kod), "CS");
                u.foglalt = 1;
                u.fiz_allapot = KIFIZETVE;
                u.kisgyerekes = (min_kor <= 6) ? 1 : 0;
                u.foglalasi_ido = szimMost();

                UndoElem ue;
                memset(&ue, 0, sizeof(UndoElem));
                ue.tipus = 1;
                ue.jarat_idx = jarat_idx;
                ue.r1 = r;
                ue.c1 = c;
                ue.regi_utas1 = j->ulesek[r][c];
                snprintf(ue.leiras, sizeof(ue.leiras), "Csoport %s -> %d%c (%s)", u.nev, r + 1, 'A' + c, u.foglalasi_kod);
                undoPush(verem, ue);

                j->ulesek[r][c] = u;
                j->hoterkep[r][c]++;
                printf("  -> %s (%d ev) elhelyezve: %d%c (%d HUF | %s)\n",
                       u.nev, u.eletkor, r + 1, 'A' + c, u.fizetett_ar, u.foglalasi_kod);
                lefoglalva++;
            }
        }
    }

    sulypontEsUzemanyagSzamitas(j);
}

void varolistaHozzaad(Jarat *j)
{
    if (!jaratModosithatoE(j)) return;

    if (j->varolista.db >= j->max_overbooking)
    {
        printf("[!] Hiba: A jarat elerte a maximalis Tulfoglalasi (Overbooking) kvotat (%d + %d = %d fo)!\n",
               SOROK * OSZLOPOK, j->max_overbooking, SOROK * OSZLOPOK + j->max_overbooking);
        return;
    }

    Utas u;
    memset(&u, 0, sizeof(Utas));
    printf("\n--- TULFOGLALAS (OVERBOOKING / STANDBY JEGY): %s ---\n", j->jaratszam);
    printf("[INFO] No-Show statisztika: %.1f%% | Keret: %d/%d fo\n",
           j->varhato_noshow_arany * 100.0f, j->varolista.db + 1, j->max_overbooking);

    beolvasString("Utas neve (szokoz nelkul): ", u.nev, (int)sizeof(u.nev));
    u.eletkor = beolvasInt("Eletkor (1-120 ev): ", 1, 120);
    u.mozgaskorlatozott = beolvasInt("Mozgaskorlatozott / specialis segitsegnyujtas? (1 = Igen, 0 = Nem): ", 0, 1);
    u.kisgyerekes = (u.eletkor <= 6) ? 1 : beolvasInt("Kisgyermekkel utazik? (1 = Igen, 0 = Nem): ", 0, 1);
    u.utas_tomeg = beolvasFloat("Utas tomege (20.0 - 200.0 kg): ", 20.0f, 200.0f);
    u.poggyasz_tomeg = beolvasFloat("Poggyasz tomege (0.0 - 50.0 kg): ", 0.0f, 50.0f);
    beallitPoggyaszAlap(&u, 5, 0);

    u.fizetett_ar = j->alap_ar;
    generalFoglalasiKod(u.foglalasi_kod, sizeof(u.foglalasi_kod), "OB");
    u.foglalt = 1;
    u.fiz_allapot = KIFIZETVE;
    u.foglalasi_ido = szimMost();

    j->varolista.varakozok[j->varolista.tail] = u;
    j->varolista.tail = (j->varolista.tail + 1) % VAROLISTA_MERET;
    j->varolista.db++;

    printf("[OK] Overbooked jegy kiallitva! (Kod: %s | Sorrend: %d/%d)\n",
           u.foglalasi_kod, j->varolista.db, j->max_overbooking);
}

int varolistaVisszateszElejere(Jarat *j, Utas u)
{
    if (j->varolista.db >= VAROLISTA_MERET) return 0;
    j->varolista.head = (j->varolista.head - 1 + VAROLISTA_MERET) % VAROLISTA_MERET;
    j->varolista.varakozok[j->varolista.head] = u;
    j->varolista.db++;
    return 1;
}

int varolistaKiveszEsBeultet(Jarat *j, int target_r, int target_c, Utas *out_beultetett)
{
    if (j->varolista.db <= 0) return 0;

    /* Megkeressuk az elso szabalyosan beultetheto standby utast (5. sor: 18+, nem PRM, nem kisgyerekes) */
    int talalt_offset = -1;
    for (int offset = 0; offset < j->varolista.db; offset++)
    {
        int idx = (j->varolista.head + offset) % VAROLISTA_MERET;
        if (!utasUlhetEAzUlesbe(&j->varolista.varakozok[idx], target_r, 1))
        {
            continue;
        }
        talalt_offset = offset;
        break;
    }

    if (talalt_offset == -1)
    {
        printf("  -> [INFO] A(z) %d%c (Veszkijarat) ulesre nincs a veszkijarati szabalyoknak megfelelo standby utas a varolistan..\n",
               target_r + 1, 'A' + target_c);
        return 0;
    }

    int kivett_idx = (j->varolista.head + talalt_offset) % VAROLISTA_MERET;
    Utas u = j->varolista.varakozok[kivett_idx];

    /* Csusztatjuk a korabbi elemeket 1 pozicioval elore, majd lepjunk a head-del */
    for (int o = talalt_offset; o > 0; o--)
    {
        int akt = (j->varolista.head + o) % VAROLISTA_MERET;
        int elozo = (j->varolista.head + o - 1) % VAROLISTA_MERET;
        j->varolista.varakozok[akt] = j->varolista.varakozok[elozo];
    }
    j->varolista.head = (j->varolista.head + 1) % VAROLISTA_MERET;
    j->varolista.db--;
    if (!rakterElhelyezPoggyasz(j, &u, 0))
    {
        printf("  -> [RAKTER TELE] %s poggyasza nem fer a rakterbe -> csak kezipoggyasszal szallhat fel (0 kg).\n", u.nev);
        u.poggyasz_tomeg = 0.0f;
        beallitPoggyaszAlap(&u, target_r, 0);
    }
    j->ulesek[target_r][target_c] = u;
    j->hoterkep[target_r][target_c]++;
    if (out_beultetett != NULL) *out_beultetett = u;

    printf("  -> [STANDBY BEULTETES] %s (%s) megkapta a felszabadult %d%c ulest!\n",
           u.nev, u.foglalasi_kod, target_r + 1, 'A' + target_c);
    return 1;
}

void foglalasLemondas(Jarat *j, int jarat_idx, UndoStack *verem)
{
    int legitarsasag_hibaja = (j->allapot == ELMARADT) ||
                              (j->allapot == KESIK && j->aktualis_keses_perc >= EU261_KESES_KUSZOB_PERC);

    /* LEVEGOBEN / LESZALLT tovabbra is tiltott; ELMARADT es >=180 min KESIK viszont lemondhato */
    if (!legitarsasag_hibaja && !jaratModosithatoE(j)) return;

    char kod[32];
    beolvasString("Adja meg a torlendo foglalasi kodot (pl. BK-123-4): ", kod, (int)sizeof(kod));

    for (int r = 0; r < SOROK; r++)
    {
        for (int c = 0; c < OSZLOPOK; c++)
        {
            if (j->ulesek[r][c].foglalt && strcmp(j->ulesek[r][c].foglalasi_kod, kod) == 0)
            {
                UndoElem ue;
                memset(&ue, 0, sizeof(UndoElem));
                ue.tipus = 2;
                ue.jarat_idx = jarat_idx;
                ue.r1 = r;
                ue.c1 = c;
                ue.regi_utas1 = j->ulesek[r][c];
                snprintf(ue.leiras, sizeof(ue.leiras), "%s lemondta: %d%c (%s)",
                         j->ulesek[r][c].nev, r + 1, 'A' + c, kod);
                int kell_undo = (j->allapot != ELMARADT && !j->kapuzaras_elvegezve &&
                                 difftime(j->indulasi_ido, szimMost()) >= (double)GATE_CLOSED_MP);
                if (kell_undo && !undoFoglalHelyet(verem, 1)) return;
                int lemondasi_dij = 0;
                int visszaterites = 0;
                int dij_szazalek = 0;

                if (j->ulesek[r][c].fiz_allapot == KIFIZETVE)
                {
                    if (legitarsasag_hibaja)
                    {
                        dij_szazalek = 0;
                        lemondasi_dij = 0;
                        visszaterites = j->ulesek[r][c].fizetett_ar;
                        printf("[OK] %s foglalasa (%d%c, %s) DIJMENTESEN torolve (EU 261 / legitarsasag hibaja: %s)!\n",
                               j->ulesek[r][c].nev, r + 1, 'A' + c, kod,
                               (j->allapot == ELMARADT) ? "ELMARADT jarat" : ">=180 min keses");
                        printf("     Jegyar: %d HUF | Lemondasi dij (0%%): 0 HUF | Teljes visszaterites: %d HUF\n",
                               j->ulesek[r][c].fizetett_ar, visszaterites);
                    }
                    else
                    {
                        double hatra_perc = difftime(j->indulasi_ido, szimMost()) / 60.0;
                        if (hatra_perc < 60.0)       dij_szazalek = 50;
                        else if (hatra_perc < 180.0) dij_szazalek = 25;
                        else                         dij_szazalek = 10;

                        lemondasi_dij = (int)(j->ulesek[r][c].fizetett_ar * (dij_szazalek / 100.0f) + 0.5f);
                        visszaterites = j->ulesek[r][c].fizetett_ar - lemondasi_dij;
                        j->lemondasi_dij_bevetel += lemondasi_dij;
                        ue.lemondasi_dij = lemondasi_dij;

                        printf("[OK] %s foglalasa (%d%c, %s) torolve!\n",
                               j->ulesek[r][c].nev, r + 1, 'A' + c, kod);
                        printf("     Jegyar: %d HUF | Lemondasi dij (%d%%): -%d HUF | Visszaterites: %d HUF\n",
                               j->ulesek[r][c].fizetett_ar, dij_szazalek, lemondasi_dij, visszaterites);
                    }
                    j->visszateritett_osszeg += visszaterites;
                    ue.visszateritett_osszeg = visszaterites;
                }
                else
                {
                    printf("[OK] %s foglalasa (%d%c, %s) torolve! Visszaterites: 0 HUF (nem volt kifizetve).\n",
                           j->ulesek[r][c].nev, r + 1, 'A' + c, kod);
                }

                memset(&j->ulesek[r][c], 0, sizeof(Utas));

                /* Szandekos es kovetkezetes szabaly:
                 * - ELMARADT jaratra nem huzunk be standby utast es nem teszunk elemet az Undo verembe.
                 * - KESIK (>=180 min) eseten az utas kapuzaras kozelben (<30 min) is jogosan lemondhat
                 *   (ezert kerultuk meg fent a jaratModosithatoE-t), de a kapuzarasi ablakon belul
                 *   mar nem ultetunk be uj standby utast, es nem terheljuk az Undo vermet olyan elemmel,
                 *   amit az undoVegrehajtas a jaratModosithatoE miatt ugysem tudna visszavonni. */

                if (j->allapot != ELMARADT)
                {
                    Utas beultetett;
                    memset(&beultetett, 0, sizeof(Utas));
                    if (!j->kapuzaras_elvegezve && difftime(j->indulasi_ido, szimMost()) >= (double)GATE_CLOSED_MP)
                    {
                        if (varolistaKiveszEsBeultet(j, r, c, &beultetett))
                        {
                            ue.volt_varolistas_behuzas = 1;
                            ue.behuzott_standby = beultetett;
                        }
                        undoPush(verem, ue);
                    }
                    sulypontEsUzemanyagSzamitas(j);
                }
                return;
            }
        }
    }
    printf("[!] Nem talalhato ilyen foglalasi kod (%s) ezen a jaraton.\n", kod);
}

void ulesCsere(Jarat *j, int jarat_idx, UndoStack *verem)
{
    if (!jaratModosithatoE(j)) return;

    terkepKirajzolasa(j);
    int r1 = beolvasInt("1. ules sora (1-10): ", 1, SOROK) - 1;
    char o1[8];
    beolvasString("1. ules oszlopa (A-D): ", o1, (int)sizeof(o1));
    int c1 = toupper((unsigned char)o1[0]) - 'A';

    int r2 = beolvasInt("2. ules sora (1-10): ", 1, SOROK) - 1;
    char o2[8];
    beolvasString("2. ules oszlopa (A-D): ", o2, (int)sizeof(o2));
    int c2 = toupper((unsigned char)o2[0]) - 'A';

    if (c1 < 0 || c1 >= OSZLOPOK || c2 < 0 || c2 >= OSZLOPOK)
    {
        printf("[!] Ervenytelen oszlop!\n");
        return;
    }
    if (r1 == r2 && c1 == c2)
    {
        printf("[!] A ket megadott ules azonos (%d%c)!\n", r1 + 1, 'A' + c1);
        return;
    }

    int f1 = j->ulesek[r1][c1].foglalt;
    int f2 = j->ulesek[r2][c2].foglalt;
    if (!f1 && !f2)
    {
        printf("[!] Mindket megadott ules ures!\n");
        return;
    }

    /* Kozos veszkijarati (5. sor) biztonsagi ellenorzes mindket iranyra (kor + PRM + kisgyerek) */
    if (f1 && !utasUlhetEAzUlesbe(&j->ulesek[r1][c1], r2, 0)) return;
    if (f2 && !utasUlhetEAzUlesbe(&j->ulesek[r2][c2], r1, 0)) return;

    UndoElem ue;
    memset(&ue, 0, sizeof(UndoElem));
    ue.tipus = 3;
    ue.jarat_idx = jarat_idx;
    ue.r1 = r1;
    ue.c1 = c1;
    ue.r2 = r2;
    ue.c2 = c2;
    ue.regi_utas1 = j->ulesek[r1][c1];
    ue.regi_utas2 = j->ulesek[r2][c2];
    snprintf(ue.leiras, sizeof(ue.leiras), "%s: %d%c <-> %d%c",
             (f1 && f2) ? "Csere" : "Athelyezes", r1 + 1, 'A' + c1, r2 + 1, 'A' + c2);
    if (!undoPush(verem, ue)) return;

    Utas tmp = j->ulesek[r1][c1];
    j->ulesek[r1][c1] = j->ulesek[r2][c2];
    j->ulesek[r2][c2] = tmp;

    if (f1 && f2)
        printf("[OK] Ulescsere vegrehajtva ket utas kozott: %d%c <-> %d%c.\n", r1 + 1, 'A' + c1, r2 + 1, 'A' + c2);
    else
        printf("[OK] Utas athelyezve ures ulesre: %d%c <-> %d%c.\n", r1 + 1, 'A' + c1, r2 + 1, 'A' + c2);

    sulypontEsUzemanyagSzamitas(j);
}

int lejartFoglalasokEllenorzese(Jarat jaratok[], int jaratok_szama)
{
    time_t most = szimMost();
    int felszabadult_db = 0;

    for (int k = 0; k < jaratok_szama; k++)
    {
        Jarat *j = &jaratok[k];
        if (j->allapot == LEVEGOBEN || j->allapot == LESZALLT || j->allapot == ELMARADT || j->kapuzaras_elvegezve)
        {
            continue;
        }

        for (int r = 0; r < SOROK; r++)
        {
            for (int c = 0; c < OSZLOPOK; c++)
            {
                Utas *u = &j->ulesek[r][c];
                if (u->foglalt &&
                        u->fiz_allapot == FIZETESRE_VAR &&
                        u->foglalasi_ido > 0 &&
                        difftime(most, u->foglalasi_ido) >= (double)FOGLALAS_LEJARAT_MP)
                {
                    int eltelt_s = (int)difftime(most, u->foglalasi_ido);
                    printf("[LEJART FOGLALAS] %s | %s (%d%c, %s) fizetesi hatarideje lejart (%d min %02d s) -> ules felszabaditva!\n",
                           j->jaratszam, u->nev, r + 1, 'A' + c, u->foglalasi_kod,
                           eltelt_s / 60, eltelt_s % 60);

                    /* Teljes torles (nincs szellem-mezo), majd azonnali standby behuzas */
                    memset(u, 0, sizeof(Utas));
                    felszabadult_db++;

                    if (varolistaKiveszEsBeultet(j, r, c, NULL))
                    {
                        j->ulesek[r][c].fiz_allapot = KIFIZETVE;
                    }
                }
            }
        }
    }

    return felszabadult_db;
}

void foglalasiKodEllenorzes(Jarat jaratok[], int jaratok_szama)
{
    lejartFoglalasokEllenorzese(jaratok, jaratok_szama);
    char kod[32];
    beolvasString("Adja meg az ellenorizendo foglalasi kodot: ", kod, (int)sizeof(kod));

    if (!foglalasiKodErvenyes(kod))
    {
        printf("[!] ERVENYTELEN KOD (hibas formatum vagy ellenorzo szamjegy / checksum)!\n");
        return;
    }

    for (int k = 0; k < jaratok_szama; k++)
    {
        for (int r = 0; r < SOROK; r++)
        {
            for (int c = 0; c < OSZLOPOK; c++)
            {
                Utas *u = &jaratok[k].ulesek[r][c];
                if (u->foglalt && strcmp(u->foglalasi_kod, kod) == 0)
                {
                    printf("\n[TALALAT - ERVENYES FOGLALAS (CHECKSUM OK)]\n");
                    printf(" Jarat:    %s -> %s (%s)\n", jaratok[k].jaratszam, jaratok[k].celallomas, allapotSzoveg(jaratok[k].allapot));
                    printf(" Utas:     %s (%d ev) | Ules: %d%c\n", u->nev, u->eletkor, r + 1, 'A' + c);
                    printf(" Tomeg:    Utas %.1f kg | Poggyasz %.1f kg (%.3f m^3, %s, Rakter: %s)\n",
                           u->utas_tomeg, u->poggyasz_tomeg, u->poggyasz_terfogat,
                           kezelesSzoveg(u->poggyasz_kezeles), zonaSzovegRovid(u->rakter_zona));
                    printf(" Fizetes:  %d HUF (%s)\n", u->fizetett_ar,
                           u->fiz_allapot == KIFIZETVE ? "KIFIZETVE" : "FIZETESRE VAR");

                    if (u->fiz_allapot == FIZETESRE_VAR && u->foglalasi_ido > 0 &&
                            jaratok[k].allapot != LEVEGOBEN &&
                            jaratok[k].allapot != LESZALLT &&
                            jaratok[k].allapot != ELMARADT)
                    {
                        int hatra_s = FOGLALAS_LEJARAT_MP - (int)difftime(szimMost(), u->foglalasi_ido);
                        if (hatra_s < 0) hatra_s = 0;
                        printf(" Hatarido: %d min %02d s van hatra a fizetesig.\n", hatra_s / 60, hatra_s % 60);
                        if (beolvasInt("Kivan most fizetni a foglalas veglegesitesehez? (1 = Igen, 0 = Nem): ", 0, 1) == 1)
                        {
                            u->fiz_allapot = KIFIZETVE;
                            printf("[OK] Fizetes sikeres (%d HUF)! A foglalas veglegesitve (KIFIZETVE).\n", u->fizetett_ar);
                        }
                    }
                    return;
                }
            }
        }
        for (int i = 0; i < jaratok[k].varolista.db; i++)
        {
            int idx = (jaratok[k].varolista.head + i) % VAROLISTA_MERET;
            const Utas *u = &jaratok[k].varolista.varakozok[idx];
            if (strcmp(u->foglalasi_kod, kod) == 0)
            {
                printf("\n[TALALAT - OVERBOOKING / STANDBY VAROLISTA (CHECKSUM OK)]\n");
                printf(" Jarat: %s -> %s | Utas: %s (%d ev) | Sorrend: %d/%d\n",
                       jaratok[k].jaratszam, jaratok[k].celallomas, u->nev, u->eletkor, i + 1, jaratok[k].varolista.db);
                return;
            }
        }
    }
    printf("[!] A kod checksumja helyes, de nincs aktiv foglalas ezzel a koddal a rendszerben.\n");
}

static int cmpJaratAr(const void *a, const void *b)
{
    const Jarat *ja = *(const Jarat *const *)a;
    const Jarat *jb = *(const Jarat *const *)b;
    return ja->alap_ar - jb->alap_ar;
}

static int cmpJaratIdo(const void *a, const void *b)
{
    const Jarat *ja = *(const Jarat *const *)a;
    const Jarat *jb = *(const Jarat *const *)b;
    if (ja->indulasi_ido < jb->indulasi_ido) return -1;
    if (ja->indulasi_ido > jb->indulasi_ido) return 1;
    return 0;
}

static int cmpJaratSzabad(const void *a, const void *b)
{
    const Jarat *ja = *(const Jarat *const *)a;
    const Jarat *jb = *(const Jarat *const *)b;
    return szabadHelyekSzama(jb) - szabadHelyekSzama(ja);
}

void jaratokRendezeseEsSzurese(Jarat jaratok[], int jaratok_szama)
{
    Jarat **lista = (Jarat **)malloc((size_t)jaratok_szama * sizeof(Jarat *));
    if (lista == NULL) return;
    for (int i = 0; i < jaratok_szama; i++) lista[i] = &jaratok[i];

    printf("\n--- JARATOK RENDEZESE ES SZURESE (qsort) ---\n");
    printf("  1. Rendezes alap jegyar szerint (novekvo)\n");
    printf("  2. Rendezes indulasi ido szerint\n");
    printf("  3. Rendezes szabad helyek szama szerint (csokkeno)\n");
    printf("  4. Szures maximalis jegyarra (HUF)\n");

    int op = beolvasInt("Valasztas (1-4): ", 1, 4);
    int max_ar = 9999999;

    if (op == 1) qsort(lista, (size_t)jaratok_szama, sizeof(Jarat *), cmpJaratAr);
    else if (op == 2) qsort(lista, (size_t)jaratok_szama, sizeof(Jarat *), cmpJaratIdo);
    else if (op == 3) qsort(lista, (size_t)jaratok_szama, sizeof(Jarat *), cmpJaratSzabad);
    else if (op == 4) max_ar = beolvasInt("Maximalis alap jegyar (HUF): ", 5000, 1000000);

    printf("\nJarat   | Celallomas      | Gep      | Indul | Alap ar    | Szabad hely | Statusz\n");
    printf("--------+-----------------+----------+-------+------------+-------------+----------\n");
    for (int i = 0; i < jaratok_szama; i++)
    {
        if (lista[i]->alap_ar > max_ar) continue;
        struct tm *t = localtime(&lista[i]->indulasi_ido);
        printf("%-7s | %-15s | %-8s | %02d:%02d | %6d HUF | %4d / %2d   | %s\n",
               lista[i]->jaratszam, lista[i]->celallomas, lista[i]->lajstromjel,
               t->tm_hour, t->tm_min, lista[i]->alap_ar,
               szabadHelyekSzama(lista[i]), SOROK * OSZLOPOK, allapotSzoveg(lista[i]->allapot));
    }
    free(lista);
}

/* ==================== UTASKEZELESI RENDSZER (DCS) ==================== */

const char* ssrKodSzoveg(SpecialisSegitsegTipus ssr)
{
    switch (ssr)
    {
    case SSR_NINCS:
        return "NINCS";
    case SSR_WCHR:
        return "WCHR";
    case SSR_WCHC:
        return "WCHC";
    case SSR_BLND:
        return "BLND";
    case SSR_UMNR:
        return "UMNR";
    case SSR_MEDA:
        return "MEDA";
    default:
        return "N/A";
    }
}

const char* ssrLeirasSzoveg(SpecialisSegitsegTipus ssr)
{
    switch (ssr)
    {
    case SSR_NINCS:
        return "Nincs specialis igeny";
    case SSR_WCHR:
        return "Kerekesszek a kapuig (Ramp)";
    case SSR_WCHC:
        return "Teljes kerekesszekes segitseg ulesig (Cabin)";
    case SSR_BLND:
        return "Latasserult utas kiserete";
    case SSR_UMNR:
        return "Kiseret nelkuli kiskoru felugyelete";
    case SSR_MEDA:
        return "Orvosi asszisztencia / fedelzeti oxigen";
    default:
        return "Ismeretlen";
    }
}

void generalPoggyaszCimke(char *dest, size_t dest_meret, const Jarat *j, int seq)
{
    const char *iata = (j->erkezo_repter[0] != '\0') ? j->erkezo_repter : "XXX";
    int kod_szam = 100 + ((seq * 37 + (int)(unsigned char)j->jaratszam[0] * 13) % 900);
    int chk = kiszamolKodChecksum(iata, kod_szam);
    snprintf(dest, dest_meret, "BAG-%s-%03d-%d", iata, kod_szam, chk);
}

void beszallokartyaNyomtatasa(const Jarat *j, int r, int c, FILE *out)
{
    const Utas *u = &j->ulesek[r][c];
    if (!u->foglalt) return;

    struct tm *t_ind_ptr = localtime(&j->indulasi_ido);
    time_t kapuzaras = j->indulasi_ido - GATE_CLOSED_MP;
    char ind_str[24] = "N/A", zar_str[16] = "N/A";
    if (t_ind_ptr != NULL)
        strftime(ind_str, sizeof(ind_str), "%Y-%m-%d %H:%M", t_ind_ptr);
    struct tm *t_zar_ptr = localtime(&kapuzaras);
    if (t_zar_ptr != NULL)
        strftime(zar_str, sizeof(zar_str), "%H:%M", t_zar_ptr);

    const char *osztaly = (r < 2) ? "FIRST CLASS" : (r == EXIT_ROW_IDX) ? "EXIT ROW" : "ECONOMY";
    const char *csoport = (u->mozgaskorlatozott || u->ssr_tipus != SSR_NINCS) ? "GRP 1 (PRE-BOARD/SSR)" :
                          (r < 2 || u->vip_kupon || u->kisgyerekes)           ? "GRP 2 (PRIORITY)" :
                          "GRP 3 (STANDARD)";
    const char *kapu_str = (j->kapu[0] != '\0') ? j->kapu : "A01";
    const char *bag_str  = (u->poggyasz_tomeg > 0.0f && u->poggyasz_cimke[0] != '\0')
                           ? u->poggyasz_cimke : "CSAK KEZI";

    char jarat_gep[32], utvonal[56], bcbp[64];
    snprintf(jarat_gep, sizeof(jarat_gep), "%s (%s)", j->jaratszam, j->lajstromjel);
    snprintf(utvonal, sizeof(utvonal), "%s ---> %s (%s)", j->indulo_repter, j->erkezo_repter, j->celallomas);
    snprintf(bcbp, sizeof(bcbp), "M1%-14.14s %-10.10s %s%s%-7.7s %02d%c%03d",
             u->nev, u->foglalasi_kod, j->indulo_repter, j->erkezo_repter,
             j->jaratszam, r + 1, 'A' + c, u->beszallasi_szekvencia);

    fprintf(out, "\n+======================================================================+\n");
    fprintf(out, "|  AIRLINE OCC - ELECTRONIC BOARDING PASS (BESZALLOKARTYA)    SEQ #%03d |\n", u->beszallasi_szekvencia);
    fprintf(out, "+======================================================================+\n");
    fprintf(out, "| UTAS (PAX):   %-24.24s | KOD:       %-16.16s |\n", u->nev, u->foglalasi_kod);
    fprintf(out, "| JARAT / GEP:  %-24.24s | OSZTALY:   %-16.16s |\n", jarat_gep, osztaly);
    fprintf(out, "| UTVONAL:      %-54.54s |\n", utvonal);
    fprintf(out, "| INDULAS:      %-24.24s | KAPUZARAS: %-16.16s |\n", ind_str, zar_str);
    fprintf(out, "| KAPU (GATE):  %-24.24s | ULES:      %2d%c              |\n", kapu_str, r + 1, 'A' + c);
    fprintf(out, "| BESZALLAS:    %-24.24s | STATUSZ:   %-16.16s |\n",
            csoport, u->becsekkolt ? "CHECKED-IN OK" : "NINCS CHECK-IN");
    fprintf(out, "| SSR / PRM:    %-24.24s | POGGYASZ:  %-16.16s |\n", ssrKodSzoveg(u->ssr_tipus), bag_str);
    if (u->atfoglalva)
    {
        char rebook_sor[56];
        snprintf(rebook_sor, sizeof(rebook_sor), "Eredeti jarat: %s (EU 261/2004 Rebooking)", u->eredeti_jarat);
        fprintf(out, "| [ATFOGLALVA]  %-54.54s |\n", rebook_sor);
    }
    fprintf(out, "+----------------------------------------------------------------------+\n");
    fprintf(out, "| ||| || |||| | ||| || || |||| | || ||| |||| || | ||| || |||| | || ||| |\n");
    fprintf(out, "| BCBP: %-62.62s |\n", bcbp);
    fprintf(out, "+======================================================================+\n");
}

void poggyaszCimkeNyomtatasa(const Jarat *j, int r, int c, FILE *out)
{
    const Utas *u = &j->ulesek[r][c];
    if (!u->foglalt || u->poggyasz_tomeg <= 0.0f)
    {
        fprintf(out, "[INFO] %s nem rendelkezik feladott poggyasszal (csak kezipoggyasz).\n", u->nev);
        return;
    }

    struct tm *t_ind_ptr = localtime(&j->indulasi_ido);
    char ido_str[16] = "N/A";
    if (t_ind_ptr != NULL)
        strftime(ido_str, sizeof(ido_str), "%H:%M", t_ind_ptr);

    char to_sor[36];
    snprintf(to_sor, sizeof(to_sor), "%s (%s)", j->erkezo_repter, j->celallomas);

    char cimke_jel[48] = "";
    if (u->poggyasz_prioritas)                     strcat(cimke_jel, "[PRIO] ");
    if (u->poggyasz_tomeg >= 23.0f)                strcat(cimke_jel, "[HEAVY] ");
    if (u->poggyasz_kezeles == KEZELES_TOREKENY)   strcat(cimke_jel, "[FRAGILE] ");
    if (u->poggyasz_kezeles == KEZELES_TULMERETES) strcat(cimke_jel, "[OVERSIZE] ");
    if (cimke_jel[0] == '\0')                      strcpy(cimke_jel, "[STANDARD]");

    fprintf(out, "\n+=============================================+\n");
    fprintf(out, "|       IATA BAGGAGE TAG / POGGYASZCIMKE      |\n");
    fprintf(out, "+=============================================+\n");
    fprintf(out, "|  |||| || ||| |||| | ||| || |||| | || ||||   |\n");
    fprintf(out, "|  TAG:   %-34.34s  |\n", u->poggyasz_cimke[0] ? u->poggyasz_cimke : "NINCS GENERALVA");
    fprintf(out, "+---------------------------------------------+\n");
    fprintf(out, "|  TO:    %-34.34s  |\n", to_sor);
    fprintf(out, "|  FROM:  %-4.4s | JARAT: %-8.8s | IND: %-5.5s |\n", j->indulo_repter, j->jaratszam, ido_str);
    fprintf(out, "|  PAX:   %-22.22s | ULES: %2d%c  |\n", u->nev, r + 1, 'A' + c);
    fprintf(out, "|  KOD:   %-16.16s | SEQ: #%03d        |\n", u->foglalasi_kod, u->beszallasi_szekvencia);
    fprintf(out, "|  TOMEG: %5.1f kg | TERFOGAT: %5.3f m^3      |\n", u->poggyasz_tomeg, u->poggyasz_terfogat);
    fprintf(out, "|  ZONA:  %-8.8s | KEZELES:  %-12.12s   |\n", zonaSzovegRovid(u->rakter_zona), kezelesSzoveg(u->poggyasz_kezeles));
    fprintf(out, "|  CIMKE: %-34.34s  |\n", cimke_jel);
    fprintf(out, "+=============================================+\n");
}

void beszallokartyaExportFajlba(const Jarat *j, int r, int c)
{
    const Utas *u = &j->ulesek[r][c];
    char fajlnev[64];
    snprintf(fajlnev, sizeof(fajlnev), "boarding_pass_%s.txt", u->foglalasi_kod);
    FILE *fp = fopen(fajlnev, "w");
    if (fp == NULL)
    {
        printf("[HIBA] Nem sikerult menteni a beszallokartyat: %s\n", fajlnev);
        return;
    }
    beszallokartyaNyomtatasa(j, r, c, fp);
    if (u->poggyasz_tomeg > 0.0f)
    {
        poggyaszCimkeNyomtatasa(j, r, c, fp);
    }
    fclose(fp);
    printf("[OK] Beszallokartya%s exportalva: %s\n",
           (u->poggyasz_tomeg > 0.0f) ? " es poggyaszcimke" : "", fajlnev);
}

int keresUtasKodAlapjan(const Jarat jaratok[], int jaratok_szama, const char *kod,
                        int *out_j, int *out_r, int *out_c)
{
    for (int k = 0; k < jaratok_szama; k++)
    {
        for (int r = 0; r < SOROK; r++)
        {
            for (int c = 0; c < OSZLOPOK; c++)
            {
                if (jaratok[k].ulesek[r][c].foglalt &&
                        strcmp(jaratok[k].ulesek[r][c].foglalasi_kod, kod) == 0)
                {
                    *out_j = k;
                    *out_r = r;
                    *out_c = c;
                    return 1;
                }
            }
        }
    }
    return 0;
}

int onlineCheckInVegrehajtas(Jarat *j, int r, int c)
{
    Utas *u = &j->ulesek[r][c];
    if (!u->foglalt) return 0;

    if (j->allapot == LEVEGOBEN || j->allapot == LESZALLT || j->allapot == ELMARADT || j->kapuzaras_elvegezve)
    {
        printf("[!] CHECK-IN MEGTAGADVA: A(z) %s jarat allapota [%s] vagy kapuzaras mar lefutott!\n",
               j->jaratszam, allapotSzoveg(j->allapot));
        return 0;
    }

    double hatra_mp = difftime(j->indulasi_ido, szimMost());
    if (hatra_mp < (double)GATE_CLOSED_MP)
    {
        printf("[!] CHECK-IN LEZARVA: A(z) %s jarat indulasig kevesebb mint %d min van hatra!\n",
               j->jaratszam, GATE_CLOSED_MP / 60);
        return 0;
    }
    if (hatra_mp > (double)CHECKIN_NYITAS_MP)
    {
        printf("[!] CHECK-IN MEG NEM NYILT MEG: Az online check-in indulas elott %.0f h-val nyilik meg!\n",
               (double)CHECKIN_NYITAS_MP / 3600.0);
        return 0;
    }

    if (u->fiz_allapot != KIFIZETVE)
    {
        printf("[!] CHECK-IN MEGTAGADVA: %s (%s) jegye meg nincs kifizetve (FIZETESRE VAR)!\n",
               u->nev, u->foglalasi_kod);
        return 0;
    }

    if (!u->becsekkolt)
    {
        j->kovetkezo_seq++;
        u->becsekkolt = 1;
        u->checkin_ido = szimMost();
        u->beszallasi_szekvencia = j->kovetkezo_seq;

        if (u->poggyasz_tomeg > 0.0f && u->poggyasz_cimke[0] == '\0')
        {
            generalPoggyaszCimke(u->poggyasz_cimke, sizeof(u->poggyasz_cimke), j, u->beszallasi_szekvencia);
        }

        occNaploRogzit(OCC_UTAS, OCC_INFO, j->jaratszam,
                       "Online check-in OK: %s (%s | %d%c | SEQ #%03d | Tag: %s)",
                       u->nev, u->foglalasi_kod, r + 1, 'A' + c,
                       u->beszallasi_szekvencia,
                       u->poggyasz_cimke[0] ? u->poggyasz_cimke : "KEZI");
    }

    return 1;
}

int specialisSegitsegBeallitas(Jarat *j, int *r_io, int *c_io, SpecialisSegitsegTipus uj_ssr)
{
    if (j == NULL || r_io == NULL || c_io == NULL) return 0;
    int r = *r_io;
    int c = *c_io;
    Utas *u = &j->ulesek[r][c];
    if (!u->foglalt) return 0;

    if (uj_ssr == SSR_UMNR && u->eletkor >= UMNR_MAX_KOR)
    {
        printf("[!] SSR_UMNR (kiseret nelkuli kiskoru) csak %d ev alatti utashoz rendelheto!\n", UMNR_MAX_KOR);
        return 0;
    }

    /* Ha az 5. sorban (Veszkijarat) ul es SSR-t kap -> szabalyos nem-veszkijarati helyre athelyezzuk */
    if (uj_ssr != SSR_NINCS && r == EXIT_ROW_IDX)
    {
        int uj_r = -1, uj_c = -1;
        for (int dr = 1; dr < SOROK && uj_r == -1; dr++)
        {
            int jelolt_sorok[2] = { r - dr, r + dr };
            for (int k = 0; k < 2 && uj_r == -1; k++)
            {
                int sr = jelolt_sorok[k];
                if (sr < 0 || sr >= SOROK || sr == EXIT_ROW_IDX) continue;
                for (int sc = 0; sc < OSZLOPOK; sc++)
                {
                    if (!j->ulesek[sr][sc].foglalt)
                    {
                        uj_r = sr;
                        uj_c = sc;
                        break;
                    }
                }
            }
        }

        if (uj_r == -1)
        {
            printf("[!] ELUTASITVA: %s a(z) %d. sorban (Veszkijarat) ul, es nincs szabad nem-veszkijarati ules az athelyezeshez!\n",
                   u->nev, EXIT_ROW_IDX + 1);
            return 0;
        }

        Utas atul = *u;
        atul.ssr_tipus = uj_ssr;
        if (uj_ssr == SSR_WCHR || uj_ssr == SSR_WCHC || uj_ssr == SSR_BLND || uj_ssr == SSR_MEDA)
            atul.mozgaskorlatozott = 1;

        memset(u, 0, sizeof(Utas));
        j->ulesek[uj_r][uj_c] = atul;
        *r_io = uj_r;
        *c_io = uj_c;

        printf("[SSR AUTO-ATULTETES] %s veszkijarati szabaly miatt athelyezve: %d%c -> %d%c (%s)\n",
               atul.nev, r + 1, 'A' + c, uj_r + 1, 'A' + uj_c, ssrKodSzoveg(uj_ssr));
        occNaploRogzit(OCC_UTAS, OCC_WARN, j->jaratszam,
                       "SSR (%s) + auto-atultetes (%d%c -> %d%c): %s",
                       ssrKodSzoveg(uj_ssr), r + 1, 'A' + c, uj_r + 1, 'A' + uj_c, atul.nev);
        return 1;
    }

    u->ssr_tipus = uj_ssr;
    if (uj_ssr == SSR_WCHR || uj_ssr == SSR_WCHC || uj_ssr == SSR_BLND || uj_ssr == SSR_MEDA)
    {
        u->mozgaskorlatozott = 1;
    }
    occNaploRogzit(OCC_UTAS, OCC_INFO, j->jaratszam,
                   "SSR frissitve (%s): %s (%d%c)",
                   ssrKodSzoveg(uj_ssr), u->nev, r + 1, 'A' + c);
    return 1;
}

void ssrManifestKiiras(const Jarat *j)
{
    printf("\n=================== SPECIALIS SEGITSEGNYUJTAS (SSR / PRM MANIFEST): %s ===================\n",
           j->jaratszam);
    printf(" Ules | Utas neve            | Kor | Kod        | SSR   | Check-in | Ellatas leirasa\n");
    printf("------+----------------------+-----+------------+-------+----------+-----------------------------------------\n");
    int db = 0;
    for (int r = 0; r < SOROK; r++)
    {
        for (int c = 0; c < OSZLOPOK; c++)
        {
            const Utas *u = &j->ulesek[r][c];
            if (u->foglalt && (u->ssr_tipus != SSR_NINCS || u->mozgaskorlatozott || u->kisgyerekes))
            {
                const char *ssr_kod = (u->ssr_tipus != SSR_NINCS) ? ssrKodSzoveg(u->ssr_tipus) :
                                      u->mozgaskorlatozott ? "PRM" : "CHLD";
                const char *leiras  = (u->ssr_tipus != SSR_NINCS) ? ssrLeirasSzoveg(u->ssr_tipus) :
                                      u->mozgaskorlatozott ? "Altalanos PRM segitseg" : "Kisgyermekkel utazo csalad";
                printf(" %2d%c  | %-20s | %3d | %-10s | %-5s | %-8s | %s\n",
                       r + 1, 'A' + c, u->nev, u->eletkor, u->foglalasi_kod,
                       ssr_kod, u->becsekkolt ? "OK" : "VAR", leiras);
                db++;
            }
        }
    }
    if (db == 0)
    {
        printf(" (Nincs specialis segitsegnyujtast igenylo utas a jaraton.)\n");
    }
    printf("====================================================================================================\n");
}

typedef struct
{
    int forras_tipus;               /* 0 = kabin ules, 1 = standby varolista */
    int r;
    int c;
    int prio;
    Utas utas;
} AtfoglalasJelolt;

static int cmpAtfoglalasPrio(const void *a, const void *b)
{
    const AtfoglalasJelolt *aa = (const AtfoglalasJelolt *)a;
    const AtfoglalasJelolt *bb = (const AtfoglalasJelolt *)b;
    if (aa->prio != bb->prio) return bb->prio - aa->prio;
    return strcmp(aa->utas.nev, bb->utas.nev);
}

static int keresSzabadUlesAtfoglalashoz(const Jarat *cel, const Utas *u, int prefer_first, int *out_r, int *out_c)
{
    int start_r = prefer_first ? 0 : 2;
    for (int r = start_r; r < SOROK; r++)
    {
        for (int c = 0; c < OSZLOPOK; c++)
        {
            if (!cel->ulesek[r][c].foglalt && utasUlhetEAzUlesbe(u, r, 1))
            {
                *out_r = r;
                *out_c = c;
                return 1;
            }
        }
    }
    for (int r = 0; r < start_r; r++)
    {
        for (int c = 0; c < OSZLOPOK; c++)
        {
            if (!cel->ulesek[r][c].foglalt && utasUlhetEAzUlesbe(u, r, 1))
            {
                *out_r = r;
                *out_c = c;
                return 1;
            }
        }
    }
    return 0;
}

static int athelyezUtasCelJaratra(Jarat *cel, const Jarat *forras, Utas u, int prefer_first)
{
    int r = -1, c = -1;
    if (!keresSzabadUlesAtfoglalashoz(cel, &u, prefer_first, &r, &c))
    {
        return 0;
    }

    if (u.poggyasz_tomeg > 0.0f)
    {
        u.poggyasz_prioritas = (r < 2) ? 1 : u.poggyasz_prioritas;
        if (!rakterElhelyezPoggyasz(cel, &u, 1))
        {
            float elveszett_kg = u.poggyasz_tomeg;
            u.poggyasz_tomeg = 0.0f;
            beallitPoggyaszAlap(&u, r, 0);
            printf("[FIGYELEM - ATFOGLALAS] %s (%s) %.1f kg poggyasza nem fert el a(z) %s jaraton -> kulon szallitasra jelolve.\n",
                   u.nev, u.foglalasi_kod, elveszett_kg, cel->jaratszam);
            occNaploRogzit(OCC_UTAS, OCC_WARN, cel->jaratszam,
                           "Poggyasz lemaradt atfoglalaskor: %s (%s, %.1f kg -> 0 kg)",
                           u.nev, u.foglalasi_kod, elveszett_kg);
        }
    }
    u.atfoglalva = 1;
    if (u.eredeti_jarat[0] == '\0')
    {
        snprintf(u.eredeti_jarat, sizeof(u.eredeti_jarat), "%s", forras->jaratszam);
    }

    if (u.becsekkolt)
    {
        cel->kovetkezo_seq++;
        u.beszallasi_szekvencia = cel->kovetkezo_seq;
        if (u.poggyasz_tomeg > 0.0f)
        {
            generalPoggyaszCimke(u.poggyasz_cimke, sizeof(u.poggyasz_cimke), cel, u.beszallasi_szekvencia);
        }
    }

    cel->ulesek[r][c] = u;
    cel->hoterkep[r][c]++;
    return 1;
}

int automatikusAtfoglalasMag(Jarat **jaratok_ptr, int *jaratok_szama_ptr, int forras_idx,
                             const Repulogep flotta[], int enged_potjaratot, int eu261_maradekra)
{
    Jarat *jaratok = *jaratok_ptr;
    int n_jarat = *jaratok_szama_ptr;
    if (forras_idx < 0 || forras_idx >= n_jarat) return 0;

    Jarat *forras = &jaratok[forras_idx];
    int jogosult = (forras->allapot == ELMARADT) ||
                   (forras->allapot == KESIK && forras->aktualis_keses_perc >= EU261_KESES_KUSZOB_PERC);
    if (!jogosult)
    {
        printf("[!] Automatikus atfoglalas csak ELMARADT vagy >=%d min KESIK jaratra indithato!\n",
               EU261_KESES_KUSZOB_PERC);
        return 0;
    }

    AtfoglalasJelolt jeloltek[SOROK * OSZLOPOK + VAROLISTA_MERET];
    int j_db = 0;

    for (int r = 0; r < SOROK; r++)
    {
        for (int c = 0; c < OSZLOPOK; c++)
        {
            if (forras->ulesek[r][c].foglalt && forras->ulesek[r][c].fiz_allapot == KIFIZETVE)
            {
                const Utas *u = &forras->ulesek[r][c];
                int prio = 0;
                if (u->ssr_tipus != SSR_NINCS || u->mozgaskorlatozott) prio += 100;
                if (r < 2)             prio += 60;
                if (u->kisgyerekes)    prio += 45;
                if (u->vip_kupon)      prio += 30;
                if (u->becsekkolt)     prio += 20;

                jeloltek[j_db].forras_tipus = 0;
                jeloltek[j_db].r = r;
                jeloltek[j_db].c = c;
                jeloltek[j_db].prio = prio;
                jeloltek[j_db].utas = *u;
                j_db++;
            }
        }
    }

    for (int i = 0; i < forras->varolista.db; i++)
    {
        int idx = (forras->varolista.head + i) % VAROLISTA_MERET;
        const Utas *u = &forras->varolista.varakozok[idx];
        if (u->fiz_allapot == KIFIZETVE)
        {
            int prio = (u->ssr_tipus != SSR_NINCS || u->mozgaskorlatozott) ? 90 : 10;
            jeloltek[j_db].forras_tipus = 1;
            jeloltek[j_db].r = idx;
            jeloltek[j_db].c = 0;
            jeloltek[j_db].prio = prio;
            jeloltek[j_db].utas = *u;
            j_db++;
        }
    }

    if (j_db == 0)
    {
        printf("[INFO] Nincs kifizetett utas a(z) %s jaraton atfoglalashoz.\n", forras->jaratszam);
        return 0;
    }

    qsort(jeloltek, (size_t)j_db, sizeof(AtfoglalasJelolt), cmpAtfoglalasPrio);

    time_t most = szimMost();
    int atfoglalt_db = 0;
    int elhelyezve[SOROK * OSZLOPOK + VAROLISTA_MERET];
    memset(elhelyezve, 0, sizeof(elhelyezve));

    for (int pass = 0; pass < n_jarat; pass++)
    {
        int legjobb_cel = -1;
        time_t legkorabbi = 0;

        for (int k = 0; k < n_jarat; k++)
        {
            if (k == forras_idx) continue;
            const Jarat *c = &jaratok[k];
            if (c->allapot != TERVEZETT && c->allapot != BESZALLAS && c->allapot != KESIK) continue;
            if (c->kapuzaras_elvegezve) continue;
            if (difftime(c->indulasi_ido, most) < (double)GATE_CLOSED_MP) continue;
            if (strcmp(c->erkezo_repter, forras->erkezo_repter) != 0) continue;

            if (legjobb_cel == -1 || c->indulasi_ido < legkorabbi)
            {
                if (szabadHelyekSzama(c) > 0)
                {
                    legjobb_cel = k;
                    legkorabbi = c->indulasi_ido;
                }
            }
        }

        if (legjobb_cel == -1) break;

        int ebben_atkerult = 0;
        for (int i = 0; i < j_db; i++)
        {
            if (elhelyezve[i]) continue;
            int pref_first = (jeloltek[i].forras_tipus == 0 && jeloltek[i].r < 2) ? 1 : 0;
            if (athelyezUtasCelJaratra(&jaratok[legjobb_cel], forras, jeloltek[i].utas, pref_first))
            {
                elhelyezve[i] = 1;
                if (jeloltek[i].forras_tipus == 0)
                {
                    memset(&forras->ulesek[jeloltek[i].r][jeloltek[i].c], 0, sizeof(Utas));
                }
                atfoglalt_db++;
                ebben_atkerult++;
            }
        }
        if (ebben_atkerult > 0)
        {
            sulypontEsUzemanyagSzamitas(&jaratok[legjobb_cel]);
        }
    }

    int maradt_db = j_db - atfoglalt_db;
    if (maradt_db > 0 && enged_potjaratot && flotta != NULL)
    {
        time_t pot_ido = kovetkezoSzabadSlot(jaratok, n_jarat, most + 2 * 3600, forras->terv.celallomas, -1);
        int szabad_gep = -1;
        for (int offset = 0; offset < FLOTTA_MERET; offset++)
        {
            int g_i = FLOTTA_MERET - 1 - offset;
            if (flotta[g_i].uzemkepes &&
                    flotta[g_i].aktiv_hiba == HIBA_NINCS &&
                    flotta[g_i].aktiv_szerviz == SZERVIZ_NINCS &&
                    gepSzabadE(jaratok, n_jarat, g_i, pot_ido, forras->terv.repulesi_ido_ora, -1))
            {
                szabad_gep = g_i;
                break;
            }
        }

        if (szabad_gep != -1)
        {
            Jarat pot;
            memset(&pot, 0, sizeof(Jarat));
            snprintf(pot.jaratszam, sizeof(pot.jaratszam), "%.7sR", forras->jaratszam);
            strcpy(pot.celallomas, forras->terv.celallomas);
            strcpy(pot.indulo_repter, forras->terv.indulo_repter);
            strcpy(pot.erkezo_repter, forras->terv.erkezo_repter);
            pot.indulasi_ido = pot_ido;
            pot.alap_ar = forras->alap_ar;
            pot.allapot = TERVEZETT;
            pot.tavolsag_km = forras->terv.tavolsag_km;
            pot.repulesi_ido_ora = forras->terv.repulesi_ido_ora;
            pot.varhato_noshow_arany = 0.05f;
            pot.max_overbooking = 2;
            snprintf(pot.kapu, sizeof(pot.kapu), "R%02d", (n_jarat % 9) + 1);
            gepHozzarendeleseJarathoz(&pot, flotta, szabad_gep);
            jaratTervMentese(&pot);

            Jarat *uj_tomb = (Jarat *)realloc(*jaratok_ptr, (size_t)(n_jarat + 1) * sizeof(Jarat));
            if (uj_tomb != NULL)
            {
                *jaratok_ptr = uj_tomb;
                jaratok = uj_tomb;
                forras = &jaratok[forras_idx];
                jaratok[n_jarat] = pot;
                int pot_idx = n_jarat;
                *jaratok_szama_ptr = n_jarat + 1;
                n_jarat = *jaratok_szama_ptr;

                for (int i = 0; i < j_db; i++)
                {
                    if (elhelyezve[i]) continue;
                    int pref_first = (jeloltek[i].forras_tipus == 0 && jeloltek[i].r < 2) ? 1 : 0;
                    if (athelyezUtasCelJaratra(&jaratok[pot_idx], forras, jeloltek[i].utas, pref_first))
                    {
                        elhelyezve[i] = 1;
                        if (jeloltek[i].forras_tipus == 0)
                        {
                            memset(&forras->ulesek[jeloltek[i].r][jeloltek[i].c], 0, sizeof(Utas));
                        }
                        atfoglalt_db++;
                    }
                }

                sulypontEsUzemanyagSzamitas(&jaratok[pot_idx]);
                occNaploRogzit(OCC_UTAS, OCC_WARN, jaratok[pot_idx].jaratszam,
                               "Rescue potjarat inditva (%s -> %s | gep: %s) %s utasainak",
                               jaratok[pot_idx].indulo_repter, jaratok[pot_idx].erkezo_repter,
                               jaratok[pot_idx].lajstromjel, forras->jaratszam);
            }
        }
    }

    if (forras->varolista.db > 0)
    {
        Varolista uj_vl;
        memset(&uj_vl, 0, sizeof(uj_vl));
        for (int i = 0; i < forras->varolista.db; i++)
        {
            int idx = (forras->varolista.head + i) % VAROLISTA_MERET;
            int atkerult = 0;
            for (int m = 0; m < j_db; m++)
            {
                if (jeloltek[m].forras_tipus == 1 && jeloltek[m].r == idx && elhelyezve[m])
                {
                    atkerult = 1;
                    break;
                }
            }
            if (!atkerult)
            {
                uj_vl.varakozok[uj_vl.tail] = forras->varolista.varakozok[idx];
                uj_vl.tail = (uj_vl.tail + 1) % VAROLISTA_MERET;
                uj_vl.db++;
            }
        }
        forras->varolista = uj_vl;
    }

    int maradt_vegen = j_db - atfoglalt_db;
    if (maradt_vegen > 0 && eu261_maradekra)
    {
        int eu_dij = (forras->tavolsag_km <= 1500.0f) ? 100000 : 160000;
        for (int i = 0; i < j_db; i++)
        {
            if (!elhelyezve[i])
            {
                forras->visszateritett_osszeg += jeloltek[i].utas.fizetett_ar;
                forras->karteritesi_alap += eu_dij;
                if (jeloltek[i].forras_tipus == 0)
                {
                    memset(&forras->ulesek[jeloltek[i].r][jeloltek[i].c], 0, sizeof(Utas));
                }
            }
        }
    }

    occNaploRogzit(OCC_UTAS, (maradt_vegen > 0) ? OCC_WARN : OCC_INFO, forras->jaratszam,
                   "Automatikus atfoglalas: %d/%d utas athelyezve (maradt: %d fo)",
                   atfoglalt_db, j_db, maradt_vegen);
    return atfoglalt_db;
}

void automatikusAtfoglalasInteraktiv(Jarat **jaratok_ptr, int *jaratok_szama_ptr,
                                     int forras_idx, const Repulogep flotta[])
{
    Jarat *jaratok = *jaratok_ptr;
    int n_jarat = *jaratok_szama_ptr;
    if (forras_idx < 0 || forras_idx >= n_jarat) return;

    Jarat *forras = &jaratok[forras_idx];
    int jogosult = (forras->allapot == ELMARADT) ||
                   (forras->allapot == KESIK && forras->aktualis_keses_perc >= EU261_KESES_KUSZOB_PERC);
    if (!jogosult)
    {
        printf("[!] Automatikus atfoglalas csak ELMARADT vagy >=%d min KESIK jaratra indithato! (Jelenlegi: %s, keses: %d min)\n",
               EU261_KESES_KUSZOB_PERC, allapotSzoveg(forras->allapot), forras->aktualis_keses_perc);
        return;
    }

    int kifizetett_db = 0;
    for (int r = 0; r < SOROK; r++)
        for (int c = 0; c < OSZLOPOK; c++)
            if (forras->ulesek[r][c].foglalt && forras->ulesek[r][c].fiz_allapot == KIFIZETVE)
                kifizetett_db++;
    for (int i = 0; i < forras->varolista.db; i++)
    {
        int idx = (forras->varolista.head + i) % VAROLISTA_MERET;
        if (forras->varolista.varakozok[idx].fiz_allapot == KIFIZETVE) kifizetett_db++;
    }

    if (kifizetett_db == 0)
    {
        printf("[INFO] Nincs kifizetett utas a(z) %s jaraton atfoglalashoz.\n", forras->jaratszam);
        return;
    }

    printf("\n=== AUTOMATIKUS ATFOGLALAS (REBOOKING): %s (%s | %d fo kifizetett utas) ===\n",
           forras->jaratszam, forras->celallomas, kifizetett_db);
    printf("  1. Atfoglalas azonos celallomasu jaratokra + Rescue potjarat inditasa ha szukseges\n");
    printf("  2. Atfoglalas csak meglevo jaratokra + EU 261 karterites es visszaterites a maradekra\n");
    printf("  0. Megsem\n");

    int mod = beolvasInt("Valasztas (0-2): ", 0, 2);
    if (mod == 0) return;

    int enged_pot = (mod == 1) ? 1 : 0;
    int elotte_n = *jaratok_szama_ptr;
    int atfoglalt = automatikusAtfoglalasMag(jaratok_ptr, jaratok_szama_ptr, forras_idx,
                    flotta, enged_pot, 1);

    printf("[ATFOGLALAS OSSZESITO] %d / %d kifizetett utas atfoglalva", atfoglalt, kifizetett_db);
    if (*jaratok_szama_ptr > elotte_n)
    {
        const Jarat *pot = &(*jaratok_ptr)[*jaratok_szama_ptr - 1];
        printf(" (uj Rescue potjarat: %s | gep: %s | kapu: %s)", pot->jaratszam, pot->lajstromjel, pot->kapu);
    }
    if (atfoglalt < kifizetett_db)
    {
        printf(" | Maradek %d fo -> EU 261 karterites + teljes visszaterites konyvelve!", kifizetett_db - atfoglalt);
    }
    printf("\n");
}

void utaskezelesiMenu(Jarat **jaratok_ptr, int *jaratok_szama_ptr, Repulogep flotta[])
{
    while (1)
    {
        Jarat *jaratok = *jaratok_ptr;
        int n_jarat = *jaratok_szama_ptr;
        lejartFoglalasokEllenorzese(jaratok, n_jarat);
        flottaSzervizAllapotFrissites(flotta);

        printf("\n==================== UTASKEZELESI RENDSZER (DCS - DEPARTURE CONTROL) ====================\n");
        printf("  1. Online Check-in (Beszallokartya + Poggyaszcimke generalas)\n");
        printf("  2. Beszallokartya ujranyomtatasa es fajlba mentese (.txt)\n");
        printf("  3. Poggyaszcimke (IATA Baggage Tag) megtekintese\n");
        printf("  4. Specialis segitsegnyujtas (SSR: WCHR/WCHC/BLND/UMNR/MEDA) beallitasa\n");
        printf("  5. Jarat SSR / PRM es Check-in Manifest megtekintese\n");
        printf("  6. Automatikus atfoglalas (ELMARADT vagy >=180 min KESIK jaratra)\n");
        printf("  7. Vissza a fomenube\n");
        printf("=========================================================================================\n");

        int op = beolvasInt("Valasztas (1-7): ", 1, 7);
        if (op == 7) break;

        if (op == 1 || op == 2 || op == 3 || op == 4)
        {
            char kod[32];
            beolvasString("Adja meg az utas foglalasi kodjat (pl. BK-123-4): ", kod, (int)sizeof(kod));
            int ji = -1, r = -1, c = -1;
            if (!keresUtasKodAlapjan(jaratok, n_jarat, kod, &ji, &r, &c))
            {
                printf("[!] Nem talalhato aktiv ulessel rendelkezo utas ezzel a koddal (%s)!\n", kod);
                continue;
            }

            if (op == 1)
            {
                if (jaratok[ji].ulesek[r][c].fiz_allapot == FIZETESRE_VAR)
                {
                    printf("[!] A jegy (%d HUF) meg nincs kifizetve!\n", jaratok[ji].ulesek[r][c].fizetett_ar);
                    if (beolvasInt("Kivan most fizetni az online check-in elott? (1 = Igen, 0 = Nem): ", 0, 1) == 1)
                    {
                        jaratok[ji].ulesek[r][c].fiz_allapot = KIFIZETVE;
                        printf("[OK] Fizetes rogzitve (KIFIZETVE).\n");
                    }
                }
                if (onlineCheckInVegrehajtas(&jaratok[ji], r, c))
                {
                    beszallokartyaNyomtatasa(&jaratok[ji], r, c, stdout);
                    if (jaratok[ji].ulesek[r][c].poggyasz_tomeg > 0.0f)
                    {
                        poggyaszCimkeNyomtatasa(&jaratok[ji], r, c, stdout);
                    }
                    if (beolvasInt("Mentse a beszallokartyat fajlba (.txt)? (1 = Igen, 0 = Nem): ", 0, 1) == 1)
                    {
                        beszallokartyaExportFajlba(&jaratok[ji], r, c);
                    }
                }
            }
            else if (op == 2)
            {
                if (!jaratok[ji].ulesek[r][c].becsekkolt)
                {
                    printf("[!] Az utas meg nem vegzett check-in-t! Elobb futtassa az 1-es menupontot.\n");
                    continue;
                }
                beszallokartyaNyomtatasa(&jaratok[ji], r, c, stdout);
                if (beolvasInt("Exportaljuk fajlba (.txt)? (1 = Igen, 0 = Nem): ", 0, 1) == 1)
                {
                    beszallokartyaExportFajlba(&jaratok[ji], r, c);
                }
            }
            else if (op == 3)
            {
                if (jaratok[ji].ulesek[r][c].poggyasz_tomeg > 0.0f &&
                        jaratok[ji].ulesek[r][c].poggyasz_cimke[0] == '\0')
                {
                    int seq_al = (jaratok[ji].ulesek[r][c].beszallasi_szekvencia > 0)
                                 ? jaratok[ji].ulesek[r][c].beszallasi_szekvencia : (r * OSZLOPOK + c + 1);
                    generalPoggyaszCimke(jaratok[ji].ulesek[r][c].poggyasz_cimke,
                                         sizeof(jaratok[ji].ulesek[r][c].poggyasz_cimke),
                                         &jaratok[ji], seq_al);
                }
                poggyaszCimkeNyomtatasa(&jaratok[ji], r, c, stdout);
            }
            else if (op == 4)
            {
                printf("\n  Jelenlegi SSR (%s | %d%c): %s (%s)\n",
                       jaratok[ji].ulesek[r][c].nev, r + 1, 'A' + c,
                       ssrKodSzoveg(jaratok[ji].ulesek[r][c].ssr_tipus),
                       ssrLeirasSzoveg(jaratok[ji].ulesek[r][c].ssr_tipus));
                printf("  0 = NINCS | 1 = WCHR (Kapuig) | 2 = WCHC (Ulesig) | 3 = BLND (Latasserult) | 4 = UMNR (Kiskoru) | 5 = MEDA (Orvosi)\n");
                int uj_ssr = beolvasInt("Uj SSR tipus (0-5): ", 0, 5);
                if (specialisSegitsegBeallitas(&jaratok[ji], &r, &c, (SpecialisSegitsegTipus)uj_ssr))
                {
                    printf("[OK] Specialis segitsegnyujtas rogzitve: %s (%d%c -> %s)\n",
                           jaratok[ji].ulesek[r][c].nev, r + 1, 'A' + c,
                           ssrKodSzoveg(jaratok[ji].ulesek[r][c].ssr_tipus));
                    sulypontEsUzemanyagSzamitas(&jaratok[ji]);
                }
            }
        }
        else if (op == 5)
        {
            int j_idx = beolvasInt("Melyik jarat SSR / Check-in manifestjet keri?: ", 1, n_jarat) - 1;
            int ossz_utas = 0, ci_db = 0;
            for (int r = 0; r < SOROK; r++)
                for (int c = 0; c < OSZLOPOK; c++)
                    if (jaratok[j_idx].ulesek[r][c].foglalt)
                    {
                        ossz_utas++;
                        if (jaratok[j_idx].ulesek[r][c].becsekkolt) ci_db++;
                    }
            printf("\n[CHECK-IN STATISZTIKA - %s] Becsekkolt: %d / %d utas (Kapu: %s)\n",
                   jaratok[j_idx].jaratszam, ci_db, ossz_utas,
                   jaratok[j_idx].kapu[0] ? jaratok[j_idx].kapu : "A01");
            ssrManifestKiiras(&jaratok[j_idx]);
        }
        else if (op == 6)
        {
            int j_idx = beolvasInt("Melyik jarat utasait foglaljuk at?: ", 1, n_jarat) - 1;
            automatikusAtfoglalasInteraktiv(jaratok_ptr, jaratok_szama_ptr, j_idx, flotta);
        }
    }
}

/* ==================== NO-SHOW, EU 261 ES REPULESI SZIMULATOR ==================== */

void monteCarloOverbookingOptimalizalas(Jarat *j)
{
    const int SZIMULACIOK = 2000;
    const int KAPACITAS = SOROK * OSZLOPOK;
    const int JEGYAR = j->alap_ar;
    const int EU_BUNTETES = (j->tavolsag_km <= 1500.0f) ? 100000 : 160000;
    const double P_NOSHOW = (double)j->varhato_noshow_arany;

    double ossz_netto[VAROLISTA_MERET + 1]    = {0.0};
    double ossz_koltseg[VAROLISTA_MERET + 1]  = {0.0};
    double ossz_kihaszn[VAROLISTA_MERET + 1]  = {0.0};
    long   ossz_lemaradt[VAROLISTA_MERET + 1] = {0};
    int    konfliktus_db[VAROLISTA_MERET + 1] = {0};

    /* Common Random Numbers (CRN): egy futason belul minden k ugyanarra a bazisra epul */
    for (int sim = 0; sim < SZIMULACIOK; sim++)
    {
        int megjelent = 0;
        for (int u = 0; u < KAPACITAS; u++)
        {
            double r = (double)rand() / ((double)RAND_MAX + 1.0);
            if (r >= P_NOSHOW) megjelent++;
        }

        for (int k = 0; k <= VAROLISTA_MERET; k++)
        {
            if (k > 0)
            {
                double r = (double)rand() / ((double)RAND_MAX + 1.0);
                if (r >= P_NOSHOW) megjelent++;
            }

            int eladott = KAPACITAS + k;
            int lemaradt = (megjelent > KAPACITAS) ? (megjelent - KAPACITAS) : 0;
            int felszallt = (megjelent > KAPACITAS) ? KAPACITAS : megjelent;

            if (lemaradt > 0)
            {
                konfliktus_db[k]++;
                ossz_lemaradt[k] += lemaradt;
            }

            double brutto_bevetel = (double)eladott * (double)JEGYAR;
            double karterites_koltseg = (double)lemaradt * (double)(JEGYAR + EU_BUNTETES);

            ossz_koltseg[k] += karterites_koltseg;
            ossz_netto[k]   += (brutto_bevetel - karterites_koltseg);
            ossz_kihaszn[k] += ((double)felszallt / (double)KAPACITAS) * 100.0;
        }
    }

    int legjobb_k = 0;
    double legjobb_netto = -1e18;

    printf("\n======================= MONTE CARLO OVERBOOKING-OPTIMALIZALAS (N = %d futas, CRN) =======================\n", SZIMULACIOK);
    printf(" Jarat: %s (%s) | Kapacitas: %d fo | Alap jegyar: %d HUF\n",
           j->jaratszam, j->celallomas, KAPACITAS, JEGYAR);
    printf(" Tavolsag: %.1f km | EU 261 buntetes: %d HUF/fo | No-Show esely: %.1f %%\n",
           j->tavolsag_km, EU_BUNTETES, P_NOSHOW * 100.0);
    printf("------------------------------------------------------------------------------------------------------\n");
    printf(" OB (+fo) | Eladott | Atl. Kihaszn. | Konfl. Esely | Atl. Lemaradt | Atl. EU261+Vissza | Varhato Netto\n");
    printf("----------+---------+---------------+--------------+---------------+-------------------+--------------\n");

    for (int k = 0; k <= VAROLISTA_MERET; k++)
    {
        int eladott = KAPACITAS + k;
        double atl_netto    = ossz_netto[k] / SZIMULACIOK;
        double atl_koltseg  = ossz_koltseg[k] / SZIMULACIOK;
        double atl_kihaszn  = ossz_kihaszn[k] / SZIMULACIOK;
        double atl_lemaradt = (double)ossz_lemaradt[k] / SZIMULACIOK;
        double konfl_esely  = ((double)konfliktus_db[k] / SZIMULACIOK) * 100.0;

        if (atl_netto > legjobb_netto)
        {
            legjobb_netto = atl_netto;
            legjobb_k = k;
        }

        printf("  +%2d fo  | %4d db |    %6.2f %%   |    %5.1f %%   |    %5.2f fo   |  %12.0f HUF | %10.0f HUF\n",
               k, eladott, atl_kihaszn, konfl_esely, atl_lemaradt, atl_koltseg, atl_netto);
    }

    printf("======================================================================================================\n");
    printf(" [OPTIMUM] Legjobb overbooking szint: +%d fo (Varhato netto bevetel: %.0f HUF)\n",
           legjobb_k, legjobb_netto);
    printf(" [JELENLEGI KVOTA] max_overbooking = %d fo (aktiv standby a sorban: %d fo)\n",
           j->max_overbooking, j->varolista.db);

    if (beolvasInt("Alkalmazzuk az optimalis erteket a jarat overbooking kvotajara? (1 = Igen, 0 = Nem): ", 0, 1) == 1)
    {
        if (legjobb_k < j->varolista.db)
        {
            printf("[!] A kvota nem csokkentheto a mar felvett standby utasok szama (%d fo) ala -> uj kvota: %d fo.\n",
                   j->varolista.db, j->varolista.db);
            j->max_overbooking = j->varolista.db;
        }
        else
        {
            j->max_overbooking = legjobb_k;
            printf("[OK] A(z) %s jarat uj max_overbooking kvotaja: %d fo!\n", j->jaratszam, j->max_overbooking);
        }
    }
}

void alkalmazKesesEsDomino(Jarat jaratok[], int jaratok_szama, int forras_idx, int keses_perc, KesesOk forras_ok)
{
    if (forras_idx < 0 || forras_idx >= jaratok_szama || keses_perc <= 0) return;

    Jarat *forras = &jaratok[forras_idx];
    time_t most = szimMost();
    time_t forras_eredeti_ido = forras->indulasi_ido;

    printf("\n================ [KESES-LANC / DOMINO-HATAS ELEMZES: %s] ================\n", forras->lajstromjel);

    /* 1. Forras jarat kesesenek konyvelese */
    int regi_kapu_zart = (difftime(forras_eredeti_ido, most) < (double)GATE_CLOSED_MP);
    forras->allapot = KESIK;
    forras->indulasi_ido += (time_t)keses_perc * 60;
    /* ATC palyaslot-ellenorzes: ha a keses telitett idosavba esik, tovabb csuszik a szabad slotig */
    if (!slotEllenorzes(jaratok, jaratok_szama, forras->indulasi_ido, forras->celallomas, forras_idx, 0))
    {
        time_t szabad_slot = kovetkezoSzabadSlot(jaratok, jaratok_szama, forras->indulasi_ido, forras->celallomas, forras_idx);
        int atc_plusz = (int)((difftime(szabad_slot, forras->indulasi_ido) + 59.0) / 60.0);
        if (atc_plusz > 0)
        {
            forras->indulasi_ido = szabad_slot;
            forras->aktualis_keses_perc += atc_plusz;
            forras->naplo.ossz_keses_perc += atc_plusz;
            if (forras->aktualis_keses_perc > forras->naplo.max_keses_perc)
                forras->naplo.max_keses_perc = forras->aktualis_keses_perc;
            printf("             -> [ATC SLOT-ELTOLAS] Palyatelitettseg miatt +%d min extra varakozas!\n", atc_plusz);
            fdrKesesOkRogzit(forras, KESES_OK_ATC_SLOT, atc_plusz);
            fdrEsemenyRogzit(forras, "KESES", "ATC palyaslot-eltolas: +%d min", atc_plusz);
        }
    }
    forras->aktualis_keses_perc += keses_perc;
    forras->naplo.ossz_keses_perc += keses_perc;
    forras->naplo.kesesek_esetszama++;
    if (forras->aktualis_keses_perc > forras->naplo.max_keses_perc)
        forras->naplo.max_keses_perc = forras->aktualis_keses_perc;

    struct tm t_uj = *localtime(&forras->indulasi_ido);
    printf(" [FORRAS]    %-7s (%-15s) | +%3d min (Ossz: %3d min) | Uj indulas: %02d:%02d\n", forras->jaratszam, forras->celallomas, keses_perc, forras->aktualis_keses_perc, t_uj.tm_hour, t_uj.tm_min);
    occNaploRogzit(OCC_KESES, (forras->aktualis_keses_perc >= EU261_KESES_KUSZOB_PERC) ? OCC_CRIT : OCC_WARN,
                   forras->jaratszam, "Forras keses (%s): +%d min (ossz: %d min | uj indulas: %02d:%02d)",
                   forras->lajstromjel, keses_perc, forras->aktualis_keses_perc, t_uj.tm_hour, t_uj.tm_min);
    fdrKesesOkRogzit(forras, forras_ok, keses_perc);
    fdrEsemenyRogzit(forras, "KESES", "%s: +%d min (ossz: %d min | uj indulas: %02d:%02d)", kesesOkSzoveg(forras_ok), keses_perc, forras->aktualis_keses_perc, t_uj.tm_hour, t_uj.tm_min);

    if (regi_kapu_zart)
    {
        printf("             -> [KAPUZARAS SERULT] A kapu mar zaras alatt/zarva volt! Utasok a kapunal varakoznak.\n");
    }

    if (forras->aktualis_keses_perc >= EU261_KESES_KUSZOB_PERC && !forras->eu261_keses_kifizetve)
    {
        int utas_db = (SOROK * OSZLOPOK) - szabadHelyekSzama(forras);
        int fejenkent = (forras->tavolsag_km <= 1500.0f) ? 100000 : 160000;
        int ossz_eu261 = utas_db * fejenkent;
        forras->karteritesi_alap += ossz_eu261;
        forras->eu261_keses_kifizetve = 1;
        printf("             -> [EU 261/2004 KUSZOB ATLEPVE (>=180 min)!] %d utas x %d HUF = %d HUF karterites!\n",
               utas_db, fejenkent, ossz_eu261);
    }

    if (forras->gep_idx < 0)
    {
        printf("===========================================================================\n");
        return;
    }

    /* 2. Ugyanazon gep kesobbi aktiv jaratainak osszegyujtese es idorendbe rendezese */
    int *lanc = (int *)malloc((size_t)jaratok_szama * sizeof(int));
    if (lanc == NULL) return;
    int lanc_db = 0;

    for (int k = 0; k < jaratok_szama; k++)
    {
        if (k == forras_idx) continue;
        if (jaratok[k].gep_idx == forras->gep_idx &&
                jaratok[k].allapot != LESZALLT &&
                jaratok[k].allapot != ELMARADT &&
                jaratok[k].indulasi_ido >= forras_eredeti_ido)
        {
            lanc[lanc_db++] = k;
        }
    }

    for (int i = 0; i < lanc_db - 1; i++)
    {
        for (int m = i + 1; m < lanc_db; m++)
        {
            if (jaratok[lanc[m]].indulasi_ido < jaratok[lanc[i]].indulasi_ido)
            {
                int tmp = lanc[i];
                lanc[i] = lanc[m];
                lanc[m] = tmp;
            }
        }
    }

    /* 3. Domino-hatas vegigfuttatasa a 45 perces forduloidovel */
    time_t legkorabbi_kovetkezo = forras->indulasi_ido + (time_t)(jaratRepulesiIdoOra(forras) * 3600.0f + 0.5f)+ FORDULOIDO_MP;
    int erintett_db = 0;

    for (int i = 0; i < lanc_db; i++)
    {
        Jarat *kov = &jaratok[lanc[i]];
        time_t regi_indulas = kov->indulasi_ido;

        if (regi_indulas < legkorabbi_kovetkezo)
        {
            int csuszas_perc = (int)((difftime(legkorabbi_kovetkezo, regi_indulas) + 59.0) / 60.0);
            int kapu_mar_zart = (difftime(regi_indulas, most) < (double)GATE_CLOSED_MP);

            kov->allapot = KESIK;
            kov->indulasi_ido = legkorabbi_kovetkezo;
            kov->aktualis_keses_perc += csuszas_perc;
            kov->naplo.ossz_keses_perc += csuszas_perc;
            kov->naplo.kesesek_esetszama++;
            if (kov->aktualis_keses_perc > kov->naplo.max_keses_perc)
                kov->naplo.max_keses_perc = kov->aktualis_keses_perc;

            struct tm t_kov = *localtime(&kov->indulasi_ido);
            printf(" [DOMINO #%d] %-7s (%-15s) | +%3d min (Ossz: %3d min) | Uj indulas: %02d:%02d\n",
                   erintett_db + 1, kov->jaratszam, kov->celallomas,
                   csuszas_perc, kov->aktualis_keses_perc, t_kov.tm_hour, t_kov.tm_min);

            occNaploRogzit(OCC_KESES, (kov->aktualis_keses_perc >= EU261_KESES_KUSZOB_PERC) ? OCC_CRIT : OCC_WARN,
                           kov->jaratszam, "Domino keses (%s): +%d min (ossz: %d min | uj indulas: %02d:%02d)",
                           kov->lajstromjel, csuszas_perc, kov->aktualis_keses_perc, t_kov.tm_hour, t_kov.tm_min);

            fdrKesesOkRogzit(kov, KESES_OK_DOMINO, csuszas_perc);
            fdrEsemenyRogzit(kov, "KESES", "Domino (%s forduloido): +%d min (ossz: %d min)",
                             kov->lajstromjel, csuszas_perc, kov->aktualis_keses_perc);

            if (kapu_mar_zart)
            {
                printf("             -> [KAPUZARAS SERULT] A kapuzarasi ablak (<30 min) mar erintett volt!\n");
            }
            else
            {
                printf("             -> [KAPUZARAS ELTOLODOTT] A 45 perces forduloido miatt a beszallas +%d perccel csuszik.\n", csuszas_perc);
            }

            if (kov->aktualis_keses_perc >= EU261_KESES_KUSZOB_PERC && !kov->eu261_keses_kifizetve)
            {
                int utas_db = (SOROK * OSZLOPOK) - szabadHelyekSzama(kov);
                int fejenkent = (kov->tavolsag_km <= 1500.0f) ? 100000 : 160000;
                int ossz_eu261 = utas_db * fejenkent;
                kov->karteritesi_alap += ossz_eu261;
                kov->eu261_keses_kifizetve = 1;
                printf("             -> [EU 261/2004 KUSZOB ATLEPVE (>=180 min)!] %d utas x %d HUF = %d HUF karterites!\n",
                       utas_db, fejenkent, ossz_eu261);
            }

            legkorabbi_kovetkezo = kov->indulasi_ido + (time_t)(jaratRepulesiIdoOra(kov) * 3600.0f + 0.5f) + FORDULOIDO_MP;
            erintett_db++;
        }
        else
        {
            if (legkorabbi_kovetkezo > regi_indulas - GATE_CLOSED_MP)
            {
                int puffer_perc = (int)(difftime(regi_indulas, legkorabbi_kovetkezo) / 60.0);
                printf(" [FIGYELEM]  %-7s (%-15s) | Indulas meg tartva, de a 30 perces kapuzarasi ablak serul (%d min maradt)!\n",
                       kov->jaratszam, kov->celallomas, puffer_perc);
            }
            else
            {
                printf(" [ELNYELVE]  %-7s (%-15s) | Elegendo tartalekido, a domino-hatas itt megallt.\n",
                       kov->jaratszam, kov->celallomas);
            }
            break;
        }
    }

    if (lanc_db == 0)
    {
        printf(" [INFO] A(z) %s gephez nincs tovabbi kesobbi jarat beosztva (nincs domino-hatas).\n", forras->lajstromjel);
    }
    printf("===========================================================================\n");
    free(lanc);
}

void noShowKezeles(Jarat *j)
{
    if (j->allapot == LEVEGOBEN || j->allapot == LESZALLT || j->allapot == ELMARADT)
    {
        printf("[!] A(z) %s jarat mar [%s] allapotban van, kapuzaras nem futtathato.\n",
               j->jaratszam, allapotSzoveg(j->allapot));
        return;
    }

    if (j->kapuzaras_elvegezve)
    {
        printf("[!] A(z) %s jarat kapuzarasa (No-Show / Overbooking) mar lefutott, nem ismetelheto meg!\n",
               j->jaratszam);
        return;
    }

    double hatra_mp = difftime(j->indulasi_ido, szimMost());
    if (hatra_mp > (double)GATE_CLOSED_MP)
    {
        printf("[FIGYELEM] A(z) %s jarat indulasig meg %.0f min van hatra (a kapuzaras %d min-nel lep eletbe).\n",
               j->jaratszam, hatra_mp / 60.0, GATE_CLOSED_MP / 60);
        if (beolvasInt("Elrendeli a korai (kezi) kapuzarast es a No-Show feldolgozast? (1 = Igen, 0 = Megsem): ", 0, 1) == 0)
        {
            printf("[INFO] Kapuzaras megszakitva.\n");
            return;
        }
    }

    printf("\n=== KAPUZARAS, NO-SHOW ES OVERBOOKING (EU 261/2004): %s (%s) ===\n",
           j->jaratszam, j->celallomas);
    printf("Statisztikai No-Show varakozas: %.1f%% | Standby utasok a kapunal: %d/%d fo\n",
           j->varhato_noshow_arany * 100.0f, j->varolista.db, j->max_overbooking);

    int kezdeti_utasok = 0;
    int no_show_db = 0;
    int beultetett_ob_db = 0;
    int noshow_kuszob = (int)(j->varhato_noshow_arany * 100.0f);

    /* 1. No-show szures + szellem-mezok teljes torlese (memset) + standby behuzas */
    for (int r = 0; r < SOROK; r++)
    {
        for (int c = 0; c < OSZLOPOK; c++)
        {
            if (j->ulesek[r][c].foglalt)
            {
                kezdeti_utasok++;
                Utas *u = &j->ulesek[r][c];
                int lekesi = (veletlen_szam(1, 100) <= noshow_kuszob);

                if (u->fiz_allapot == FIZETESRE_VAR || lekesi)
                {
                    printf("[NO-SHOW] %s (%d%c | Ok: %s)\n", u->nev, r + 1, 'A' + c,
                           u->fiz_allapot == FIZETESRE_VAR ? "Nem fizetett" : "Lekeste a kapuzarast");
                    memset(u, 0, sizeof(Utas));
                    no_show_db++;

                    if (varolistaKiveszEsBeultet(j, r, c, NULL))
                    {
                        j->ulesek[r][c].fiz_allapot = KIFIZETVE;
                        beultetett_ob_db++;
                    }
                }
            }
        }
    }

    /* 2. Maradek ures helyek feltoltese Standby utasokkal */
    for (int r = 0; r < SOROK && j->varolista.db > 0; r++)
    {
        for (int c = 0; c < OSZLOPOK && j->varolista.db > 0; c++)
        {
            if (!j->ulesek[r][c].foglalt)
            {
                if (varolistaKiveszEsBeultet(j, r, c, NULL))
                {
                    j->ulesek[r][c].fiz_allapot = KIFIZETVE;
                    beultetett_ob_db++;
                }
            }
        }
    }

    /* 3. EU 261/2004 Denied Boarding Compensation */
    if (j->varolista.db > 0)
    {
        int eu_buntetes = (j->tavolsag_km <= 1500.0f) ? 100000 : 160000;
        printf("\n[!!! OVERBOOKING KONFLIKTUS - EU 261/2004 KARTERITES !!!]\n");
        while (j->varolista.db > 0)
        {
            Utas lemaradt = j->varolista.varakozok[j->varolista.head];
            j->varolista.head = (j->varolista.head + 1) % VAROLISTA_MERET;
            j->varolista.db--;

            int teljes = lemaradt.fizetett_ar + eu_buntetes;
            j->karteritesi_alap += eu_buntetes;
            j->visszateritett_osszeg += lemaradt.fizetett_ar;
            j->lemaradt_utasok_db++;
            printf("  -> [KARTERITES] %-16s (%s) | Jegyar (%d) + EU261 (%d) = %d HUF\n",
                   lemaradt.nev, lemaradt.foglalasi_kod, lemaradt.fizetett_ar, eu_buntetes, teljes);
        }
    }

    if (kezdeti_utasok > 0)
    {
        float tenyleges = (float)no_show_db / (float)kezdeti_utasok;
        j->varhato_noshow_arany = 0.7f * j->varhato_noshow_arany + 0.3f * tenyleges;
    }

    j->kapuzaras_elvegezve = 1;
    if (j->allapot == TERVEZETT)
    {
        j->allapot = BESZALLAS;
    }

    printf("\n[KAPUZARAS OSSZESITO] No-Show: %d fo | Beultetett Standby: %d fo | Lemaradt: %d fo | Uj No-Show arany: %.1f%%\n",
           no_show_db, beultetett_ob_db, j->lemaradt_utasok_db, j->varhato_noshow_arany * 100.0f);
    sulypontEsUzemanyagSzamitas(j);
}

void repulesSzimulator(Jarat *j, const Jarat jaratok[], int jaratok_szama, Repulogep flotta[], CrewMember roster[], int roster_db)
{
    const char *fazisok[] =
    {
        "1. BESZALLAS (Boarding)",
        "2. GURULAS (Taxi)",
        "3. FELSZALLAS (Take-off - MTOW es CG ellenorzes)",
        "4. EMELKEDES (Climb)",
        "5. UTAZOMAGASSAG (Cruise - 11.0 km, 850 km/h)",
        "6. SULLYEDES (Descent)",
        "7. LESZALLAS (Landing - Jarat lezarva)"
    };

    if (j->allapot == LESZALLT || j->allapot == ELMARADT || j->allapot == LEVEGOBEN)
    {
        printf("[!] A(z) %s jarat jelenlegi allapota [%s], nem indithato ujra!\n",
               j->jaratszam, allapotSzoveg(j->allapot));
        return;
    }

    printf("\n=== REPULESI SZIMULATOR INDITASA: %s (%s) ===\n", j->jaratszam, j->celallomas);
    flottaSzervizAllapotFrissites(flotta);
    Repulogep *g = (j->gep_idx >= 0 && j->gep_idx < FLOTTA_MERET) ? &flotta[j->gep_idx] : NULL;

    if (g != NULL && (!g->uzemkepes || g->aktiv_hiba != HIBA_NINCS || g->karbantartasig_hatra <= 0 || g->c_check_hatra <= 0))
    {
        printf("[!] FELSZALLAS MEGTAGADVA! A kijelolt gep (%s) AOG/szerviz allapotban van!\n", j->lajstromjel);
        printf("    Hasznalja a Flottakezelot [F] a javitashoz vagy tartalekgep kijelolesehez!\n");
        return;
    }

    float uzemanyag_kg, ossz_tomeg;
    int utas_db;
    kiszamolFizika(j, &uzemanyag_kg, &ossz_tomeg, NULL, NULL, &utas_db);
    if (ossz_tomeg > j->mtow)
    {
        printf("[!] FELSZALLAS MEGTAGADVA! TOW (%.1f kg) > MTOW (%.1f kg)!\n", ossz_tomeg, j->mtow);
        return;
    }
    if (roster != NULL && roster_db > 0)
    {
        int crew_ok = 1;
        if (j->crew_db == 0)
        {
            crew_ok = autoAssignCrew(j, jaratok, jaratok_szama, roster, roster_db, 0);
        }
        else
        {
            /* Korabban kijelolt szemelyzet ujraellenorzese (pl. keses / WOCL / atfedes miatt!) */
            for (int k = 0; k < j->crew_db; k++)
            {
                int talalt = 0;
                for (int r = 0; r < roster_db; r++)
                {
                    if (roster[r].id == j->crew_ids[k])
                    {
                        talalt = 1;
                        if (!ellenorizCrewBeosztasLegality(&roster[r], j, jaratok, jaratok_szama, 0)) crew_ok = 0;
                        break;
                    }
                }
                if (!talalt) crew_ok = 0;
            }
            if (!crew_ok)
            {
                occNaploRogzit(OCC_SZEMELYZET, OCC_WARN, j->jaratszam, "Kijelolt szemelyzet illegalissa valt -> cserecsapat keresese");
                printf("[INFO] A kijelolt szemelyzet illegalissa valt -> uj legalis csapat keresese...\n");
                crew_ok = autoAssignCrew(j, jaratok, jaratok_szama, roster, roster_db, 0);
            }
        }
        if (!crew_ok)
        {
            printf("[!] FELSZALLAS MEGTAGADVA! Nincs FTL-legalis szemelyzet a(z) %s jarathoz!\n", j->jaratszam);
            return;
        }
    }
    float terv_uzemanyag_kg = kiszamolTervezettUzemanyagKg(j);
    float terv_rep_ora      = (j->terv.repulesi_ido_ora > 0.0f) ? j->terv.repulesi_ido_ora : jaratRepulesiIdoOra(j);
    HibaTipus tortent_hiba = HIBA_NINCS;
    j->allapot = LEVEGOBEN;
    fdrEsemenyRogzit(j, "FELSZALL", "Felszallas: %s -> %s (%d utas | gep: %s | terv: %.2f h)", j->indulo_repter, j->erkezo_repter, utas_db, j->lajstromjel, terv_rep_ora);
    for (int f = 0; f < 7; f++)
    {
        printf("\n>>> FAZIS: %s\n", fazisok[f]);
        if (f == 0) prioritasosBeszallas(j);
        if (f == 4)
        {
            int hiba_kuszob = (g != NULL) ? (int)(g->hibavaloszinuseg * 100.0f + 0.5f) : 15;
            if (veletlen_szam(1, 100) <= hiba_kuszob)
            {
                HibaTipus generalt_hiba = (g != NULL) ? sorsolHibaTipusAllapotAlapjan(g) : (HibaTipus)veletlen_szam(1, 4);
                tortent_hiba = generalt_hiba;
                if (g != NULL)
                {
                    g->aktiv_hiba = generalt_hiba;
                    g->uzemkepes = 0;
                    g->stat.meghibasodasok_db++;
                    g->stat.aog_esemenyek_db++;
                }
                j->naplo.meghibasodasok_szama++;
                printf("    [!!! MEGHIBASODAS A LEVEGOBEN: %s !!!]\n", hibaSzoveg(generalt_hiba));
                occNaploRogzit(OCC_HIBA, OCC_CRIT, j->lajstromjel,
                               "Levegoben meghibasodas (%s): %s -> AOG aktiv",
                               j->jaratszam, hibaSzoveg(generalt_hiba));
                fdrEsemenyRogzit(j, "HIBA", "Levegoben hiba: %s (%s AOG)", hibaSzoveg(generalt_hiba), j->lajstromjel);

                switch (generalt_hiba)
                {
                case HIBA_HIDRAULIKAI:
                    printf("    -> [HIDRAULIKA] Fekszarny nyomasvesztes! (+15%% kerozinfogyasztas)\n");
                    j->fogyasztas_kg_km *= 1.15f;
                    fdrEsemenyRogzit(j, "HIDRAULIKA", "Fekszarny nyomasvesztes (+15%% fogyasztas)");
                    break;

                case HIBA_HAJTOMU:
                {
                    const char *kitero[] = {"Becs (VIE)", "Munchen (MUC)", "Zagrab (ZAG)"};
                    int r_idx = veletlen_szam(0, 2);
                    printf("    -> [HAJTOMU] Olajnyomas-eses! MAYDAY atiranyitas: %s -> %s\n", j->celallomas, kitero[r_idx]);
                    occNaploRogzit(OCC_KITERO, OCC_CRIT, j->jaratszam, "MAYDAY kitero (%s): %s -> %s", j->lajstromjel, j->celallomas, kitero[r_idx]);
                    strcpy(j->celallomas, kitero[r_idx]);
                    kinyerRepterKod(j->celallomas, j->erkezo_repter);
                    j->tavolsag_km *= 0.65f;
                    j->repulesi_ido_ora = jaratRepulesiIdoOra(j);
                    j->tenyleges_erkezes_ido = j->indulasi_ido + (time_t)(jaratRepulesiIdoOra(j) * 3600.0f + 0.5f);
                    if (roster != NULL && roster_db > 0)
                        frissitCrewJaratUtan(j, roster, roster_db);
                    j->allapot = LESZALLT;
                    float teny_rep_ora = jaratRepulesiIdoOra(j);
                    float teny_kerozin = uzemanyag_kg * 0.65f;
                    if (g != NULL)
                    {
                        g->repulesi_orak += 1;
                        g->c_check_hatra = (g->c_check_hatra > 0) ? g->c_check_hatra - 1 : 0;
                        g->karbantartasig_hatra = (g->karbantartasig_hatra > 0) ? g->karbantartasig_hatra - 1 : 0;
                        g->stat.teljesitett_utak_db++;
                        g->stat.munkamenet_repult_ora += teny_rep_ora;
                        g->stat.munkamenet_tav_km += j->tavolsag_km;
                        g->stat.szallitott_utas_db += utas_db;
                        g->stat.felkinalt_hely_db += SOROK * OSZLOPOK;
                        frissitAlkatreszKopas(g, teny_rep_ora, ossz_tomeg / j->mtow, tortent_hiba);
                    }
                    j->naplo.teljesitett_utak_db++;
                    j->naplo.ossz_megtett_km += j->tavolsag_km;
                    j->naplo.ossz_uzemanyag_kg += teny_kerozin;
                    j->naplo.ossz_tervezett_uzemanyag_kg += terv_uzemanyag_kg;
                    j->naplo.utolso_tervezett_uzemanyag_kg = terv_uzemanyag_kg;
                    j->naplo.utolso_tenyleges_uzemanyag_kg = teny_kerozin;
                    j->naplo.ossz_tervezett_rep_ora += terv_rep_ora;
                    j->naplo.ossz_tenyleges_rep_ora += teny_rep_ora;
                    j->naplo.utolso_tervezett_rep_ora = terv_rep_ora;
                    j->naplo.utolso_tenyleges_rep_ora = teny_rep_ora;
                    j->naplo.osszegzett_kihasznaltsag += (utas_db / (float)(SOROK * OSZLOPOK)) * 100.0f;
                    fdrEsemenyRogzit(j, "KITERO", "MAYDAY kenyszerleszallas: %s (%.2f h | %.1f kg kerozin)",
                                     j->celallomas, teny_rep_ora, teny_kerozin);
                    printf("[KENYSZERLESZALLAS SIKERES] Landolas itt: %s. A gep AOG szervizbe kerult.\n", j->celallomas);
                    return;
                }

                case HIBA_FUTOMU:
                    printf("    -> [FUTOMU] Szenzorhiba! 45 min Holding pattern (+10%% fogyasztas, +0.75 h repulesi ido).\n");
                    j->extra_repulesi_ido_ora += 0.75f;
                    j->repulesi_ido_ora = jaratRepulesiIdoOra(j);
                    j->fogyasztas_kg_km *= 1.10f;
                    j->aktualis_keses_perc += 45;
                    j->naplo.ossz_keses_perc += 45;
                    j->naplo.kesesek_esetszama++;
                    if (j->aktualis_keses_perc > j->naplo.max_keses_perc)
                        j->naplo.max_keses_perc = j->aktualis_keses_perc;
                    if (j->aktualis_keses_perc >= EU261_KESES_KUSZOB_PERC && !j->eu261_keses_kifizetve)
                    {
                        int fejenkent = (j->tavolsag_km <= 1500.0f) ? 100000 : 160000;
                        int ossz_eu261 = utas_db * fejenkent;
                        j->karteritesi_alap += ossz_eu261;
                        j->eu261_keses_kifizetve = 1;
                        printf("    -> [EU 261/2004 ERKEZESI KESES >= 180 min!] %d utas x %d HUF = %d HUF karterites!\n",
                               utas_db, fejenkent, ossz_eu261);
                    }
                    occNaploRogzit(OCC_KESES, OCC_WARN, j->jaratszam,
                                   "Futomu holding pattern: +45 min (+0.75 h repules, +10%% fogyasztas)");
                    fdrKesesOkRogzit(j, KESES_OK_MUSZAKI, 45);
                    fdrEsemenyRogzit(j, "HOLDING", "Futomu szenzorhiba: +45 min (+0.75 h, +10%% fogyasztas)");
                    break;

                case HIBA_ELEKTRONIKAI:
                    printf("    -> [ELEKTRONIKA] PFD kijelzo kiesett! Tartalek muszerekkel folytatjuk.\n");
                    break;

                default:
                    break;
                }
            }
            else
            {
                printf("    [INFO] Minden rendszer nominalis (11.0 km, 850 km/h).\n");
            }
        }
    }

    j->allapot = LESZALLT;
    j->tenyleges_erkezes_ido = j->indulasi_ido + (time_t)(jaratRepulesiIdoOra(j) * 3600.0f + 0.5f);
    {
        struct tm t_erk = *localtime(&j->tenyleges_erkezes_ido);
        printf("\n[SIKERES LANDOLAS] A(z) %s jarat megerkezett: %s! (Tenyleges erkezes: %02d:%02d | Ossz keses: %d min)\n",
               j->jaratszam, j->celallomas, t_erk.tm_hour, t_erk.tm_min, j->aktualis_keses_perc);
    }

    if (g != NULL)
    {
        int repult_ora = (int)(jaratRepulesiIdoOra(j) + 0.5f);
        if (repult_ora < 1) repult_ora = 1;
        g->repulesi_orak += repult_ora;
        g->karbantartasig_hatra -= repult_ora;
        g->c_check_hatra -= repult_ora;

        if (g->c_check_hatra <= 0)
        {
            g->c_check_hatra = 0;
            g->uzemkepes = 0;
            printf("[KOTELEZO 500 ORAS C-CHECK] %s elerte a nagyjavitasi ciklushatart! AOG letiltas aktiv.\n", g->lajstromjel);
            occNaploRogzit(OCC_KARBANTARTAS, OCC_CRIT, g->lajstromjel, "Kotelezo 500 h C-Check hatar elerve -> AOG letiltas");
        }
        if (g->karbantartasig_hatra <= 0)
        {
            g->karbantartasig_hatra = 0;
            g->uzemkepes = 0;
            printf("[KOTELEZO 100 ORAS A-CHECK] %s elerte a szervizhatart! AOG letiltas aktiv.\n", g->lajstromjel);
            occNaploRogzit(OCC_KARBANTARTAS, OCC_WARN, g->lajstromjel, "Kotelezo 100 h A-Check hatar elerve -> AOG letiltas");
        }

        frissitAlkatreszKopas(g, jaratRepulesiIdoOra(j), ossz_tomeg / j->mtow, tortent_hiba);
        {
            PrediktivElorejelzes pred;
            kiszamolPrediktivElorejelzes(g, &pred);
            if (pred.szint == PRED_KRITIKUS || pred.szint == PRED_AJANLOTT)
            {
                printf("[PREDIKTIV MRO RIASZTAS - %s] %s | Leggyengebb: %s (%.0f%%) | RUL: %.1f h | P(5 ut): %.1f%% -> %s\n",
                       prediktivSzintSzoveg(pred.szint), g->lajstromjel,
                       alkatreszNev(pred.leggyengebb_idx), pred.min_allapot_szaz,
                       pred.becsult_rul_ora, pred.ot_jarat_hiba_esely * 100.0f,
                       szervizTipusSzoveg(pred.ajanlott_szerviz));
                occNaploRogzit(OCC_KARBANTARTAS, (pred.szint == PRED_KRITIKUS) ? OCC_CRIT : OCC_WARN,
                               g->lajstromjel, "Prediktiv riasztas (%s): %s %.0f%%, RUL %.1f h -> %s",
                               prediktivSzintSzoveg(pred.szint), alkatreszNev(pred.leggyengebb_idx),
                               pred.min_allapot_szaz, pred.becsult_rul_ora,
                               szervizTipusSzoveg(pred.ajanlott_szerviz));
            }
        }
    } /* <-- if (g != NULL) vege */

    kiszamolFizika(j, &uzemanyag_kg, NULL, NULL, NULL, &utas_db);
    float teny_rep_ora = jaratRepulesiIdoOra(j);
    if (g != NULL)
    {
        g->stat.teljesitett_utak_db++;
        g->stat.munkamenet_repult_ora += teny_rep_ora;
        g->stat.munkamenet_tav_km += j->tavolsag_km;
        g->stat.szallitott_utas_db += utas_db;
        g->stat.felkinalt_hely_db += SOROK * OSZLOPOK;
    }
    j->naplo.teljesitett_utak_db++;
    j->naplo.ossz_megtett_km += j->tavolsag_km;
    j->naplo.ossz_uzemanyag_kg += uzemanyag_kg;
    j->naplo.ossz_tervezett_uzemanyag_kg += terv_uzemanyag_kg;
    j->naplo.utolso_tervezett_uzemanyag_kg = terv_uzemanyag_kg;
    j->naplo.utolso_tenyleges_uzemanyag_kg = uzemanyag_kg;
    j->naplo.ossz_tervezett_rep_ora += terv_rep_ora;
    j->naplo.ossz_tenyleges_rep_ora += teny_rep_ora;
    j->naplo.utolso_tervezett_rep_ora = terv_rep_ora;
    j->naplo.utolso_tenyleges_rep_ora = teny_rep_ora;
    j->naplo.osszegzett_kihasznaltsag += (utas_db / (float)(SOROK * OSZLOPOK)) * 100.0f;
    {
        float fuel_elt_szaz = (terv_uzemanyag_kg > 1e-3f)
                              ? ((uzemanyag_kg - terv_uzemanyag_kg) / terv_uzemanyag_kg) * 100.0f : 0.0f;
        fdrEsemenyRogzit(j, "LANDOLAS", "Leszallt: %s | Terv: %.2f h -> Teny: %.2f h | Kerozin: %+.1f%%",
                         j->erkezo_repter, terv_rep_ora, teny_rep_ora, fuel_elt_szaz);
    }
    if (roster != NULL && roster_db > 0)
    {
        frissitCrewJaratUtan(j, roster, roster_db);
    }
} /* <-- repulesSzimulator vege */

/* ==================== ADMIN STATISZTIKAK, TESZTEK ES MINIJATEK ==================== */

const char* kesesOkSzoveg(KesesOk ok)
{
    switch (ok)
    {
    case KESES_OK_IDOJARAS:
        return "Idojaras / Vihar";
    case KESES_OK_MUSZAKI:
        return "Muszaki / Holding";
    case KESES_OK_ATC_SLOT:
        return "ATC Palya-slot";
    case KESES_OK_DOMINO:
        return "Domino / Forduloido";
    case KESES_OK_OPERATIV:
        return "Operativ / Kezi";
    default:
        return "Egyeb";
    }
}

void fdrEsemenyRogzit(Jarat *j, const char *fazis, const char *fmt, ...)
{
    if (j == NULL || fmt == NULL) return;
    RepulesiNaplo *n = &j->naplo;

    FdrEsemeny *e = &n->esemenyek[n->esemeny_idx];
    n->esemeny_ossz_db++;
    e->sorszam   = n->esemeny_ossz_db;
    e->idobelyeg = szimMost();
    snprintf(e->fazis, sizeof(e->fazis), "%s", (fazis != NULL && fazis[0] != '\0') ? fazis : "INFO");

    va_list args;
    va_start(args, fmt);
    vsnprintf(e->leiras, sizeof(e->leiras), fmt, args);
    va_end(args);

    n->esemeny_idx = (n->esemeny_idx + 1) % FDR_ESEMENY_KAPACITAS;
    if (n->esemeny_db < FDR_ESEMENY_KAPACITAS)
    {
        n->esemeny_db++;
    }
}

void fdrKesesOkRogzit(Jarat *j, KesesOk ok, int perc)
{
    if (j == NULL || perc <= 0) return;
    int idx = (int)ok;
    if (idx < 0 || idx >= KESES_OK_DB) idx = (int)KESES_OK_OPERATIV;
    j->naplo.keses_ok_perc[idx] += perc;
    j->naplo.keses_ok_db[idx]++;
}

/* Eredeti terv szerinti kerozinszukseglet (kg) a fogyasztasi elteres kiszamitasahoz */
float kiszamolTervezettUzemanyagKg(const Jarat *j)
{
    if (j == NULL) return 0.0f;
    float hasznos_teher = 0.0f;
    for (int r = 0; r < SOROK; r++)
    {
        for (int c = 0; c < OSZLOPOK; c++)
        {
            if (j->ulesek[r][c].foglalt)
            {
                hasznos_teher += j->ulesek[r][c].utas_tomeg + j->ulesek[r][c].poggyasz_tomeg;
            }
        }
    }
    float terheles_szorzo = 1.0f + (hasznos_teher / 25000.0f);
    float terv_tav  = (j->terv.tavolsag_km > 0.0f) ? j->terv.tavolsag_km : j->tavolsag_km;
    float terv_fogy = (j->terv.alap_fogyasztas_kg_km > 0.0f) ? j->terv.alap_fogyasztas_kg_km : j->fogyasztas_kg_km;
    return terv_tav * terv_fogy * terheles_szorzo;
}

void fdrReszletesJaratJelentes(const Jarat *j)
{
    if (j == NULL) return;
    const RepulesiNaplo *n = &j->naplo;

    float rep_elteres_ora  = n->ossz_tenyleges_rep_ora - n->ossz_tervezett_rep_ora;
    float rep_elteres_szaz = (n->ossz_tervezett_rep_ora > 1e-3f)
                             ? (rep_elteres_ora / n->ossz_tervezett_rep_ora) * 100.0f : 0.0f;

    float fuel_elteres_kg   = n->ossz_uzemanyag_kg - n->ossz_tervezett_uzemanyag_kg;
    float fuel_elteres_szaz = (n->ossz_tervezett_uzemanyag_kg > 1e-3f)
                              ? (fuel_elteres_kg / n->ossz_tervezett_uzemanyag_kg) * 100.0f : 0.0f;
    float tenyleges_kg_km   = (n->ossz_megtett_km > 1e-3f)
                              ? (n->ossz_uzemanyag_kg / n->ossz_megtett_km) : 0.0f;
    float atl_kihaszn       = (n->teljesitett_utak_db > 0)
                              ? (n->osszegzett_kihasznaltsag / (float)n->teljesitett_utak_db) : 0.0f;

    printf("\n========================= RESZLETES FDR JELENTES: %s (%s) =========================\n",
           j->jaratszam, j->celallomas);
    printf(" Statusz: [%s] | Gep: %s | Teljesitett utak: %d db | Torolve: %d db | Hibak: %d db\n",
           allapotSzoveg(j->allapot), j->lajstromjel, n->teljesitett_utak_db,
           n->lemondott_jaratok_szama, n->meghibasodasok_szama);
    printf("-----------------------------------------------------------------------------------------------\n");
    printf(" [1. REPULESI IDO (TERVEZETT vs. TENYLEGES)]\n");
    printf("   Kumulalt:  Tervezett: %6.2f h | Tenyleges: %6.2f h | Elteres: %+6.2f h (%+5.1f %%)\n",
           n->ossz_tervezett_rep_ora, n->ossz_tenyleges_rep_ora, rep_elteres_ora, rep_elteres_szaz);
    if (n->teljesitett_utak_db > 0)
    {
        float ut_diff = n->utolso_tenyleges_rep_ora - n->utolso_tervezett_rep_ora;
        printf("   Utolso ut: Tervezett: %6.2f h | Tenyleges: %6.2f h | Elteres: %+6.2f h | Atl. kihaszn: %5.1f %%\n",
               n->utolso_tervezett_rep_ora, n->utolso_tenyleges_rep_ora, ut_diff, atl_kihaszn);
    }

    printf("\n [2. UZEMANYAG-FOGYASZTASI ELTERESEK]\n");
    printf("   Kumulalt:  Tervezett: %8.1f kg | Tenyleges: %8.1f kg | Elteres: %+8.1f kg (%+5.1f %%)\n",
           n->ossz_tervezett_uzemanyag_kg, n->ossz_uzemanyag_kg, fuel_elteres_kg, fuel_elteres_szaz);
    if (n->teljesitett_utak_db > 0)
    {
        float ut_fdiff = n->utolso_tenyleges_uzemanyag_kg - n->utolso_tervezett_uzemanyag_kg;
        printf("   Utolso ut: Tervezett: %8.1f kg | Tenyleges: %8.1f kg | Elteres: %+8.1f kg\n",
               n->utolso_tervezett_uzemanyag_kg, n->utolso_tenyleges_uzemanyag_kg, ut_fdiff);
        printf("   Fajlagos:  Alapterv:  %6.2f kg/km | Tenyleges atlag: %6.2f kg/km (Ossz tav: %.1f km)\n",
               j->terv.alap_fogyasztas_kg_km, tenyleges_kg_km, n->ossz_megtett_km);
    }

    printf("\n [3. KESESI OKOK BONTASA (Ossz: %d min | Esetek: %d db | Max: %d min)]\n",
           n->ossz_keses_perc, n->kesesek_esetszama, n->max_keses_perc);
    int van_keses = 0;
    for (int i = 0; i < KESES_OK_DB; i++)
    {
        if (n->keses_ok_db[i] > 0)
        {
            float arany = (n->ossz_keses_perc > 0)
                          ? ((float)n->keses_ok_perc[i] / (float)n->ossz_keses_perc) * 100.0f : 0.0f;
            printf("   - %-20s: %4d min (%2d eset | %5.1f %%)\n",
                   kesesOkSzoveg((KesesOk)i), n->keses_ok_perc[i], n->keses_ok_db[i], arany);
            van_keses = 1;
        }
    }
    if (!van_keses)
    {
        printf("   (Nem tortent keses ezen a jaraton.)\n");
    }

    printf("\n [4. JARATONKENTI FDR ESEMENYSOR (Tarolt: %d / %d | Osszes: %u)]\n",
           n->esemeny_db, FDR_ESEMENY_KAPACITAS, n->esemeny_ossz_db);
    printf("   #   | Idobelyeg | Fazis      | Esemeny leirasa\n");
    printf("   ----+-----------+------------+-------------------------------------------------------------\n");
    if (n->esemeny_db == 0)
    {
        printf("   (Meg nincs rogzitett FDR esemeny ezen a jaraton.)\n");
    }
    else
    {
        int start = (n->esemeny_db == FDR_ESEMENY_KAPACITAS) ? n->esemeny_idx : 0;
        for (int i = 0; i < n->esemeny_db; i++)
        {
            const FdrEsemeny *e = &n->esemenyek[(start + i) % FDR_ESEMENY_KAPACITAS];
            struct tm *t_ptr = localtime(&e->idobelyeg);
            char ido_str[16] = "N/A";
            if (t_ptr != NULL) strftime(ido_str, sizeof(ido_str), "%H:%M:%S", t_ptr);
            printf("   %3u | %-9s | %-10s | %s\n", e->sorszam, ido_str, e->fazis, e->leiras);
        }
    }
    printf("===============================================================================================\n");
}

void kesesiOkokOsszesito(const Jarat jaratok[], int jaratok_szama)
{
    int ossz_perc[KESES_OK_DB] = {0};
    int ossz_db[KESES_OK_DB] = {0};
    int mind_perc = 0, mind_db = 0;

    for (int k = 0; k < jaratok_szama; k++)
    {
        for (int i = 0; i < KESES_OK_DB; i++)
        {
            ossz_perc[i] += jaratok[k].naplo.keses_ok_perc[i];
            ossz_db[i]   += jaratok[k].naplo.keses_ok_db[i];
            mind_perc    += jaratok[k].naplo.keses_ok_perc[i];
            mind_db      += jaratok[k].naplo.keses_ok_db[i];
        }
    }

    printf("\n==================== LEGITARSASAGI KESESI OKOK OSSZESITESE ====================\n");
    printf(" Kesesi ok            | Esetek | Ossz ido (min) | Atlag (min/eset) | Reszarany\n");
    printf("----------------------+--------+----------------+------------------+----------\n");
    for (int i = 0; i < KESES_OK_DB; i++)
    {
        float atl = (ossz_db[i] > 0) ? ((float)ossz_perc[i] / (float)ossz_db[i]) : 0.0f;
        float arany = (mind_perc > 0) ? ((float)ossz_perc[i] / (float)mind_perc) * 100.0f : 0.0f;
        printf(" %-20s | %4d db| %10d min | %12.1f min | %6.1f %%\n",
               kesesOkSzoveg((KesesOk)i), ossz_db[i], ossz_perc[i], atl, arany);
    }
    printf("----------------------+--------+----------------+------------------+----------\n");
    printf(" OSSZESEN             | %4d db| %10d min | %12.1f min |  100.0 %%\n",
           mind_db, mind_perc, (mind_db > 0) ? ((float)mind_perc / (float)mind_db) : 0.0f);
    printf("===============================================================================\n");
}

void flottaKihasznaltsagJelentes(const Repulogep flotta[], const Jarat jaratok[], int jaratok_szama)
{
    printf("\n========================================= FLOTTA-KIHASZNALTSAG ES TELJESITMENY =========================================\n");
    printf(" Lajstrom | Tipus            | Utak(Telj/Akt) | Repult (h) | Terv.(h) | Napi Util. | Load Factor | Hibak/AOG | Allapot\n");
    printf("----------+------------------+----------------+------------+----------+------------+-------------+-----------+---------\n");

    int uzemkepes_db = 0;
    int ossz_telj_ut = 0;
    float ossz_rep_ora = 0.0f;
    float ossz_terv_ora = 0.0f;
    int ossz_utas = 0, ossz_hely = 0;

    for (int g = 0; g < FLOTTA_MERET; g++)
    {
        int aktiv_utak = 0;
        float aktiv_terv_ora = 0.0f;
        for (int k = 0; k < jaratok_szama; k++)
        {
            if (jaratok[k].gep_idx == g &&
                    jaratok[k].allapot != LESZALLT &&
                    jaratok[k].allapot != ELMARADT)
            {
                aktiv_utak++;
                aktiv_terv_ora += jaratRepulesiIdoOra(&jaratok[k]);
            }
        }

        const GepStatisztika *s = &flotta[g].stat;
        float util_szaz = ((s->munkamenet_repult_ora + aktiv_terv_ora) / FLOTTA_NAPI_KAP_ORA) * 100.0f;
        if (util_szaz > 100.0f) util_szaz = 100.0f;
        float lf_szaz = (s->felkinalt_hely_db > 0)
                        ? ((float)s->szallitott_utas_db / (float)s->felkinalt_hely_db) * 100.0f : 0.0f;

        if (flotta[g].uzemkepes) uzemkepes_db++;
        ossz_telj_ut  += s->teljesitett_utak_db;
        ossz_rep_ora  += s->munkamenet_repult_ora;
        ossz_terv_ora += aktiv_terv_ora;
        ossz_utas     += s->szallitott_utas_db;
        ossz_hely     += s->felkinalt_hely_db;

        printf(" %-8s | %-16s |    %2d / %2d     | %7.2f h  | %5.2f h  |  %6.1f %%  |   %6.1f %%  |   %2d / %2d | %s\n",
               flotta[g].lajstromjel, flotta[g].tipus,
               s->teljesitett_utak_db, aktiv_utak,
               s->munkamenet_repult_ora, aktiv_terv_ora,
               util_szaz, lf_szaz,
               s->meghibasodasok_db, s->aog_esemenyek_db,
               flotta[g].uzemkepes ? "AKTIV" : "AOG");
    }

    float flotta_elerh = ((float)uzemkepes_db / (float)FLOTTA_MERET) * 100.0f;
    float flotta_util  = ((ossz_rep_ora + ossz_terv_ora) / (FLOTTA_MERET * FLOTTA_NAPI_KAP_ORA)) * 100.0f;
    if (flotta_util > 100.0f) flotta_util = 100.0f;
    float flotta_lf    = (ossz_hely > 0) ? ((float)ossz_utas / (float)ossz_hely) * 100.0f : 0.0f;

    printf("========================================================================================================================\n");
    printf(" FLOTTA OSSZESITO: Uzemkepesseg: %d/%d (%.1f %%) | Teljesitett utak: %d db | Repult: %.2f h | Atl. Util: %.1f %% | Atl. LF: %.1f %%\n",
           uzemkepes_db, FLOTTA_MERET, flotta_elerh, ossz_telj_ut, ossz_rep_ora, flotta_util, flotta_lf);
}

int fdrRiportExportFajlba(const char *fajlnev, const Jarat jaratok[], int jaratok_szama, const Repulogep flotta[])
{
    FILE *fp = fopen(fajlnev, "w");
    if (fp == NULL)
    {
        printf("[HIBA] Nem sikerult megnyitni a fajlt irasra: %s\n", fajlnev);
        return 0;
    }

    fprintf(fp, "=== RESZLETES FDR ES FLOTTA-KIHASZNALTSAGI RIPORT ===\n\n");
    fprintf(fp, "Jarat;Celallomas;Utak;TervRepOra;TenyRepOra;TervKerozinKg;TenyKerozinKg;FogyElteresSzaz;OsszKesesMin;Hibak\n");
    for (int k = 0; k < jaratok_szama; k++)
    {
        const RepulesiNaplo *n = &jaratok[k].naplo;
        float f_elt = (n->ossz_tervezett_uzemanyag_kg > 1e-3f)
                      ? ((n->ossz_uzemanyag_kg - n->ossz_tervezett_uzemanyag_kg) / n->ossz_tervezett_uzemanyag_kg) * 100.0f : 0.0f;
        fprintf(fp, "%s;%s;%d;%.2f;%.2f;%.1f;%.1f;%+.1f;%d;%d\n",
                jaratok[k].jaratszam, jaratok[k].celallomas, n->teljesitett_utak_db,
                n->ossz_tervezett_rep_ora, n->ossz_tenyleges_rep_ora,
                n->ossz_tervezett_uzemanyag_kg, n->ossz_uzemanyag_kg,
                f_elt, n->ossz_keses_perc, n->meghibasodasok_szama);
    }

    fprintf(fp, "\nLajstrom;Tipus;TeljesitettUtak;RepultOra;TavKm;SzallitottUtas;FelkinaltHely;Hibak;AOG\n");
    for (int g = 0; g < FLOTTA_MERET; g++)
    {
        const GepStatisztika *s = &flotta[g].stat;
        fprintf(fp, "%s;%s;%d;%.2f;%.1f;%d;%d;%d;%d\n",
                flotta[g].lajstromjel, flotta[g].tipus,
                s->teljesitett_utak_db, s->munkamenet_repult_ora, s->munkamenet_tav_km,
                s->szallitott_utas_db, s->felkinalt_hely_db,
                s->meghibasodasok_db, s->aog_esemenyek_db);
    }

    fclose(fp);
    printf("[OK] FDR es flotta riport exportalva: %s\n", fajlnev);
    return 1;
}

void fdrStatisztikaMenu(const Jarat jaratok[], int jaratok_szama, const Repulogep flotta[])
{
    while (1)
    {
        printf("\n================== RESZLETES FDR ES FLOTTA-STATISZTIKA ==================\n");
        printf("  1. Jaratonkenti reszletes FDR jelentes (esemenysor, ido, fogyasztas, okok)\n");
        printf("  2. Legitarsasagi kesesi okok osszesitese (bontas okonkent)\n");
        printf("  3. Flotta-kihasznaltsag es teljesitmeny (Util %%, Load Factor, AOG)\n");
        printf("  4. Teljes FDR + flotta riport exportalasa (fdr_statisztika.csv)\n");
        printf("  5. Vissza az Admin menube\n");
        printf("=========================================================================\n");

        int op = beolvasInt("Valasztas (1-5): ", 1, 5);
        if (op == 5) break;

        if (op == 1)
        {
            int idx = beolvasInt("Melyik jarat reszletes FDR jelenteset keri?: ", 1, jaratok_szama) - 1;
            fdrReszletesJaratJelentes(&jaratok[idx]);
        }
        else if (op == 2)
        {
            kesesiOkokOsszesito(jaratok, jaratok_szama);
        }
        else if (op == 3)
        {
            flottaKihasznaltsagJelentes(flotta, jaratok, jaratok_szama);
        }
        else if (op == 4)
        {
            fdrRiportExportFajlba("fdr_statisztika.csv", jaratok, jaratok_szama, flotta);
        }
    }
}

void hoterkepMegjelenites(const Jarat *j)
{
    printf("\n=== ULES HOTERKEP (FOGLALASI GYAKORISAG): %s ===\n", j->jaratszam);
    printf(" Sor |   A     B   | Folyoso |   C     D\n");
    printf("-----+-------------+---------+-------------\n");
    for (int r = 0; r < SOROK; r++)
    {
        printf(" %2d  |  %2dx   %2dx  |   | |   |  %2dx   %2dx\n",
               r + 1, j->hoterkep[r][0], j->hoterkep[r][1], j->hoterkep[r][2], j->hoterkep[r][3]);
    }
}

static int cmpUtasNev(const void *a, const void *b)
{
    const UtasListaElem *ua = (const UtasListaElem *)a;
    const UtasListaElem *ub = (const UtasListaElem *)b;
    return strcmp(ua->utas.nev, ub->utas.nev);
}

void utaslistaRendezve(const Jarat *j)
{
    UtasListaElem lista[SOROK * OSZLOPOK];
    int db = 0;

    for (int r = 0; r < SOROK; r++)
    {
        for (int c = 0; c < OSZLOPOK; c++)
        {
            if (j->ulesek[r][c].foglalt)
            {
                lista[db].sor = r;
                lista[db].oszlop = c;
                lista[db].utas = j->ulesek[r][c];
                db++;
            }
        }
    }

    if (db == 0)
    {
        printf("[INFO] Nincs utas a(z) %s jaraton.\n", j->jaratszam);
        return;
    }

    qsort(lista, (size_t)db, sizeof(UtasListaElem), cmpUtasNev);

    printf("\n====================== UTASLISTA ABC SORRENDBEN (qsort): %s ======================\n", j->jaratszam);
    printf("%-20s | Ules | Kor | Utas (kg) | Pogy (kg) | Rakter | Kod        | Fizetett\n", "Nev");
    printf("---------------------+------+-----+-----------+-----------+--------+------------+-----------\n");
    for (int i = 0; i < db; i++)
    {
        printf("%-20s | %2d%c  | %3d | %6.1f kg | %6.1f kg | %-6s | %-10s | %6d HUF\n",
               lista[i].utas.nev, lista[i].sor + 1, 'A' + lista[i].oszlop,
               lista[i].utas.eletkor, lista[i].utas.utas_tomeg, lista[i].utas.poggyasz_tomeg,
               zonaSzovegRovid(lista[i].utas.rakter_zona), lista[i].utas.foglalasi_kod,
               lista[i].utas.fizetett_ar);
    }
    printf("====================================================================================\n");
}

int kiszamolBeszallasiPont(const Jarat *j, int sor, const Utas *u, int *out_kesoi)
{
    int pont = 0;

    if (u->mozgaskorlatozott) pont += 100; /* PRM / pre-boarding: abszolut elsobbseg */
    if (sor < 2)              pont += 60;  /* First Class (1-2. sor) */
    if (u->kisgyerekes)       pont += 45;  /* Csalad kisgyermekkel */
    if (u->vip_kupon)         pont += 30;  /* VIP2026 kupon */

    /* Kesoi foglalas: indulas elott 90 percen belul */
    int kesoi = 0;
    if (u->foglalasi_ido > 0)
    {
        double elotte_mp = difftime(j->indulasi_ido, u->foglalasi_ido);
        if (elotte_mp < (double)KESOI_FOGLALAS_MP)
        {
            kesoi = 1;
            pont -= 15;
        }
    }

    if (out_kesoi != NULL) *out_kesoi = kesoi;
    return pont;
}

/* Sulyozott qsort comparator:
 * 1) Prioritasi pont (csokkeno)
 * 2) Hatulrol elore sorrend azonos pontnal (sor csokkeno -> kisebb folyoso-dugo)
 * 3) Ablak eloszor (A, D megelozi B, C-t)
 * 4) Nev ABC sorrend (determinisztikus dontetlen-feloldas)
 */
static int cmpBeszallas(const void *a, const void *b)
{
    const BeszallasElem *ba = (const BeszallasElem *)a;
    const BeszallasElem *bb = (const BeszallasElem *)b;

    if (ba->pont != bb->pont)
        return bb->pont - ba->pont;

    if (ba->sor != bb->sor)
        return bb->sor - ba->sor;

    int ablak_a = (ba->oszlop == 0 || ba->oszlop == OSZLOPOK - 1) ? 1 : 0;
    int ablak_b = (bb->oszlop == 0 || bb->oszlop == OSZLOPOK - 1) ? 1 : 0;
    if (ablak_a != ablak_b)
        return ablak_b - ablak_a;

    return strcmp(ba->utas->nev, bb->utas->nev);
}

void prioritasosBeszallas(Jarat *j)
{
    BeszallasElem sorrend[SOROK * OSZLOPOK];
    int db = 0;

    for (int r = 0; r < SOROK; r++)
    {
        for (int c = 0; c < OSZLOPOK; c++)
        {
            if (j->ulesek[r][c].foglalt)
            {
                int kesoi = 0;
                sorrend[db].sor = r;
                sorrend[db].oszlop = c;
                sorrend[db].utas = &j->ulesek[r][c];
                sorrend[db].pont = kiszamolBeszallasiPont(j, r, &j->ulesek[r][c], &kesoi);
                sorrend[db].kesoi_foglalas = kesoi;
                db++;
            }
        }
    }

    if (db == 0)
    {
        printf("[INFO] Nincs utas a(z) %s jaraton a beszallasi sorhoz.\n", j->jaratszam);
        return;
    }

    qsort(sorrend, (size_t)db, sizeof(BeszallasElem), cmpBeszallas);

    if (j->allapot == TERVEZETT || j->allapot == KESIK)
    {
        j->allapot = BESZALLAS;
    }

    printf("\n======================= PRIORITASOS BESZALLASI SOR (BOARDING QUEUE): %s =======================\n",
           j->jaratszam);
    printf(" Sulyok: PRM (+100) | First Class (+60) | Kisgyerekes (+45) | VIP (+30) | Kesoi foglalas (-15)\n");
    printf("-------------------------------------------------------------------------------------------------\n");
    printf(" #  | Pont | Ules | Utas neve            | Kategoriak / Indoklas\n");
    printf("----+------+------+----------------------+-------------------------------------------------------\n");
    for (int i = 0; i < db; i++)
    {
        const Utas *u = sorrend[i].utas;
        char cimkek[80] = "";

        if (u->mozgaskorlatozott)      strcat(cimkek, "[PRM +100] ");
        if (sorrend[i].sor < 2)        strcat(cimkek, "[1ST +60] ");
        if (u->kisgyerekes)            strcat(cimkek, "[GYEREK +45] ");
        if (u->vip_kupon)              strcat(cimkek, "[VIP +30] ");
        if (sorrend[i].kesoi_foglalas) strcat(cimkek, "[KESOI -15] ");
        if (cimkek[0] == '\0')         strcpy(cimkek, "Standard");

        printf(" %2d | %4d | %2d%c  | %-20s | %s\n",
               i + 1, sorrend[i].pont, sorrend[i].sor + 1, 'A' + sorrend[i].oszlop,
               u->nev, cimkek);
    }
    printf("=================================================================================================\n");
}

void gyorsUtasFeltoltes(Jarat *j)
{
    if (!jaratModosithatoE(j)) return;

    const char *nev_lista[] =
    {
        "Kovacs_Peter", "Nagy_Anna", "Szabo_Gabor", "Toth_Eszter", "Varga_Zoltan",
        "Horvath_Kata", "Kiss_Balazs", "Molnar_Zsofia", "Nemeth_Laszlo", "Farkas_Kinga",
        "Balogh_Tamas", "Papp_Borbala", "Takacs_Marton", "Bodnar_Lili", "Molnar_David",
        "Orban_Virag", "Kovacs_Bence", "Vincze_Dora", "Hajdu_Levente", "Meszaros_Reka"
    };

    int generalt_db = 0;
    for (int r = 0; r < SOROK; r++)
    {
        for (int c = 0; c < OSZLOPOK; c++)
        {
            if (!j->ulesek[r][c].foglalt)
            {
                Utas u;
                memset(&u, 0, sizeof(Utas));
                u.foglalt = 1;
                snprintf(u.nev, sizeof(u.nev), "%s_%d", nev_lista[veletlen_szam(0, 19)], veletlen_szam(10, 99));
                u.eletkor = veletlen_szam(18, 70);
                u.utas_tomeg = (float)veletlen_szam(58, 98);
                u.poggyasz_tomeg = (float)veletlen_szam(8, 32);
                beallitPoggyaszAlap(&u, r, 0);
                if (!rakterElhelyezPoggyasz(j, &u, 1))
                {
                    u.poggyasz_tomeg = 0.0f;
                    beallitPoggyaszAlap(&u, r, 0);
                }
                u.fizetett_ar = kiszamolUlesAr(j, r, c, u.poggyasz_tomeg, NULL);
                u.fiz_allapot = KIFIZETVE;
                u.vip_kupon = (veletlen_szam(1, 100) <= 15) ? 1 : 0;
                u.mozgaskorlatozott = (r != EXIT_ROW_IDX && veletlen_szam(1, 100) <= 6) ? 1 : 0;
                if (u.mozgaskorlatozott) u.ssr_tipus = (veletlen_szam(0, 1) == 0) ? SSR_WCHR : SSR_WCHC;
                u.kisgyerekes = (r != EXIT_ROW_IDX && veletlen_szam(1, 100) <= 12) ? 1 : 0;
                u.foglalasi_ido = j->indulasi_ido - (time_t)veletlen_szam(35, 300) * 60;
                generalFoglalasiKod(u.foglalasi_kod, sizeof(u.foglalasi_kod), "TST");
                j->ulesek[r][c] = u;
                j->hoterkep[r][c]++;
                generalt_db++;
            }
        }
    }
    printf("[OK] %d uj tesztutas generalva a(z) %s jaratra!\n", generalt_db, j->jaratszam);
    sulypontEsUzemanyagSzamitas(j);
}

void automataStresszTeszt(Jarat *j, const Jarat jaratok[], int jaratok_szama, Repulogep flotta[], CrewMember roster[], int roster_db)

{
    printf("\n=== AUTOMATA STRESSZTESZT: %s (%s) ===\n", j->jaratszam, j->celallomas);
    if (j->allapot == LEVEGOBEN || j->allapot == LESZALLT || j->allapot == ELMARADT)
    {
        printf("[!] A jarat allapota [%s], elobb allitsa vissza TERVEZETT-re (Admin 1)!\n", allapotSzoveg(j->allapot));
        return;
    }
    if (szabadHelyekSzama(j) == SOROK * OSZLOPOK)
    {
        gyorsUtasFeltoltes(j);
    }
    rakterOptimalizalas(j);
    automatikusKiegyensulyozas(j);
    repulesSzimulator(j, jaratok, jaratok_szama, flotta, roster, roster_db);
}

unsigned int kiszamolRegressziosAlairas(const Jarat *j, const Repulogep *g,
                                        float cg_x, float cg_y,
                                        float tow, float kerozin, int utas_db)
{
    unsigned int h = 2166136261U; /* FNV-1a 32-bit hash */
    int mezok[8];
    mezok[0] = (int)(cg_x * 10000.0f + 0.5f);
    mezok[1] = (int)(cg_y * 1000.0f + (cg_y >= 0.0f ? 0.5f : -0.5f));
    mezok[2] = (int)(tow * 10.0f + 0.5f);
    mezok[3] = (int)(kerozin * 10.0f + 0.5f);
    mezok[4] = utas_db;
    mezok[5] = (int)j->allapot;
    mezok[6] = j->naplo.meghibasodasok_szama;
    mezok[7] = (g != NULL) ? (int)g->aktiv_hiba : 0;

    for (int i = 0; i < 8; i++)
    {
        unsigned int v = (unsigned int)mezok[i];
        h ^= (v & 0xFFU);
        h *= 16777619U;
        h ^= ((v >> 8) & 0xFFU);
        h *= 16777619U;
        h ^= ((v >> 16) & 0xFFU);
        h *= 16777619U;
        h ^= ((v >> 24) & 0xFFU);
        h *= 16777619U;
    }
    for (int i = 0; j->celallomas[i] != '\0'; i++)
    {
        h ^= (unsigned int)(unsigned char)j->celallomas[i];
        h *= 16777619U;
    }
    return h;
}

int ellenorizInvariansok(const Jarat jaratok[], int jaratok_szama, int csendes)
{
    int hibak = 0;
    size_t max_kodok = (size_t)jaratok_szama * (SOROK * OSZLOPOK + VAROLISTA_MERET);
    const char **latott_kodok = (max_kodok > 0) ? (const char **)malloc(max_kodok * sizeof(const char *)) : NULL;
    size_t kod_db = 0;

    for (int k = 0; k < jaratok_szama; k++)
    {
        const Jarat *j = &jaratok[k];
        int foglalt_db = 0, szabad_db = 0;

        for (int r = 0; r < SOROK; r++)
        {
            for (int c = 0; c < OSZLOPOK; c++)
            {
                const Utas *u = &j->ulesek[r][c];
                if (u->foglalt == 1)
                {
                    foglalt_db++;
                    if (!foglalasiKodErvenyes(u->foglalasi_kod))
                    {
                        hibak++;
                        if (!csendes) printf("[INV HIBA] %s %d%c: ervenytelen kod (%s)\n", j->jaratszam, r + 1, 'A' + c, u->foglalasi_kod);
                    }
                    else if (latott_kodok != NULL)
                    {
                        for (size_t m = 0; m < kod_db; m++)
                        {
                            if (strcmp(latott_kodok[m], u->foglalasi_kod) == 0)
                            {
                                hibak++;
                                if (!csendes) printf("[INV HIBA] Duplikalt foglalasi kod: %s\n", u->foglalasi_kod);
                                break;
                            }
                        }
                        latott_kodok[kod_db++] = u->foglalasi_kod;
                    }

                    if (!utasUlhetEAzUlesbe(u, r, 1))
                    {
                        hibak++;
                        if (!csendes) printf("[INV HIBA] %s %d%c: veszkijarati szabaly serult (%s)\n", j->jaratszam, r + 1, 'A' + c, u->nev);
                    }
                }
                else if (u->foglalt == 0)
                {
                    szabad_db++;
                }
                else
                {
                    hibak++;
                    if (!csendes) printf("[INV HIBA] %s %d%c: hibas foglalt flag (%d)\n", j->jaratszam, r + 1, 'A' + c, u->foglalt);
                }
            }
        }

        if (foglalt_db + szabad_db != SOROK * OSZLOPOK)
        {
            hibak++;
            if (!csendes) printf("[INV HIBA] %s: foglalt (%d) + szabad (%d) != %d\n", j->jaratszam, foglalt_db, szabad_db, SOROK * OSZLOPOK);
        }

        if (j->varolista.db < 0 || j->varolista.db > VAROLISTA_MERET)
        {
            hibak++;
            if (!csendes) printf("[INV HIBA] %s: hibas varolista meret (%d)\n", j->jaratszam, j->varolista.db);
        }

        float akt_tomeg[4], akt_terf[4];
        int akt_db[4];
        kiszamolRakterTerheles(j, akt_tomeg, akt_terf, akt_db);
        for (int z = 1; z <= 3; z++)
        {
            if (akt_tomeg[z] > RAKTER_MAX_TOMEG[z] + 1e-2f || akt_terf[z] > RAKTER_MAX_TERF[z] + 1e-3f)
            {
                hibak++;
                if (!csendes) printf("[INV HIBA] %s: rakter #%d tulterhelve (%.1f kg, %.3f m^3)\n", j->jaratszam, z, akt_tomeg[z], akt_terf[z]);
            }
        }
    }

    free(latott_kodok);

    /* Aktiv jaratok kozotti gep- es szemelyzet-atfedes ellenorzese */
    for (int a = 0; a < jaratok_szama; a++)
    {
        if (jaratok[a].allapot == LESZALLT || jaratok[a].allapot == ELMARADT) continue;
        time_t a_start = jaratok[a].indulasi_ido;
        time_t a_kesz  = a_start + (time_t)(jaratRepulesiIdoOra(&jaratok[a]) * 3600.0f + 0.5f) + FORDULOIDO_MP;

        for (int b = a + 1; b < jaratok_szama; b++)
        {
            if (jaratok[b].allapot == LESZALLT || jaratok[b].allapot == ELMARADT) continue;
            time_t b_start = jaratok[b].indulasi_ido;
            time_t b_kesz  = b_start + (time_t)(jaratRepulesiIdoOra(&jaratok[b]) * 3600.0f + 0.5f) + FORDULOIDO_MP;

            if (!(a_start < b_kesz && b_start < a_kesz)) continue;

            if (jaratok[a].gep_idx >= 0 && jaratok[a].gep_idx == jaratok[b].gep_idx)
            {
                hibak++;
                if (!csendes) printf("[INV HIBA] Gep-atfedes (gep #%d): %s es %s\n", jaratok[a].gep_idx, jaratok[a].jaratszam, jaratok[b].jaratszam);
            }

            for (int ca = 0; ca < jaratok[a].crew_db; ca++)
            {
                for (int cb = 0; cb < jaratok[b].crew_db; cb++)
                {
                    if (jaratok[a].crew_ids[ca] > 0 && jaratok[a].crew_ids[ca] == jaratok[b].crew_ids[cb])
                    {
                        hibak++;
                        if (!csendes) printf("[INV HIBA] Szemelyzet-atfedes (#%d): %s es %s\n", jaratok[a].crew_ids[ca], jaratok[a].jaratszam, jaratok[b].jaratszam);
                    }
                }
            }
        }
    }

    return hibak;
}

void automataTesztCsomag(void)
{
    int volt_szim = szimOraAktivE();
    time_t regi_ido = szimMost();
    time_t ref_ido = szimOraReferenciaIdo();
    int osszes = 5;
    int sikeres = 0;

    occNaploSzuneteltet(1);
    printf("\n======================= AUTOMATA TESZT- ES INVARIANSCSOMAG =======================\n");

    /* TESZT 1: Foglalas lejarati hatara (14:59 meg el -> 15:00 torlodik) */
    {
        srand(DEFAULT_REGRESSZIOS_SEED);
        szimOraBeallit(ref_ido);
        Repulogep tf[FLOTTA_MERET];
        Jarat j1;
        flottaInicializalasa(tf);
        jaratokInicializalasa(&j1, 1, tf);

        j1.ulesek[0][0].foglalt = 1;
        strcpy(j1.ulesek[0][0].nev, "Lejarat_Teszt");
        j1.ulesek[0][0].eletkor = 30;
        j1.ulesek[0][0].utas_tomeg = 75.0f;
        j1.ulesek[0][0].fiz_allapot = FIZETESRE_VAR;
        j1.ulesek[0][0].foglalasi_ido = ref_ido;
        generalFoglalasiKod(j1.ulesek[0][0].foglalasi_kod, sizeof(j1.ulesek[0][0].foglalasi_kod), "BK");

        szimOraElore(FOGLALAS_LEJARAT_MP - 1);
        int l1 = lejartFoglalasokEllenorzese(&j1, 1);
        int el_meg = j1.ulesek[0][0].foglalt;

        szimOraElore(1);
        int l2 = lejartFoglalasokEllenorzese(&j1, 1);
        int ok = (l1 == 0 && el_meg == 1 && l2 == 1 && !j1.ulesek[0][0].foglalt &&
                  ellenorizInvariansok(&j1, 1, 0) == 0);
        printf(" [%-4s] 1. Foglalas-lejarat pontos hatara (14:59 -> 15:00)\n", ok ? "PASS" : "FAIL");
        if (ok) sikeres++;
    }

    /* TESZT 2: Foglalas -> realloc jaratbovites -> Undo */
    {
        srand(DEFAULT_REGRESSZIOS_SEED);
        szimOraBeallit(ref_ido);
        Repulogep tf[FLOTTA_MERET];
        flottaInicializalasa(tf);

        Jarat *tj = (Jarat *)malloc(2U * sizeof(Jarat));
        UndoStack uverem = { NULL, -1, 0 };
        int ok = 0;

        if (tj != NULL)
        {
            jaratokInicializalasa(tj, 2, tf);
            UndoElem ue;
            memset(&ue, 0, sizeof(ue));
            ue.tipus = 1;
            ue.jarat_idx = 0;
            ue.r1 = 0;
            ue.c1 = 0;
            ue.regi_utas1 = tj[0].ulesek[0][0];

            tj[0].ulesek[0][0].foglalt = 1;
            strcpy(tj[0].ulesek[0][0].nev, "Realloc_Teszt");
            tj[0].ulesek[0][0].eletkor = 28;
            tj[0].ulesek[0][0].utas_tomeg = 72.0f;
            tj[0].ulesek[0][0].fiz_allapot = KIFIZETVE;
            tj[0].ulesek[0][0].foglalasi_ido = ref_ido;
            generalFoglalasiKod(tj[0].ulesek[0][0].foglalasi_kod, sizeof(tj[0].ulesek[0][0].foglalasi_kod), "BK");

            snprintf(ue.leiras, sizeof(ue.leiras), "Realloc_Teszt -> 1A (%s)", tj[0].ulesek[0][0].foglalasi_kod);

            int p_ok = undoPush(&uverem, ue);
            Jarat *uj = (Jarat *)realloc(tj, 3U * sizeof(Jarat));
            if (uj != NULL)
            {
                tj = uj;
                jaratokInicializalasa(&tj[2], 1, tf);
                tj[2].indulasi_ido = ref_ido + 6 * 3600;
                gepHozzarendeleseJarathoz(&tj[2], tf, 5);
                undoVegrehajtas(&uverem, tj, 3);
                ok = (p_ok && !tj[0].ulesek[0][0].foglalt && ellenorizInvariansok(tj, 3, 0) == 0);
            }
            free(tj);
            free(uverem.adatok);
        }
        printf(" [%-4s] 2. Foglalas -> realloc jaratbovites -> Undo + Invariansok\n", ok ? "PASS" : "FAIL");
        if (ok) sikeres++;
    }

    /* TESZT 3: WOCL ejszakai ativeles (22:00->06:30, 01:00->06:30, 10:00->13:00) */
    {
        struct tm t_est;
        memset(&t_est, 0, sizeof(t_est));
        t_est.tm_year  = 2026 - 1900;
        t_est.tm_mon   = 5;
        t_est.tm_mday  = 1;
        t_est.tm_hour  = 22;
        t_est.tm_isdst = -1;
        time_t t22 = mktime(&t_est);

        int w1 = erintiWOCL(t22, t22 + 8 * 3600 + 1800);            /* 22:00 -> 06:30 = 1 */
        int w2 = erintiWOCL(t22 + 3 * 3600, t22 + 8 * 3600 + 1800); /* 01:00 -> 06:30 = 1 */
        int w3 = erintiWOCL(ref_ido, ref_ido + 3 * 3600);           /* 10:00 -> 13:00 = 0 */
        int ok = (w1 == 1 && w2 == 1 && w3 == 0);
        printf(" [%-4s] 3. WOCL ejszakai ablak teszt (22:00->06:30, 01:00->06:30, 10:00->13:00)\n", ok ? "PASS" : "FAIL");
        if (ok) sikeres++;
    }

    /* TESZT 4: Teljes stresszteszt utan 0 invarians-hiba */
    {
        srand(DEFAULT_REGRESSZIOS_SEED);
        szimOraBeallit(ref_ido);
        Repulogep tf[FLOTTA_MERET];
        Jarat j4;
        CrewMember tr[MAX_ROSTER_MERET];
        int tr_db = 0;

        flottaInicializalasa(tf);
        jaratokInicializalasa(&j4, 1, tf);
        rosterInicializalasa(tr, &tr_db);
        automataStresszTeszt(&j4, &j4, 1, tf, tr, tr_db);

        int inv = ellenorizInvariansok(&j4, 1, 0);
        int ok = (inv == 0);
        printf(" [%-4s] 4. Teljes stresszteszt (Feltoltes + Trim + Repules) -> Invariansok (%d hiba)\n",
               ok ? "PASS" : "FAIL", inv);
        if (ok) sikeres++;
    }

    /* TESZT 5: Szelmodell (ido, TAS/GS uzemanyag-arany, FTL heti limit hatar) */
    {
        srand(DEFAULT_REGRESSZIOS_SEED);
        szimOraBeallit(ref_ido);
        Repulogep tf[FLOTTA_MERET];
        CrewMember tr[MAX_ROSTER_MERET];
        int tr_db = 0;
        Jarat j5;

        flottaInicializalasa(tf);
        rosterInicializalasa(tr, &tr_db);
        jaratokInicializalasa(&j5, 1, tf);
        j5.tavolsag_km = 800.0f; /* szelcsendben pontosan 1.50 h -> Molnar David (58.5/60 h) hatara */
        j5.extra_repulesi_ido_ora = 0.0f;

        j5.szel_kmh = 0.0f;
        float t0 = jaratRepulesiIdoOra(&j5), f0 = 0.0f;
        kiszamolFizika(&j5, &f0, NULL, NULL, NULL, NULL);
        int ftl0 = ellenorizCrewTagLegality(&tr[6], &j5, 1); /* #203 Molnar David: 58.5 h */

        j5.szel_kmh = -120.0f;
        float th = jaratRepulesiIdoOra(&j5), fh = 0.0f;
        kiszamolFizika(&j5, &fh, NULL, NULL, NULL, NULL);
        int ftlh = ellenorizCrewTagLegality(&tr[6], &j5, 1); /* 1.68 h -> 60.18 h > 60 h -> ILLEGAL */

        j5.szel_kmh = 120.0f;
        float tt = jaratRepulesiIdoOra(&j5), ft = 0.0f;
        kiszamolFizika(&j5, &ft, NULL, NULL, NULL, NULL);
        int ftlt = ellenorizCrewTagLegality(&tr[6], &j5, 1); /* 1.37 h -> LEGAL */

        int ok = (th > t0 && t0 > tt &&
                  fh > f0 && f0 > ft &&
                  fabsf((fh / f0) - (800.0f / 680.0f)) < 1e-4f &&
                  ftl0 == 1 && ftlh == 0 && ftlt == 1);
        printf(" [%-4s] 5. Szelmodell (ido, TAS/GS kerozin, FTL hatar -120/0/+120 km/h)\n", ok ? "PASS" : "FAIL");
        if (ok) sikeres++;
    }

    printf("==================================================================================\n");
    printf(" EREDMENY: %d / %d teszt SIKERES (%s)\n", sikeres, osszes, (sikeres == osszes) ? "MINDEN OK" : "HIBAT TALALTAM");
    printf("==================================================================================\n");

    occNaploSzuneteltet(0);
    if (volt_szim) szimOraBeallit(regi_ido);
    else           szimOraValosra();
}

void regressziosModMenu(void)
{
    static int elozo_van = 0;
    static unsigned int elozo_seed = 0;
    static unsigned int elozo_alairas = 0;
    static int determinisztikus_elo = 0;
    static unsigned int elo_seed = DEFAULT_REGRESSZIOS_SEED;

    printf("\n=================== DETERMINISZTIKUS SEED / REGRESSZIOS MOD ===================\n");
    printf(" Jelenlegi elo RNG mod: %s", determinisztikus_elo ? "DETERMINISZTIKUS" : "VALOS VELETLEN (time)");
    if (determinisztikus_elo) printf(" (seed = %u)", elo_seed);
    printf("\n");
    printf("   1. Izolalt regresszios stresszteszt (srand(%u) + tiszta sandbox)\n", DEFAULT_REGRESSZIOS_SEED);
    printf("   2. Izolalt regresszios stresszteszt egyedi seeddel\n");
    printf("   3. Elo rendszer RNG rogzitese fix seedre (hibakereseshez)\n");
    printf("   4. Elo rendszer visszaallitasa valos veletlenszamra (time(NULL))\n");
    printf("   5. Automata invarians- es egysegteszt csomag (PASS/FAIL riport)\n");
    printf("   6. Vissza az Admin menube\n");
    printf("===============================================================================\n");

    int op = beolvasInt("Valasztas (1-6): ", 1, 6);
    if (op == 6) return;

    if (op == 1 || op == 2)
    {
        unsigned int seed = DEFAULT_REGRESSZIOS_SEED;
        if (op == 2)
        {
            seed = (unsigned int)beolvasInt("Adja meg a fix seed erteket (1 - 1000000): ", 1, 1000000);
        }

        /* Seed rogzitese meg az inicializalas elott -> No-Show arany es utasok is 100% azonosak */
        srand(seed);
        int volt_szim = szimOraAktivE();
        time_t regi_ido = szimMost();
        szimOraBeallit(szimOraReferenciaIdo());
        Repulogep teszt_flotta[FLOTTA_MERET];
        Jarat teszt_jarat;
        CrewMember teszt_roster[MAX_ROSTER_MERET];
        int teszt_roster_db = 0;

        flottaInicializalasa(teszt_flotta);
        jaratokInicializalasa(&teszt_jarat, 1, teszt_flotta);
        rosterInicializalasa(teszt_roster, &teszt_roster_db);

        printf("\n>>> [REGRESSZIOS FUTAS INDUL | seed = %u] <<<\n", seed);
        occNaploSzuneteltet(1);
        automataStresszTeszt(&teszt_jarat, &teszt_jarat, 1, teszt_flotta, teszt_roster, teszt_roster_db);
        occNaploSzuneteltet(0);

        float kerozin = 0.0f, tow = 0.0f, cg_x = 0.0f, cg_y = 0.0f;
        int utas_db = 0;
        kiszamolFizika(&teszt_jarat, &kerozin, &tow, &cg_x, &cg_y, &utas_db);

        unsigned int alairas = kiszamolRegressziosAlairas(
                                   &teszt_jarat, &teszt_flotta[0], cg_x, cg_y, tow, kerozin, utas_db);
        int inv_hibak = ellenorizInvariansok(&teszt_jarat, 1, 0);
        printf(" Invariansok:     %s (%d hiba)\n", (inv_hibak == 0) ? "OK" : "HIBA!", inv_hibak);

        printf("\n==================== REGRESSZIOS OSSZESITO (seed = %u) ====================\n", seed);
        printf(" Jarat / Gep:     %s -> %s (%s)\n",
               teszt_jarat.jaratszam, teszt_jarat.celallomas, teszt_flotta[0].lajstromjel);
        printf(" Statusz / Hiba:  [%s] | Aktiv hiba: %s (Meghibasodasok: %d db)\n",
               allapotSzoveg(teszt_jarat.allapot), hibaSzoveg(teszt_flotta[0].aktiv_hiba),
               teszt_jarat.naplo.meghibasodasok_szama);
        printf(" Fizika:          Utas: %d fo | TOW: %.1f kg | Kerozin: %.1f kg\n", utas_db, tow, kerozin);
        printf(" Sulypont:        X_CG: %.4f m | Y_CG: %+.3f m\n", cg_x, cg_y);
        printf(" Alairas (FNV1a): 0x%08X\n", alairas);

        if (elozo_van && elozo_seed == seed)
        {
            if (alairas == elozo_alairas)
            {
                printf(" [REGRESSZIO OK] 100%%-os egyezes az elozo futassal (0x%08X == 0x%08X)!\n",
                       alairas, elozo_alairas);
            }
            else
            {
                printf(" [REGRESSZIO ELTERES!] Elozo: 0x%08X != Uj: 0x%08X!\n",
                       elozo_alairas, alairas);
            }
        }
        else
        {
            printf(" [INFO] Referencia-alairas elmentve. Futtassa ujra ugyanezzel a seeddel az egyezes-ellenorzeshez!\n");
        }
        printf("===========================================================================\n");

        elozo_van = 1;
        elozo_seed = seed;
        elozo_alairas = alairas;

        /* Elo rendszer RNG allapotanak visszaallitasa */
        if (determinisztikus_elo)
            srand(elo_seed);
        else
            srand((unsigned int)time(NULL));

        if (volt_szim)
            szimOraBeallit(regi_ido);
        else
            szimOraValosra();
    }
    else if (op == 3)
    {
        elo_seed = (unsigned int)beolvasInt("Elo rendszer fix seed erteke (pl. 42, 1 - 1000000): ", 1, 1000000);
        determinisztikus_elo = 1;
        srand(elo_seed);
        printf("[OK] Determinisztikus mod AKTIV az elo rendszerben (srand(%u))!\n", elo_seed);
    }
    else if (op == 4)
    {
        determinisztikus_elo = 0;
        srand((unsigned int)time(NULL));
        printf("[OK] Valos veletlenszam-generator visszaallitva (srand(time(NULL))).\n");
    }
    else if (op == 5)
    {
    automataTesztCsomag();
    if (determinisztikus_elo) srand(elo_seed);
    else                      srand((unsigned int)time(NULL));
    }
}

/* ==================== DODGE MINIJATEK (VALOS IDEJU) ==================== */

static const char *AKADALY_FORMA[] =
{
    " _   ",
    "| |_ ",
    "|_| |",
    "  |_|"
};

static const char *REPULO_FORMA[] =
{
    " ^ ",
    "<^>"
};

#define AKADALY_SOROK           (int)(sizeof(AKADALY_FORMA) / sizeof(AKADALY_FORMA[0]))
#define REPULO_SOROK            (int)(sizeof(REPULO_FORMA) / sizeof(REPULO_FORMA[0]))
#define DODGE_SZELESSEG         32
#define DODGE_MAGASSAG          22
#define DODGE_MAX_AKADALY       10
#define DODGE_MIN_TERKOZ        5
#define DODGE_AKADALY_LEPES_KOZ 3

typedef struct
{
    int x;
    int y;
    int aktiv;
} Akadaly;

static int formaMaxSzelesseg(const char *forma[], int sorok)
{
    int max_szel = 0;
    for (int i = 0; i < sorok; i++)
    {
        int hossz = (int)strlen(forma[i]);
        if (hossz > max_szel) max_szel = hossz;
    }
    return max_szel;
}

#ifndef _WIN32
static int kbhit(void)
{
    struct termios oldt, newt;
    int ch, oldf;
    tcgetattr(STDIN_FILENO, &oldt);
    newt = oldt;
    newt.c_lflag &= ~(tcflag_t)(ICANON | ECHO);
    tcsetattr(STDIN_FILENO, TCSANOW, &newt);
    oldf = fcntl(STDIN_FILENO, F_GETFL, 0);
    fcntl(STDIN_FILENO, F_SETFL, oldf | O_NONBLOCK);
    ch = getchar();
    tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
    fcntl(STDIN_FILENO, F_SETFL, oldf);
    if (ch != EOF)
    {
        ungetc(ch, stdin);
        return 1;
    }
    return 0;
}

static int getch(void)
{
    struct termios oldt, newt;
    int ch;
    tcgetattr(STDIN_FILENO, &oldt);
    newt = oldt;
    newt.c_lflag &= ~(tcflag_t)(ICANON | ECHO);
    tcsetattr(STDIN_FILENO, TCSANOW, &newt);
    ch = getchar();
    tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
    return ch;
}
#endif

static void kurzorElrejt(void)
{
#ifdef _WIN32
    HANDLE consoleHandle = GetStdHandle(STD_OUTPUT_HANDLE);
    CONSOLE_CURSOR_INFO info;
    info.dwSize = 100;
    info.bVisible = FALSE;
    SetConsoleCursorInfo(consoleHandle, &info);
#else
    printf("\033[?25l");
#endif
}

static void kurzorVisszaallit(void)
{
#ifdef _WIN32
    HANDLE consoleHandle = GetStdHandle(STD_OUTPUT_HANDLE);
    CONSOLE_CURSOR_INFO info;
    info.dwSize = 20;
    info.bVisible = TRUE;
    SetConsoleCursorInfo(consoleHandle, &info);
#else
    printf("\033[?25h");
#endif
}

static void kurzorElejere(void)
{
#ifdef _WIN32
    COORD coord = {0, 0};
    SetConsoleCursorPosition(GetStdHandle(STD_OUTPUT_HANDLE), coord);
#else
    printf("\033[H");
#endif
}

static void kepernyoTorles(void)
{
#ifdef _WIN32
    system("cls");
#else
    int r = system("clear");
    (void)r;
#endif
}

static void palyaRajzol(int repulo_x, const Akadaly akadalyok[], int pontszam, int rekord, int sebesseg_ms)
{
    char buffer[DODGE_MAGASSAG + 2][DODGE_SZELESSEG + 2];

    for (int y = 0; y < DODGE_MAGASSAG + 2; y++)
    {
        for (int x = 0; x < DODGE_SZELESSEG + 2; x++)
        {
            if (y == 0 || y == DODGE_MAGASSAG + 1)
                buffer[y][x] = (x == 0 || x == DODGE_SZELESSEG + 1) ? '+' : '-';
            else if (x == 0 || x == DODGE_SZELESSEG + 1)
                buffer[y][x] = '|';
            else
                buffer[y][x] = ' ';
        }
    }

    for (int i = 0; i < DODGE_MAX_AKADALY; i++)
    {
        if (akadalyok[i].aktiv)
        {
            for (int r = 0; r < AKADALY_SOROK; r++)
            {
                int py = akadalyok[i].y + r;
                if (py >= 1 && py <= DODGE_MAGASSAG)
                {
                    int sor_hossz = (int)strlen(AKADALY_FORMA[r]);
                    for (int c = 0; c < sor_hossz; c++)
                    {
                        int px = akadalyok[i].x + c;
                        char ch = AKADALY_FORMA[r][c];
                        if (ch != ' ' && px >= 1 && px <= DODGE_SZELESSEG)
                            buffer[py][px] = ch;
                    }
                }
            }
        }
    }

    int repulo_top_y = DODGE_MAGASSAG - REPULO_SOROK + 1;
    for (int r = 0; r < REPULO_SOROK; r++)
    {
        int py = repulo_top_y + r;
        int sor_hossz = (int)strlen(REPULO_FORMA[r]);
        for (int c = 0; c < sor_hossz; c++)
        {
            int px = repulo_x + c;
            char ch = REPULO_FORMA[r][c];
            if (ch != ' ' && py >= 1 && py <= DODGE_MAGASSAG && px >= 1 && px <= DODGE_SZELESSEG)
                buffer[py][px] = ch;
        }
    }

    kurzorElejere();
    printf("  DODGE MINIGAME | Pont: %-5d | Rekord: %-5d | Tick: %2d ms\n", pontszam, rekord, sebesseg_ms);
    printf("  Iranyitas: [A / Balra]  [D / Jobbra]  [Q - Kilepes]\n");

    for (int y = 0; y < DODGE_MAGASSAG + 2; y++)
    {
        printf("  ");
        for (int x = 0; x < DODGE_SZELESSEG + 2; x++)
            putchar(buffer[y][x]);
        putchar('\n');
    }
    fflush(stdout);
}

static int utkozesEllenorzes(int repulo_x, const Akadaly akadalyok[])
{
    int repulo_top_y = DODGE_MAGASSAG - REPULO_SOROK + 1;

    for (int i = 0; i < DODGE_MAX_AKADALY; i++)
    {
        if (!akadalyok[i].aktiv) continue;

        for (int ar = 0; ar < AKADALY_SOROK; ar++)
        {
            int ay = akadalyok[i].y + ar;
            int a_hossz = (int)strlen(AKADALY_FORMA[ar]);

            for (int ac = 0; ac < a_hossz; ac++)
            {
                if (AKADALY_FORMA[ar][ac] == ' ') continue;
                int ax = akadalyok[i].x + ac;

                for (int rr = 0; rr < REPULO_SOROK; rr++)
                {
                    int ry = repulo_top_y + rr;
                    if (ay != ry) continue;

                    int r_hossz = (int)strlen(REPULO_FORMA[rr]);
                    for (int rc = 0; rc < r_hossz; rc++)
                    {
                        if (REPULO_FORMA[rr][rc] == ' ') continue;
                        int rx = repulo_x + rc;
                        if (ax == rx && ay == ry) return 1;
                    }
                }
            }
        }
    }
    return 0;
}

static int szabadUjAkadalynak(const Akadaly akadalyok[])
{
    int kezdo_y = 1 - AKADALY_SOROK + 1;
    int szukseges_tavolsag = AKADALY_SOROK + DODGE_MIN_TERKOZ;

    for (int i = 0; i < DODGE_MAX_AKADALY; i++)
    {
        if (akadalyok[i].aktiv && akadalyok[i].y - kezdo_y < szukseges_tavolsag)
            return 0;
    }
    return 1;
}

void dodgeMinijatek(void)
{
    static int rekord = 0; /* Megmarad a fomenu es a jatek kozotti valtasoknal is */
    int repulo_szel  = formaMaxSzelesseg(REPULO_FORMA, REPULO_SOROK);
    int akadaly_szel = formaMaxSzelesseg(AKADALY_FORMA, AKADALY_SOROK);
    int program_fut = 1;

    kurzorElrejt();

    while (program_fut)
    {
        Akadaly akadalyok[DODGE_MAX_AKADALY] = {{0}};
        int repulo_x = (DODGE_SZELESSEG - repulo_szel) / 2 + 1;
        int pontszam = 0;
        int frame_szamlalo = 0;
        int sebesseg_ms = 65;
        int kor_fut = 1;
        int kilepett_menet_kozben = 0;

        while (kbhit())
        {
            getch();
        }
        kepernyoTorles();

        while (kor_fut)
        {
            while (kbhit())
            {
                int gomb = getch();

                if (gomb == 0 || gomb == 224)
                {
                    gomb = getch();
                    if (gomb == 75 && repulo_x > 1) repulo_x--;
                    if (gomb == 77 && repulo_x <= DODGE_SZELESSEG - repulo_szel) repulo_x++;
                }
                else if (gomb == 27)
                {
                    if (kbhit() && getch() == '[')
                    {
                        int irany = getch();
                        if (irany == 'D' && repulo_x > 1) repulo_x--;
                        if (irany == 'C' && repulo_x <= DODGE_SZELESSEG - repulo_szel) repulo_x++;
                    }
                }
                else
                {
                    if ((gomb == 'a' || gomb == 'A') && repulo_x > 1)
                        repulo_x--;
                    else if ((gomb == 'd' || gomb == 'D') && repulo_x <= DODGE_SZELESSEG - repulo_szel)
                        repulo_x++;
                    else if (gomb == 'q' || gomb == 'Q')
                    {
                        kor_fut = 0;
                        program_fut = 0;
                        kilepett_menet_kozben = 1;
                    }
                }
            }

            if (!kor_fut) break;

            if (utkozesEllenorzes(repulo_x, akadalyok))
            {
                palyaRajzol(repulo_x, akadalyok, pontszam, rekord, sebesseg_ms);
                break;
            }

            frame_szamlalo++;
            if (frame_szamlalo % DODGE_AKADALY_LEPES_KOZ == 0)
            {
                for (int i = 0; i < DODGE_MAX_AKADALY; i++)
                {
                    if (akadalyok[i].aktiv)
                    {
                        akadalyok[i].y++;
                        if (akadalyok[i].y > DODGE_MAGASSAG)
                        {
                            akadalyok[i].aktiv = 0;
                            pontszam += 10;
                            if (pontszam > rekord) rekord = pontszam;
                            if (pontszam % 100 == 0 && sebesseg_ms > 30) sebesseg_ms -= 4;
                        }
                    }
                }

                if (szabadUjAkadalynak(akadalyok) && (rand() % 100 < 50))
                {
                    for (int i = 0; i < DODGE_MAX_AKADALY; i++)
                    {
                        if (!akadalyok[i].aktiv)
                        {
                            akadalyok[i].aktiv = 1;
                            akadalyok[i].x = 1 + (rand() % (DODGE_SZELESSEG - akadaly_szel + 1));
                            akadalyok[i].y = 1 - AKADALY_SOROK + 1;
                            break;
                        }
                    }
                }
            }

            palyaRajzol(repulo_x, akadalyok, pontszam, rekord, sebesseg_ms);
            if (utkozesEllenorzes(repulo_x, akadalyok)) break;
            SLEEP_MS(sebesseg_ms);
        }

        if (!kilepett_menet_kozben)
        {
            printf("\n  ========================================\n");
            printf("   GAME OVER! Utkoztel egy akadallyal!\n");
            printf("   Pontszam: %-5d | Eddigi rekord: %-5d\n", pontszam, rekord);
            printf("   [R / Enter] Ujrakezdes   |   [Q] Vissza a fomenube\n");
            printf("  ========================================\n");
            fflush(stdout);

            SLEEP_MS(250);
            while (kbhit())
            {
                getch();
            }
            while (1)
            {
                int valasz = getch();
                if (valasz == 'r' || valasz == 'R' || valasz == '\r' || valasz == '\n')
                    break;
                else if (valasz == 'q' || valasz == 'Q')
                {
                    program_fut = 0;
                    break;
                }
            }
        }
    }

    while (kbhit())
    {
        getch();
    }
    kurzorVisszaallit();
    kepernyoTorles();
    printf("[DODGE] Visszateres az OCC fomenube... (Rekord: %d pont)\n", rekord);
}

/* ==================== ADMINMENU ==================== */

void adminMenu(Jarat **jaratok_ptr, int *jaratok_szama_ptr, UndoStack *verem, Repulogep flotta[], CrewMember roster[], int roster_db)
{
    static int hibas_probalkozasok = 0;
    static time_t zarolas_vege = 0;

    time_t most = time(NULL);
    if (zarolas_vege > 0)
    {
        if (most < zarolas_vege)
        {
            int hatra_s = (int)difftime(zarolas_vege, most);
            printf("[ZAROLVA] Az admin menu ideiglenesen le van tiltva! Hatralevo ido: %d s.\n", hatra_s);
            return;
        }
        /* Lejart a 30 s zarolas -> tiszta lappal indulhat */
        zarolas_vege = 0;
        hibas_probalkozasok = 0;
    }

    while (hibas_probalkozasok < MAX_ADMIN_PROBA)
    {
        char jelszo[20];
        beolvasString("Admin jelszo (0 = vissza): ", jelszo, (int)sizeof(jelszo));

        if (strcmp(jelszo, "0") == 0)
        {
            return;
        }

        if (strcmp(jelszo, ADMIN_JELSZO) == 0)
        {
            hibas_probalkozasok = 0;
            zarolas_vege = 0;
            break;
        }

        hibas_probalkozasok++;
        int maradt = MAX_ADMIN_PROBA - hibas_probalkozasok;
        if (maradt > 0)
        {
            printf("[!] Hibas jelszo! Hatralevo probalkozasok: %d db.\n", maradt);
        }
        else
        {
            zarolas_vege = time(NULL) + ADMIN_ZAROLAS_MP;
            printf("[ZAROLVA] %d hibas probalkozas! Admin menu zarolva %d s idotartamra.\n",
                   MAX_ADMIN_PROBA, ADMIN_ZAROLAS_MP);
            return;
        }
    }

    while (1)
    {
        Jarat *jaratok = *jaratok_ptr;
        int n_jarat = *jaratok_szama_ptr;
        lejartFoglalasokEllenorzese(jaratok, n_jarat);
        flottaSzervizAllapotFrissites(flotta);

        printf("\n============================ ADMINISZTRATORI MENU (OCC) ============================\n");
        printf("  1. Beveteli statisztika, EU 261 karteritesek es Kumulalt Repulesi Naplo (FDR)\n");
        printf("  2. Ules-hoterkep megtekintese\n");
        printf("  3. Veletlenszeru idojaras / muszaki hiba szimulacio\n");
        printf("  4. Undo / Visszavonasi naplo megtekintese\n");
        printf("  5. Cargo Loadmaster (X_CG) + Keresztiranyu Auto-Trim (Y_CG)\n");
        printf("  6. Jaratinditas (Repulesi Szimulator)\n");
        printf("  7. Uj jarat dinamikus hozzaadasa (realloc)\n");
        printf("  8. Kapuzaras, No-Show es Overbooking / EU 261 rendezes\n");
        printf("  9. Utaslista ABC sorrendben (qsort)\n");
        printf(" 10. Gyors teszt-utasgenerator (40 utas + poggyasz)\n");
        printf(" 11. Automata stresszteszt (Feltoltes + Optimalizalas + Repules)\n");
        printf(" 12. Monte Carlo overbooking-optimalizalas (2000 szimulacio)\n");
        printf(" 13. Prioritasos beszallasi sor (Boarding Queue - qsort)\n");
        printf(" 14. Determinisztikus seed / Regresszios mod (srand + stresszteszt)\n");
        printf(" 15. Kozponti OCC esemenynaplo (Szures + Fajlba exportalas)\n");
        printf(" 16. Reszletes FDR, Kesesi okok es Flotta-kihasznaltsag (+ CSV export)\n");
        printf(" 17. Vissza a fomenube\n");
        printf("====================================================================================\n");

        int val = beolvasInt("Valasztas (1-17): ", 1, 17);
        if (val == 17) break;

        if (val == 1)
        {
            printf("\n--- PENZUGYI OSSZESITO ---\n");
            for (int k = 0; k < n_jarat; k++)
            {
                int foglalt_db = 0, bevetel = 0;
                for (int r = 0; r < SOROK; r++)
                {
                    for (int c = 0; c < OSZLOPOK; c++)
                    {
                        if (jaratok[k].ulesek[r][c].foglalt)
                        {
                            foglalt_db++;
                            if (jaratok[k].ulesek[r][c].fiz_allapot == KIFIZETVE)
                                bevetel += jaratok[k].ulesek[r][c].fizetett_ar;
                        }
                    }
                }
                int netto = bevetel + jaratok[k].lemondasi_dij_bevetel - jaratok[k].karteritesi_alap;
                printf(" %-7s | %2d/40 | OB: %d/%d | Jegy: %8d Ft | Lem.dij: +%6d Ft | Vissza: %7d Ft | EU261: -%7d Ft | Netto: %8d Ft\n",
                       jaratok[k].jaratszam, foglalt_db, jaratok[k].varolista.db, jaratok[k].max_overbooking,
                       bevetel, jaratok[k].lemondasi_dij_bevetel, jaratok[k].visszateritett_osszeg,
                       jaratok[k].karteritesi_alap, netto);
            }

            printf("\n======================= KUMULALT REPULESI NAPLO ES STATISZTIKA (FDR) =======================\n");
            printf("Jarat   | Utak | Ossz Tav (km) | Ossz Kerozin (kg) | Atl.Keses | MaxKeses | Atl.Kihaszn. | Hibak | Torolve\n");
            printf("--------+------+---------------+-------------------+-----------+----------+--------------+-------+--------\n");
            for (int k = 0; k < n_jarat; k++)
            {
                RepulesiNaplo *n = &jaratok[k].naplo;
                float atl_keses = (n->kesesek_esetszama > 0) ? (n->ossz_keses_perc / (float)n->kesesek_esetszama) : 0.0f;
                int akt_foglalt = (SOROK * OSZLOPOK) - szabadHelyekSzama(&jaratok[k]);
                float akt_kihaszn = (akt_foglalt / (float)(SOROK * OSZLOPOK)) * 100.0f;
                float atl_kihaszn = (n->teljesitett_utak_db > 0) ? (n->osszegzett_kihasznaltsag / n->teljesitett_utak_db) : akt_kihaszn;

                printf("%-7s | %2d db | %10.1f km | %14.1f kg | %6.1f min | %5d min | %10.1f %% | %2d db | %4d db\n",
                       jaratok[k].jaratszam, n->teljesitett_utak_db, n->ossz_megtett_km, n->ossz_uzemanyag_kg,
                       atl_keses, n->max_keses_perc, atl_kihaszn,
                       n->meghibasodasok_szama, n->lemondott_jaratok_szama);
            }
            printf("============================================================================================\n");

            if (beolvasInt("Visszaallitsuk a LESZALLT/ELMARADT jaratokat TERVEZETT allapotba? (1=Igen, 0=Nem): ", 0, 1) == 1)
            {
                time_t alap_ido = szimMost() + 10800;
                for (int k = 0; k < n_jarat; k++)
                {
                    if (jaratok[k].allapot == LESZALLT || jaratok[k].allapot == ELMARADT)
                    {
                        jaratForduloVisszaallitas(&jaratok[k], flotta, alap_ido + (time_t)k * 1800);
                    }
                }
                printf("[OK] Jaratok eredeti utvonallal es alapfogyasztassal visszaallitva (FDR naplo megorizve).\n");
            }
        }
        else if (val == 2)
        {
            int idx = beolvasInt("Melyik jarat hoterkepe?: ", 1, n_jarat) - 1;
            hoterkepMegjelenites(&jaratok[idx]);
        }
        else if (val == 3)
        {
            int mod = beolvasInt("Mod (1 = Veletlen esemeny, 2 = Kezi keses + Domino, 3 = Szel beallitasa): ", 1, 3);
            if (mod == 2)
            {
                int idx = beolvasInt("Melyik jarat kesik?: ", 1, n_jarat) - 1;
                if (jaratok[idx].allapot == LESZALLT || jaratok[idx].allapot == ELMARADT || jaratok[idx].allapot == LEVEGOBEN)
                {
                    printf("[!] Ez a jarat mar [%s] allapotban van!\n", allapotSzoveg(jaratok[idx].allapot));
                    continue;
                }
                int keses = beolvasInt("Keses merteke (15 - 300 min): ", 15, 300);
                alkalmazKesesEsDomino(jaratok, n_jarat, idx, keses, KESES_OK_OPERATIV);
                continue;
            }
            if (mod == 3)
            {
                int idx = beolvasInt("Melyik jarat szelet modositjuk?: ", 1, n_jarat) - 1;
                if (jaratok[idx].allapot == LESZALLT || jaratok[idx].allapot == ELMARADT || jaratok[idx].allapot == LEVEGOBEN)
                {
                    printf("[!] Ez a jarat mar [%s] allapotban van!\n", allapotSzoveg(jaratok[idx].allapot));
                    continue;
                }
                float uj_szel = beolvasFloat("Uj szel komponens (km/h, -180 szembeszel .. +180 hatszel): ", -MAX_SZEL_KMH, MAX_SZEL_KMH);
                beallitJaratSzel(jaratok, n_jarat, idx, uj_szel);
                continue;
            }

            int aktiv_db = 0;
            for (int k = 0; k < n_jarat; k++)
            {
                if (jaratok[k].allapot == TERVEZETT ||
                        jaratok[k].allapot == BESZALLAS ||
                        jaratok[k].allapot == KESIK)
                {
                    aktiv_db++;
                }
            }

            if (aktiv_db == 0)
            {
                printf("[INFO] Nincs aktiv (felszallas elotti) jarat az esemenyszimulaciohoz!\n");
                continue;
            }

            int sorsolt = veletlen_szam(0, aktiv_db - 1);
            int j_idx = -1;
            for (int k = 0; k < n_jarat; k++)
            {
                if (jaratok[k].allapot == TERVEZETT ||
                        jaratok[k].allapot == BESZALLAS ||
                        jaratok[k].allapot == KESIK)
                {
                    if (sorsolt == 0)
                    {
                        j_idx = k;
                        break;
                    }
                    sorsolt--;
                }
            }

            int esemeny = veletlen_szam(1, 2);
            if (esemeny == 1)
            {
                int nov = veletlen_szam(8, 15);
                int keses = veletlen_szam(15, 90);
                jaratok[j_idx].fogyasztas_kg_km *= (1.0f + nov / 100.0f);
                printf("[ESEMENY] Vihar/turbulencia a(z) %s jaraton! (+%d%% fogyasztas)\n",
                       jaratok[j_idx].jaratszam, nov);
                fdrEsemenyRogzit(&jaratok[j_idx], "IDOJARAS", "Vihar/turbulencia (+%d%% fogyasztas)", nov);
                alkalmazKesesEsDomino(jaratok, n_jarat, j_idx, keses, KESES_OK_IDOJARAS);
            }
            else
            {
                jaratok[j_idx].allapot = ELMARADT;
                jaratok[j_idx].naplo.lemondott_jaratok_szama++;
                jaratok[j_idx].naplo.meghibasodasok_szama++;
                int g_i = jaratok[j_idx].gep_idx;
                HibaTipus h = (g_i >= 0 && g_i < FLOTTA_MERET)
                              ? sorsolHibaTipusAllapotAlapjan(&flotta[g_i])
                              : (HibaTipus)veletlen_szam(1, 4);
                if (g_i >= 0 && g_i < FLOTTA_MERET)
                {
                    flotta[g_i].stat.meghibasodasok_db++;
                    if (flotta[g_i].uzemkepes) flotta[g_i].stat.aog_esemenyek_db++;
                    flotta[g_i].uzemkepes = 0;
                    flotta[g_i].aktiv_hiba = h;
                    int alk_idx = (int)h - 1;
                    if (alk_idx >= 0 && alk_idx < ALKATRESZ_DB)
                    {
                        flotta[g_i].alkatreszek.allapot_szaz[alk_idx] -= 15.0f;
                        if (flotta[g_i].alkatreszek.allapot_szaz[alk_idx] < 0.0f)
                            flotta[g_i].alkatreszek.allapot_szaz[alk_idx] = 0.0f;
                    }
                    frissitGepHibaesely(&flotta[g_i]);
                }
                printf("[ESEMENY] Muszaki hiba (%s) miatt a(z) %s jarat (%s) ELMARADT! Gep AOG szervizben.\n",
                       hibaSzoveg(h), jaratok[j_idx].jaratszam, jaratok[j_idx].lajstromjel);
                occNaploRogzit(OCC_HIBA, OCC_CRIT, jaratok[j_idx].lajstromjel,
                               "Foldi muszaki hiba (%s): %s ELMARADT -> AOG",
                               hibaSzoveg(h), jaratok[j_idx].jaratszam);
                fdrEsemenyRogzit(&jaratok[j_idx], "TOROLVE",
                                 "Foldi muszaki hiba (%s) -> ELMARADT (%s AOG)",
                                 hibaSzoveg(h), jaratok[j_idx].lajstromjel);
            }
        }
        else if (val == 4)
        {
            undoNaploKiir(verem);
        }
        else if (val == 5)
        {
            int idx = beolvasInt("Melyik jaratot optimalizaljuk?: ", 1, n_jarat) - 1;
            rakterOptimalizalas(&jaratok[idx]);
            automatikusKiegyensulyozas(&jaratok[idx]);
        }
        else if (val == 6)
        {
            int idx = beolvasInt("Melyik jaratot inditsuk?: ", 1, n_jarat) - 1;
            repulesSzimulator(&jaratok[idx], jaratok, n_jarat, flotta, roster, roster_db);
        }
        else if (val == 7)
        {
            ujJaratHozzaadasa(jaratok_ptr, jaratok_szama_ptr, flotta);
        }
        else if (val == 8)
        {
            int idx = beolvasInt("Melyik jarat kapuzarasat intezzuk?: ", 1, n_jarat) - 1;
            noShowKezeles(&jaratok[idx]);
        }
        else if (val == 9)
        {
            int idx = beolvasInt("Melyik jarat utaslistajat keri?: ", 1, n_jarat) - 1;
            utaslistaRendezve(&jaratok[idx]);
        }
        else if (val == 10)
        {
            int idx = beolvasInt("Melyik jaratra generaljunk tesztutasokat?: ", 1, n_jarat) - 1;
            gyorsUtasFeltoltes(&jaratok[idx]);
        }
        else if (val == 11)
        {
            int idx = beolvasInt("Melyik jaraton fusson a stresszteszt?: ", 1, n_jarat) - 1;
            automataStresszTeszt(&jaratok[idx], jaratok, n_jarat, flotta, roster, roster_db);
        }
        else if (val == 12)
        {
            int idx = beolvasInt("Melyik jaratra fusson a Monte Carlo optimalizalas?: ", 1, n_jarat) - 1;
            monteCarloOverbookingOptimalizalas(&jaratok[idx]);
        }
        else if (val == 13)
        {
            int idx = beolvasInt("Melyik jarat beszallasi sorat inditsuk?: ", 1, n_jarat) - 1;
            prioritasosBeszallas(&jaratok[idx]);
        }
        else if (val == 14)
        {
            regressziosModMenu();
        }
        else if (val == 15)
        {
            occNaploMenu();
        }
        else if (val == 16)
        {
            fdrStatisztikaMenu(jaratok, n_jarat, flotta);
        }
    }
}

/* ==================== FOPROGRAM ==================== */

int main(int argc, char *argv[])
{
    unsigned int kezdo_seed = (unsigned int)time(NULL);
    if (argc >= 3 && strcmp(argv[1], "--seed") == 0)
    {
        kezdo_seed = (unsigned int)strtoul(argv[2], NULL, 10);
        printf("[CLI] Determinisztikus inditas aktiv: srand(%u)\n", kezdo_seed);
    }
    srand(kezdo_seed);
    int jaratok_szama = 5;
    static UndoStack undo_verem = { NULL, -1, 0 };
    static Jarat *jaratok = NULL;

    jaratok = (Jarat *)malloc((size_t)jaratok_szama * sizeof(Jarat));
    if (jaratok == NULL)
    {
        printf("[HIBA] Sikertelen kezdeti memoriafoglalas!\n");
        return 1;
    }

    regisztralKilepesiTisztitast(&jaratok, &undo_verem);

    Repulogep flotta[FLOTTA_MERET];
    flottaInicializalasa(flotta);
    CrewMember roster[MAX_ROSTER_MERET];
    int roster_db = 0;
    rosterInicializalasa(roster, &roster_db);
    jaratokInicializalasa(jaratok, jaratok_szama, flotta);

    while (1)
    {
        lejartFoglalasokEllenorzese(jaratok, jaratok_szama);
        flottaSzervizAllapotFrissites(flotta);
        time_t akt_most = szimMost();
        struct tm *akt_tm = localtime(&akt_most);
        printf("\n [%s ORA: %04d-%02d-%02d %02d:%02d:%02d]",
               szimOraAktivE() ? "SZIM" : "VALOS",
               akt_tm->tm_year + 1900, akt_tm->tm_mon + 1, akt_tm->tm_mday,
               akt_tm->tm_hour, akt_tm->tm_min, akt_tm->tm_sec);
       printf("\n======================================= REPTERI INDULASI TABLA (V7 - OCC & MRO) =======================================\n");
        printf("No | Jarat   | Celallomas      | Lajstrom | Tipus            | Indul | Szel      | GS       | Alap ar  | Szabad | Statusz\n");
        printf("---+---------+-----------------+----------+------------------+-------+-----------+----------+----------+--------+-----------\n");
        for (int i = 0; i < jaratok_szama; i++)
        {
            struct tm *ido_info = localtime(&jaratok[i].indulasi_ido);
            printf("%2d | %-7s | %-15s | %-8s | %-16s | %02d:%02d | %+4.0f km/h | %3.0f km/h | %5d Ft | %2d/40  | [%s]\n",
                   i + 1,
                   jaratok[i].jaratszam,
                   jaratok[i].celallomas,
                   jaratok[i].lajstromjel,
                   jaratok[i].gep_tipus,
                   ido_info->tm_hour,
                   ido_info->tm_min,
                   jaratok[i].szel_kmh,
                   szelGroundSpeedKmh(jaratok[i].szel_kmh),
                   jaratok[i].alap_ar,
                   szabadHelyekSzama(&jaratok[i]),
                   allapotSzoveg(jaratok[i].allapot));
        }
        printf("---------------------------------------------------------------------------------------------------\n");
        printf(" MUVELETEK:\n");
        printf("   [1] Ulesterkep es Fizikai Telemetria (Weight & Balance)\n");
        printf("   [2] Egyeni jegyfoglalas\n");
        printf("   [3] Csoportos jegyfoglalas\n");
        printf("   [4] Overbooking / Standby varolista\n");
        printf("   [5] Jaratok rendezese es szurese (qsort)\n");
        printf("   [6] Foglalasi kod ellenorzese (Checksum + Kereses)\n");
        printf("   [7] Foglalas lemondasa\n");
        printf("   [8] Ulescsere / Athelyezes\n");
        printf("   [9] Repulogep specifikacio es rakter-adatok\n");
        printf("   [F] Flottakezelo & MRO Hangar (100 oras ciklus / Gepcsere)\n");
        printf("   [C] Crew Roster & FTL Legality (Szemelyzet / FDP / Pihenoido)\n");
        printf("   [P] Utaskezelesi rendszer / DCS (Check-in, Beszallokartya, Poggyaszcimke, SSR, Atfoglalas)\n");
        printf("   [U] Utolso muvelet visszavonasa (Undo)\n");
        printf("   [T] Szimulacios ora (+15 min / +1 h / Kovetkezo esemeny)\n");
        printf("   [G] Dodge Minijatek\n");
        printf("   [A] Adminisztratori OCC Menu (Loadmaster, No-Show, Szimulator, FDR, Teszt)\n");
        printf("   [X] Kilepes\n");
        printf("---------------------------------------------------------------------------------------------------\n");

        char bevitel[16];
        beolvasString("Valasszon opciot: ", bevitel, (int)sizeof(bevitel));
        char valasztas = (char)toupper((unsigned char)bevitel[0]);

        if (valasztas == 'X')
        {
            printf("Kilepes... Koszonjuk, hogy a Legitarsasagi OCC rendszert hasznalta!\n");
            break;
        }
        else if (valasztas == 'F')
        {
            flottaKezeloMenu(flotta, jaratok, jaratok_szama);
        }
        else if (valasztas == 'C')
        {
            crewKezeloMenu(roster, roster_db, jaratok, jaratok_szama);
        }
        else if (valasztas == 'P')
        {
            utaskezelesiMenu(&jaratok, &jaratok_szama, flotta);
        }
        else if (valasztas == 'U')
        {
            undoVegrehajtas(&undo_verem, jaratok, jaratok_szama);
        }
        else if (valasztas == 'T')
        {
            szimOraMenu(jaratok, jaratok_szama, flotta);
        }
        else if (valasztas == 'G')
        {
            dodgeMinijatek();
        }
        else if (valasztas == 'A')
        {
            adminMenu(&jaratok, &jaratok_szama, &undo_verem, flotta, roster, roster_db);
        }
        else if (valasztas == '5')
        {
            jaratokRendezeseEsSzurese(jaratok, jaratok_szama);
        }
        else if (valasztas == '6')
        {
            foglalasiKodEllenorzes(jaratok, jaratok_szama);
        }
        else if (valasztas >= '1' && valasztas <= '9')
        {
            int j_idx = beolvasInt("Adja meg a jarat sorszamat: ", 1, jaratok_szama) - 1;
            if (valasztas == '1')      terkepKirajzolasa(&jaratok[j_idx]);
            else if (valasztas == '2') jegyFoglalas(&jaratok[j_idx], j_idx, &undo_verem);
            else if (valasztas == '3') csoportosFoglalas(&jaratok[j_idx], j_idx, &undo_verem);
            else if (valasztas == '4') varolistaHozzaad(&jaratok[j_idx]);
            else if (valasztas == '7') foglalasLemondas(&jaratok[j_idx], j_idx, &undo_verem);
            else if (valasztas == '8') ulesCsere(&jaratok[j_idx], j_idx, &undo_verem);
            else if (valasztas == '9') gepSpecifikacioMegtekintese(&jaratok[j_idx], flotta);
        }
        else
        {
            printf("[!] Ismeretlen menupont!\n");
        }
    }
    felszabaditRendszerMemoria();
    return 0;
}
