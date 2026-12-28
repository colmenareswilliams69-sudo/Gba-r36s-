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
