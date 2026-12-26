/* See port_handheld.h. The bands are written on the Android UI thread and read
 * on the game thread, hence the mutex: a half-updated set would put one frame
 * of the game under the panel. */
#include "port_handheld.h"

#include <pthread.h>

#include "port_debug_menu.h"
#include "port_ppu.h"
#include "rando/rando_file_menu.h"

extern bool Port_SoftSlots_ConfigIsOpen(void);
extern bool Port_ImGui_QuitModalOpen(void);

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

void Port_Handheld_NoteGameFrame(void) {
    __atomic_store_n(&sGameFrameSeen, 1, __ATOMIC_RELAXED);
}

bool Port_Handheld_PanelWanted(void) {
    return __atomic_load_n(&sGameFrameSeen, __ATOMIC_RELAXED) && !Port_DebugMenu_IsOpen() &&
           !Port_SoftSlots_ConfigIsOpen() && !Port_InGameSettingsModalIsOpen() && !Port_RandoFileMenu_IsOpen() &&
           !Port_ImGui_QuitModalOpen();
}
