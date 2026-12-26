#pragma once
/* Writing the in-game save file from the second-screen panel (port_quicksave.c). */
#ifdef __cplusplus
extern "C" {
#endif
enum {
    PORT_FILE_SAVE_IDLE,
    PORT_FILE_SAVE_REQUESTED,
    PORT_FILE_SAVE_WAITING, /* the game can't save this instant; trying for a second */
    PORT_FILE_SAVE_DONE,
    PORT_FILE_SAVE_NOT_NOW, /* cutscene, dialogue, pause menu... */
    PORT_FILE_SAVE_FAILED,
};
void Port_QuickSave_RequestFileSave(void); /* any thread */
int Port_QuickSave_FileSaveState(void);    /* any thread */
#ifdef __cplusplus
}
#endif
