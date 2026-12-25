/* Quick selection: guest-owned inventory snapshots, host-owned carousel input.
 */
#ifndef NGB_QUICK_SELECT_H
#define NGB_QUICK_SELECT_H
#include <stdint.h>
#define NGB_QUICK_CAP 128
enum { NGB_QUICK_MELEE = 1, NGB_QUICK_PROJECTILES, NGB_QUICK_NINPO, NGB_QUICK_ITEMS,
       NGB_QUICK_CATEGORIES = 4 };
enum { Q_UP = 1, Q_DOWN = 2, Q_LEFT = 4, Q_RIGHT = 8, Q_CONFIRM = 16, Q_CANCEL = 32,
       Q_DIRECTIONS = 15 };
typedef struct
{
    uint16_t id;
    uint8_t count, usable, quantity, level;
    uint8_t other_slot;   /* listed with the melee weapons but equipped in another slot (the Spear Gun) */
    char art[24], name[64];
    char badge[8];   /* a bow's arrows, drawn in the card's corner: "plain", "fire", "core"; else empty */
} NgbQuickEntry;
typedef struct
{
    int category, freeze, count, index;
    uint16_t equipped;   /* the equipped weapon or Ninpo, the last item used: index's when made; 0xFFFF none */
    NgbQuickEntry entries[NGB_QUICK_CAP];
} NgbQuickView;
typedef struct
{
    int category, ready;
    NgbQuickView views[NGB_QUICK_CATEGORIES];
} NgbQuickMenu;
void ngb_quick_set_game_dir(const char *path);
void ngb_quick_open(const NgbQuickMenu *menu);
int ngb_quick_category(void);
void ngb_quick_poll(void);
int ngb_quick_event(const void *event);
int ngb_quick_take_open(void);
int ngb_quick_controls_active(void);
int ngb_quick_available(void);
void ngb_quick_refresh(const NgbQuickMenu *menu);
void ngb_quick_close(void);
void ngb_quick_hold(void);
/* the confirmation sound asked for alone (the weapon already equipped chosen), once */
int ngb_quick_take_sound(void);   /* the menu's own sound to play, the game's id (0 none) */
int ngb_quick_wanted(void);
int ngb_quick_frozen(void);
int ngb_quick_mutes_pad(void);
#define NGB_QUICK_WIDTH 384
#define NGB_QUICK_HEIGHT 312
/* A small transparent, premultiplied BGRA layer; no game-frame readback. NULL: only whether it is drawn
 * (open, or fading out once closed). */
int ngb_quick_layer(uint32_t *pixels);
/* Its motion at the last layer: shift, 1 to 0, how far below its place it is drawn (sliding in and out); blur, 0 to
 * 1, how much of the background's blur and dimming is shown */
void ngb_quick_motion(float *shift, float *blur, int *held);
int ngb_crosshair_picture(uint32_t *pixels, int size);   /* Bow Crosshair's picture (src/quick_ui.c) */
int ngb_quick_take_command(uint16_t *item, int *category);
int ngb_quick_take_navigation(void);
void ngb_quick_tick(void);
#endif
