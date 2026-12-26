#pragma once

/* One-screen phones: the port's "always dual-screen" portrait layout.
 *
 * The Android shell (TMCActivity) splits the display into three bands and
 * reports them here in window pixels: the game on top, the second-screen
 * panel in the middle (an ordinary SecondScreenView over the SDL surface),
 * and the touch controls at the bottom. With no split active every query says
 * so and the port lays itself out exactly as on a two-screen handheld. */

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/* All zero turns the split off. */
void Port_Handheld_SetSplit(int gameTop, int gameH, int controlsTop, int controlsH);

bool Port_Handheld_IsSplit(void);

/* Band the game picture must fit in. False (outputs untouched) when unsplit. */
bool Port_Handheld_GetGameBand(int* top, int* height);
/* Band the touch controls own. False (outputs untouched) when unsplit. */
bool Port_Handheld_GetControlsBand(int* top, int* height);

/* Enlarged picture. The band can be taller than a full-width 3:2 frame; during
 * play the frame grows to fill it, cropping the sides and leaning towards Link.
 * Anything that uses the whole canvas (text, menus, scenes) eases back out.
 * Tick runs once per present; FitFrame adjusts a frame already fitted. */
void Port_Handheld_TickPicture(void);
void Port_Handheld_FitFrame(int* x, int* y, int* w, int* h);

/* The panel sits above the SDL surface, so it has to step aside for anything
 * drawn full-window there: the ROM picker, extraction, the port menu. */
void Port_Handheld_NoteGameFrame(void);
bool Port_Handheld_PanelWanted(void);

#ifdef __cplusplus
}
#endif
