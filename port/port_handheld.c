/* See port_handheld.h. The bands are written on the Android UI thread and read
 * on the game thread, hence the mutex: a half-updated set would put one frame
 * of the game under the panel. */
#include "port_handheld.h"

#include <math.h>
#include <pthread.h>
#include <SDL3/SDL_timer.h>

#include "port_debug_menu.h"
#include "port_ppu.h"
#include "port_runtime_config.h"
#include "rando/rando_file_menu.h"

extern bool Port_SoftSlots_ConfigIsOpen(void);
extern bool Port_ImGui_QuitModalOpen(void);
extern bool Port_PlayViewCrop(float* lean); /* port_linked_stubs.c */

static pthread_mutex_t sLock = PTHREAD_MUTEX_INITIALIZER;
static int sGameTop, sGameH, sControlsTop, sControlsH;
static int sGameFrameSeen;

void Port_Handheld_SetSplit(int gameTop, int gameH, int controlsTop, int controlsH) {
    pthread_mutex_lock(&sLock);
    sGameTop = gameTop;
    sGameH = gameH;
    sControlsTop = controlsTop;
    sControlsH = controlsH;
    pthread_mutex_unlock(&sLock);
}

static bool ReadBand(const int* srcTop, const int* srcH, int* top, int* height) {
    pthread_mutex_lock(&sLock);
    const int t = *srcTop, h = *srcH;
    pthread_mutex_unlock(&sLock);
    if (h <= 0) {
        return false;
    }
    *top = t;
    *height = h;
    return true;
}

bool Port_Handheld_IsSplit(void) {
    int top, height;
    return ReadBand(&sGameTop, &sGameH, &top, &height);
}

bool Port_Handheld_GetGameBand(int* top, int* height) {
    return ReadBand(&sGameTop, &sGameH, top, height);
}

bool Port_Handheld_GetControlsBand(int* top, int* height) {
    return ReadBand(&sControlsTop, &sControlsH, top, height);
}

/* Render thread only. Growing waits a moment so back-to-back text boxes do not
 * pump the picture; shrinking starts at once, the text needs the room. */
#define GROW_WAIT_MS 500
#define EASE_MS 220.0f
#define HOLD_MS 60 /* room loads blank the layers for a frame or two */
static float sGrow, sLean;

void Port_Handheld_TickPicture(void) {
    static Uint64 last, since, wanted;
    const Uint64 now = SDL_GetTicks();
    const float dt = last ? (float)(now - last) : 0.0f;
    float lean = 0.0f;
    last = now;
    if (!Port_Handheld_IsSplit() || !Port_Config_BigPictureActive()) {
        sGrow = 0.0f;
        since = now;
        return;
    }
    if (Port_PlayViewCrop(&lean)) {
        wanted = now;
        sLean = sGrow > 0.0f ? sLean + (lean - sLean) * fminf(1.0f, dt / 120.0f) : lean;
        if (now - since >= GROW_WAIT_MS) {
            sGrow = fminf(1.0f, sGrow + dt / EASE_MS);
        }
    } else if (now - wanted >= HOLD_MS) {
        since = now;
        sGrow = fmaxf(0.0f, sGrow - dt / EASE_MS);
    }
}

void Port_Handheld_FitFrame(int* x, int* y, int* w, int* h) {
    int top, height;
    if (sGrow <= 0.0f || !Port_Handheld_GetGameBand(&top, &height) || *h <= 0 || height <= *h) {
        return;
    }
    const float ease = sGrow * sGrow * (3.0f - 2.0f * sGrow);
    const int newH = *h + (int)lroundf((float)(height - *h) * ease);
    const int newW = (int)lroundf((float)*w * (float)newH / (float)*h);
    *x -= (int)lroundf((float)(newW - *w) * 0.5f * (1.0f + sLean));
    *y -= (newH - *h) / 2;
    *w = newW;
    *h = newH;
}

void Port_Handheld_NoteGameFrame(void) {
    __atomic_store_n(&sGameFrameSeen, 1, __ATOMIC_RELAXED);
}

bool Port_Handheld_PanelWanted(void) {
    return __atomic_load_n(&sGameFrameSeen, __ATOMIC_RELAXED) && !Port_DebugMenu_IsOpen() &&
           !Port_SoftSlots_ConfigIsOpen() && !Port_InGameSettingsModalIsOpen() && !Port_RandoFileMenu_IsOpen() &&
           !Port_ImGui_QuitModalOpen();
}
