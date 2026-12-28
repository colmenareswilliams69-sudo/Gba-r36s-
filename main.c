#include <SDL2/SDL.h>
#include <mgba/core/core.h>
#include <mgba/core/cheats.h>
#include <mgba/gba/core.h>
#include <mgba/gba/interface.h>
#include <mgba-util/vfs.h>
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define PANTALLA_W 640
#define PANTALLA_H 480
#define GBA_W 240
#define GBA_H 160
#define MAX_JUEGOS 512
#define MAX_TRUCOS 64

static char juegos[MAX_JUEGOS][256];
static int num_juegos = 0;

static int es_gba(const char *n) {
    size_t l = strlen(n);
    return l > 4 && (strcasecmp(n + l - 4, ".gba") == 0);
}

static int comparar(const void *a, const void *b) {
    return strcasecmp((const char *)a, (const char *)b);
}

static void leer_juegos(void) {
    DIR *d = opendir("roms");
    struct dirent *e;
    num_juegos = 0;
    if (!d) return;
    while ((e = readdir(d)) && num_juegos < MAX_JUEGOS) {
        if (es_gba(e->d_name)) {
            strncpy(juegos[num_juegos], e->d_name, 255);
            juegos[num_juegos][255] = 0;
            num_juegos++;
        }
    }
    closedir(d);
    qsort(juegos, num_juegos, 256, comparar);
}
/* Letras simples de 5x7 en mapa de bits, solo mayúsculas, números y signos */
static const unsigned char FUENTE[96][5] = {
{0,0,0,0,0},{0,0,95,0,0},{0,7,0,7,0},{20,127,20,127,20},{36,42,127,42,18},{35,19,8,100,98},{54,73,85,34,80},{0,5,3,0,0},
{0,28,34,65,0},{0,65,34,28,0},{20,8,62,8,20},{8,8,62,8,8},{0,80,48,0,0},{8,8,8,8,8},{0,96,96,0,0},{32,16,8,4,2},
{62,81,73,69,62},{0,66,127,64,0},{66,97,81,73,70},{33,65,69,75,49},{24,20,18,127,16},{39,69,69,69,57},{60,74,73,73,48},{1,113,9,5,3},
{54,73,73,73,54},{6,73,73,41,30},{0,54,54,0,0},{0,86,54,0,0},{8,20,34,65,0},{20,20,20,20,20},{0,65,34,20,8},{2,1,81,9,6},
{50,73,121,65,62},{126,17,17,17,126},{127,73,73,73,54},{62,65,65,65,34},{127,65,65,34,28},{127,73,73,73,65},{127,9,9,9,1},{62,65,73,73,122},
{127,8,8,8,127},{0,65,127,65,0},{32,64,65,63,1},{127,8,20,34,65},{127,64,64,64,64},{127,2,12,2,127},{127,4,8,16,127},{62,65,65,65,62},
{127,9,9,9,6},{62,65,81,33,94},{127,9,25,41,70},{70,73,73,73,49},{1,1,127,1,1},{63,64,64,64,63},{31,32,64,32,31},{63,64,56,64,63},
{99,20,8,20,99},{7,8,112,8,7},{97,81,73,69,67},{0,127,65,65,0},{2,4,8,16,32},{0,65,65,127,0},{4,2,1,2,4},{64,64,64,64,64},
{0,1,2,4,0},{32,84,84,84,120},{127,72,68,68,56},{56,68,68,68,32},{56,68,68,72,127},{56,84,84,84,24},{8,126,9,1,2},{12,82,82,82,62},
{127,8,4,4,120},{0,68,125,64,0},{32,64,68,61,0},{127,16,40,68,0},{0,65,127,64,0},{124,4,24,4,120},{124,8,4,4,120},{56,68,68,68,56},
{124,20,20,20,8},{8,20,20,24,124},{124,8,4,4,8},{72,84,84,84,32},{4,63,68,64,32},{60,64,64,32,124},{28,32,64,32,28},{60,64,48,64,60},
{68,40,16,40,68},{12,80,80,80,60},{68,100,84,76,68},{0,8,54,65,0},{0,0,127,0,0},{0,65,54,8,0},{8,8,42,28,8},{8,28,42,8,8}
};

static SDL_Renderer *rend;
static SDL_Texture *tex_juego;

static void texto(int x, int y, const char *s, int esc, Uint8 r, Uint8 g, Uint8 b) {
    SDL_SetRenderDrawColor(rend, r, g, b, 255);
    for (; *s; s++) {
        int c = (unsigned char)*s - 32;
        if (c < 0 || c > 95) c = 0;
        for (int col = 0; col < 5; col++) {
            for (int fila = 0; fila < 7; fila++) {
                if (FUENTE[c][col] & (1 << fila)) {
                    SDL_Rect p = { x + col * esc, y + fila * esc, esc, esc };
                    SDL_RenderFillRect(rend, &p);
                }
            }
        }
        x += 6 * esc;
    }
}

static void fondo(Uint8 r, Uint8 g, Uint8 b) {
    SDL_SetRenderDrawColor(rend, r, g, b, 255);
    SDL_RenderClear(rend);
}

/* Botones: se leen del mando de la consola */
static SDL_GameController *mando = NULL;

static int boton(SDL_GameControllerButton b) {
    return mando ? SDL_GameControllerGetButton(mando, b) : 0;
}/* ---------- Trucos ---------- */
static char nombres_trucos[MAX_TRUCOS][64];
static char codigos_trucos[MAX_TRUCOS][128];
static int activo_truco[MAX_TRUCOS];
static int num_trucos = 0;

static void leer_trucos(const char *rom) {
    char ruta[300];
    char base[256];
    strncpy(base, rom, 255); base[255] = 0;
    char *p = strrchr(base, '.');
    if (p) *p = 0;
    snprintf(ruta, sizeof(ruta), "cheats/%s.cht", base);
    num_trucos = 0;
    FILE *f = fopen(ruta, "r");
    if (!f) return;
    char linea[256];
    while (fgets(linea, sizeof(linea), f) && num_trucos < MAX_TRUCOS) {
        linea[strcspn(linea, "\r\n")] = 0;
        char *sep = strchr(linea, '=');
        if (!sep) continue;
        *sep = 0;
        strncpy(nombres_trucos[num_trucos], linea, 63);
        nombres_trucos[num_trucos][63] = 0;
        strncpy(codigos_trucos[num_trucos], sep + 1, 127);
        codigos_trucos[num_trucos][127] = 0;
        activo_truco[num_trucos] = 0;
        num_trucos++;
    }
    fclose(f);
}

static void aplicar_trucos(struct mCore *core) {
    struct mCheatDevice *dev = core->cheatDevice(core);
    if (!dev) return;
    mCheatDeviceClear(dev);
    for (int i = 0; i < num_trucos; i++) {
        if (!activo_truco[i]) continue;
        struct mCheatSet *set = dev->createSet(dev, nombres_trucos[i]);
        char copia[128];
        strncpy(copia, codigos_trucos[i], 127); copia[127] = 0;
        char *tok = strtok(copia, " +");
        while (tok) {
            mCheatAddLine(set, tok, 0);
            tok = strtok(NULL, " +");
        }
        set->enabled = true;
        mCheatAddSet(dev, set);
    }
}
