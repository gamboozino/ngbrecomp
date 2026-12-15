/*
 * ingame_menu.h -- internal interface for src/ingame_menu.c.
 */
#ifndef NGB_INGAME_MENU_H
#define NGB_INGAME_MENU_H

#include "settings_def.h"

#ifdef __cplusplus
extern "C" {
#define NGB_NORETURN [[noreturn]]
#else
#define NGB_NORETURN _Noreturn
#endif

/* Settings access and actions (which: NGB_SET_* from settings_def.h) */
int ngb_pc_setting(int which);
void ngb_pc_set_setting(int which, int value);
int ngb_pc_setting_default(int which);
void ngb_cheats_lock(void);
int ngb_cheats_unlocked(void);
void ngb_text_language_chosen(int japanese);

/* Menu lifecycle and display helpers */
void ngb_menu_open(void);
void ngb_aspect_follow_window(void);
int ngb_positional_step(int v, int step);
int ngb_glow_step(int v, int step);

/* Pause tab input and pad handoff */
void ngb_tab_game_frame(void);
int ngb_pause_tab_lr(void);
int ngb_pause_tab_repeat(void);
int ngb_pause_tab_key(int *focus);
int ngb_pause_page_key(int *focus, int page);
int ngb_pause_page_arriving(int page);
void ngb_tab_take_pad(void);
void ngb_tab_pass_press(int dir);
void ngb_tab_give_pad(void);
void ngb_tab_give_pad_back(void);

/* Pause / exit / restart actions */
void ngb_pause_resume(void);
void ngb_karma_window_press(void);
void ngb_quit_to_desktop(void);
void ngb_set_argv(char **argv);
void ngb_restart_to_menu(void);

/* Screen state notifications */
void ngb_main_menu_seen(void);
void ngb_title_seen(void);
int ngb_title_recent(void);
void ngb_gameover_seen(void);
int ngb_gameover_recent(void);

/* Fatal renderer error handling */
int ngb_renderer_fatal_elsewhere(void);
NGB_NORETURN void ngb_renderer_fatal(const char *detail);

#undef NGB_NORETURN

#ifdef __cplusplus
}
#endif

#endif
