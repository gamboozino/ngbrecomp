/*
 * pause_tab.h -- internal interface for src/pause_tab.c.
 */
#ifndef NGB_PAUSE_TAB_H
#define NGB_PAUSE_TAB_H

#ifdef __cplusplus
extern "C" {
#endif

void ngb_pause_tab_init(void);
int ngb_pause_tab_hit(float x, float y, int *zone);
int ngb_scroll_mark_hit(float x, float y);
int ngb_pause_exit_hit(float x, float y);
int ngb_pause_tab_page(void);
int ngb_confirm_hit(float x, float y);

int ngb_volume(int k);
int ngb_volume_default(int k);
void ngb_volume_set(int k, int v);

void ngb_sprite_range_dump(void);

#ifdef __cplusplus
}
#endif

#endif
