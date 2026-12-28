/* eX-dR1VE - portable libretro host. See README.txt and Licenses. */
#define SDL_MAIN_HANDLED
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <commdlg.h>
#include <direct.h>
#include <shellapi.h>
#include <shlobj.h>
#include <shobjidl.h>
#else
#include <signal.h>
#include <sys/stat.h>
#include <unistd.h>
#endif
#include "SDL.h"
#include <math.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#ifdef _WIN32
#include "SDL_syswm.h"
#endif
#include "SDL_opengl.h"
#include "libretro.h"
#define COUNT(a) (int)(sizeof(a) / sizeof((a)[0]))
#define copystr(buf, s) SDL_strlcpy(buf, s, sizeof(buf))
#define PATHLEN 4096
static char root[PATHLEN], bios[PATHLEN + 12], saves[PATHLEN + 12], game[PATHLEN], sram[PATHLEN];
static SDL_Window *window;
static FILE *logfile;
static bool quit, playing, paused, testing, shutdownCore, fullscreen;
static bool accuracy;
static int menu = 1, systemId, preferred, crt = 1, lines = 80, split = 80, glow = 43, buttons = 6;
static const char *names[] = {"Genesis Plus GX", "Beetle Saturn", "Yabause"};
static const char *crtNames[] = {"Sony PVM", "Arcade", "Home TV", "Studio"};
static int crtStyle;
static bool padNotice;
static char notice[260];
static Uint64 expires;
static void say(const char *fmt, ...) {
    va_list ap;
    padNotice = false;
    va_start(ap, fmt);
    vsnprintf(notice, sizeof notice, fmt, ap);
    va_end(ap);
    expires = SDL_GetTicks64() + 4200;
    if (logfile)
        fprintf(logfile, "%s\n", notice);
}
static void logcb(enum retro_log_level l, const char *fmt, ...) {
    if (!logfile || l == RETRO_LOG_DEBUG)
        return;
    va_list ap;
    padNotice = false;
    va_start(ap, fmt);
    vfprintf(logfile, fmt, ap);
    va_end(ap);
}
static bool exists(const char *s) {
    SDL_RWops *f = SDL_RWFromFile(s, "rb");
    if (!f)
        return false;
    SDL_RWclose(f);
    return true;
}
static void mkdirLocal(const char *s) {
#ifdef _WIN32
    _mkdir(s);
#else
    mkdir(s, 0755);
#endif
}
static const char *base(const char *s) {
    const char *r = s;
    for (; *s; s++)
        if (*s == '/' || *s == '\\')
            r = s + 1;
    return r;
}
static void settings(bool write) {
    int a[8] = {crt, lines, split, glow, preferred, buttons, 0, 0};
    FILE *f = fopen("Display.cfg", write ? "w" : "r");
    if (!f)
        return;
    if (write)
        fprintf(f, "%d %d %d %d %d %d %d %d\n", crt, lines, split, glow, preferred, buttons, accuracy, crtStyle);
    else if (fscanf(f, "%d %d %d %d %d %d %d %d", a, a + 1, a + 2, a + 3, a + 4, a + 5, a + 6, a + 7) >= 6) {
        crt = !!a[0];
        lines = SDL_clamp(a[1], 0, 100);
        split = SDL_clamp(a[2], 0, 100);
        glow = SDL_clamp(a[3], 0, 100);
        preferred = SDL_clamp(a[4], 0, 2);
        buttons = a[5] == 3 ? 3 : 6;
        accuracy = a[6] == 1;
        crtStyle = (unsigned)a[7] < COUNT(crtNames) ? a[7] : 0;
    }
    fclose(f);
}
#include "controls.h"
#include "core.h"
#include "states.h"
#include "capture.h"
#include "render.h"
#include "ui.h"
#include "loop.h"
