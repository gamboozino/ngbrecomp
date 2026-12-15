/*
 * pc_menu.h -- internal interface for src/pc_menu.c.
 */
#ifndef NGB_PC_MENU_H
#define NGB_PC_MENU_H

#ifdef __cplusplus
extern "C" {
#endif

void ngb_game_set_aspect(int widescreen, double a);
void ngb_game_set_aspect_constant(double a);
void ngb_boot_over(void);
int ngb_pc_value_row_now(void);

float ngb_hud_shape(void);
int ngb_2d_stretched(void);
void ngb_menu_box(float *kx, float *ky);
double ngb_aspect_21_9(void);
int ngb_2d_screen_flags(void);
int ngb_2d_screen_frame(int threed);
float ngb_fov_screen_scale(void);

#ifdef __cplusplus
}
#endif

#endif
