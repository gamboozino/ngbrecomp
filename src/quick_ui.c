/* Black's own inventory pictures, read from the player's spr.afs at runtime.
 * The presenter owns input and composition; it never reads guest memory. */
#include "input/xinput_xbox.h"
#include "launcher_font.h"
#include "quick_select.h"
#include "bindings.h"
#include <SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifndef _WIN32
#include <dirent.h>
#include <strings.h>
#include <unistd.h>
#endif

int xbox_mod_file(const char *rel, char *out, size_t n);   /* xboxrecomp kernel_path.c: a mod in a game file's place */

#include "ingame_menu.h"
int ngb_ut_charging(void);   /* src/ut_charge.c */

static SDL_SpinLock s_lock;
static NgbQuickMenu s_menu;
static int s_open, s_command, s_block;
static int quick_controls(void);
static int s_hold;   /* open but taking no input: the weapon chosen loading (ngb_quick_hold) */
/* A game's menu sound to play (the game's thread: ngb_quick_take_sound), 0 none: the pause pages' own, as the game's
 * submenus -- 1 (the cursor's) as the menu opens (not by Left / Right: the card's navigation sound then), 3 back, as it is
 * cancelled -- and 5 the confirmation, the weapon already equipped chosen */
static int s_sound;
static float s_shown, s_blur, s_shift = 1;   /* the menu's and its background's motion (ngb_quick_motion) */
static int s_navigation;
static int s_renderer_ready;
static uint16_t s_command_item;
static int s_command_category;
/* Only the SDL event thread reads physical inputs. The guest and presenter
 * consume snapshots; neither depends on a gameplay USB poll while paused. */
static Uint8 s_keys[SDL_NUM_SCANCODES];
static unsigned s_mouse;
static unsigned s_held, s_edges, s_request;
static int s_confirm_ready;
static Uint64 s_request_at;
static int s_request_step;      /* opened by Left / Right: a card that way at once (-1, 1) */
static uint64_t s_repeat_at;
static uint32_t s_repeat;
static char s_game_dir[4096];
static char s_message[64];
static uint64_t s_message_until;
static unsigned s_revision;

void ngb_quick_set_game_dir(const char *path) { snprintf(s_game_dir, sizeof s_game_dir, "%s", path); }
/* A game file's path, a mod's in its place first (src/game_prompts.c reads the HUD's sprites through it). The
 * name is matched without regard to case, as the game opens its files: a folder copied with DEMO.AFS plays */
int ngb_game_file_path(const char *archive, char *out, size_t n)
{
    if (xbox_mod_file(archive, out, n))
        return 1;
    if (!s_game_dir[0])
        return 0;
    snprintf(out, n, "%s/%s", s_game_dir, archive);
#ifndef _WIN32
    if (access(out, F_OK) != 0) {
        DIR *d = opendir(s_game_dir);
        struct dirent *e;
        while (d && (e = readdir(d)))
            if (!strcasecmp(e->d_name, archive)) {
                snprintf(out, n, "%s/%s", s_game_dir, e->d_name);
                break;
            }
        if (d)
            closedir(d);
    }
#endif
    return 1;
}

/* Hidden regression runs use an SDL virtual controller and window events.
 * This exercises the real backend, without sending input to the desktop. */
static void test_input(void)
{
    static const char *path;
    static int checked;
    if (!checked) {
        checked = 1;
        path = getenv("NGB_TEST_HIDDEN") ? getenv("NGB_TEST_INPUT") : NULL;
    }
    if (!path)
        return;
    static SDL_Joystick *pad;
    static long offset;
    if (!pad)
    {
        SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
        int device = SDL_JoystickAttachVirtual(SDL_JOYSTICK_TYPE_GAMECONTROLLER, SDL_CONTROLLER_AXIS_MAX,
                                               SDL_CONTROLLER_BUTTON_MAX, 0);
        if (device < 0)
            return;
        pad = SDL_JoystickOpen(device);
        fprintf(stderr, "[QUICK INPUT TEST] virtual controller: %s\n", pad ? "ready" : SDL_GetError());
    }
    FILE *f = fopen(path, "rb");
    if (!f)
        return;
    fseek(f, offset, SEEK_SET);
    char line[100], type;
    int input, down;
    while (fgets(line, sizeof line, f))
    {
        if (!strchr(line, '\n'))
            break;
        offset = ftell(f);
        if (sscanf(line, " %c %d %d", &type, &input, &down) != 3)
            continue;
        fprintf(stderr, "[QUICK INPUT TEST] %c %d %d at %llu\n", type, input, down,
                (unsigned long long)SDL_GetTicks64());
        if (type == 'p' && pad)
            SDL_JoystickSetVirtualButton(pad, input, down != 0);
        if (type == 'a' && pad && input >= 0 && input < SDL_CONTROLLER_AXIS_MAX)
            SDL_JoystickSetVirtualAxis(pad, input, (Sint16)down);
        if (type == 'k' && input > 0 && input < SDL_NUM_SCANCODES)
        {
            SDL_Event ev = {0};
            ev.type = down ? SDL_KEYDOWN : SDL_KEYUP;
            ev.key.state = down ? SDL_PRESSED : SDL_RELEASED;
            ev.key.keysym.scancode = input;
            ev.key.keysym.sym = SDL_GetKeyFromScancode(input);
            SDL_PushEvent(&ev);
        }
    }
    fclose(f);
    SDL_JoystickUpdate();
}

void ngb_quick_poll(void)
{
    test_input();
    unsigned bits = 0;
    for (unsigned p = 0; p < 4; p++)
    {
        XBOX_INPUT_STATE pad;
        int connected = xbox_InputGetStateRaw(p, &pad) == 0;
        bits |= ngb_bind_quick_state(s_keys, s_mouse, connected ? &pad : NULL);
    }
#ifdef __ANDROID__
    {   /* the touch controls (src/touch_pad.c) as a controller of their own: the quick menu's buttons (#279) */
        extern void ngb_touch_map(XBOX_INPUT_STATE *st);
        XBOX_INPUT_STATE touch;
        memset(&touch, 0, sizeof touch);
        ngb_touch_map(&touch);
        bits |= ngb_bind_quick_state(s_keys, s_mouse, &touch);
    }
#endif
    {   /* Toggle HUD (Controls; nothing bound by default): each new press flips Display & Audio > HUD */
        static unsigned hud_held;
        unsigned hud = bits & NGB_BIND_HUD_BIT;
        if (hud && !hud_held && !ngb_bind_capturing())
            ngb_pc_set_setting(24, !ngb_pc_setting(24));
        hud_held = hud;
        bits &= ~(unsigned)NGB_BIND_HUD_BIT;
    }
    int utcam = ngb_bind_dpad_camera() && ngb_ut_charging();   /* (asked outside s_lock) */
    SDL_AtomicLock(&s_lock);
    if (utcam && !(ngb_pc_setting(20) && quick_controls())) {   /* (ngb_quick_controls_active, s_lock held) */
        /* the D-pad is the camera while an Ultimate Technique charges (src/bindings.c, #150): no quick-menu
         * open queued from it, and a button still held as the charge ends is not a press then */
        s_request = 0;
        s_request_step = 0;
        s_held = bits;
        SDL_AtomicUnlock(&s_lock);
        return;
    }
    if (!ngb_pc_setting(20))
    {
        /* Off must release modal input, including the held-button block.
         * Track physical holds so re-enabling cannot queue a hidden opener. */
        s_open = s_block = s_command = s_request = s_edges = s_navigation = 0;
        s_repeat = 0;
        s_held = bits;
        SDL_AtomicUnlock(&s_lock);
        return;
    }
    unsigned edge = bits & ~s_held;
    if (s_open)
    {
        s_edges |= edge;
        if (!(bits & (Q_CONFIRM | Q_CANCEL)))
            s_confirm_ready = 1;
    }
    else if (!s_block && (edge & (Q_UP | Q_DOWN | Q_LEFT | Q_RIGHT)))
    {
        /* Up the melee weapons, Down the items; Left / Right the melee weapons, a card that way */
        s_request = edge & Q_DOWN ? NGB_QUICK_ITEMS : NGB_QUICK_MELEE;
        s_request_step = edge & (Q_UP | Q_DOWN) ? 0 : edge & Q_LEFT ? -1 : 1;
        s_request_at = SDL_GetTicks64();
    }
    s_held = bits;
    if (!s_open && s_block && !s_held)
        s_block = 0;
    SDL_AtomicUnlock(&s_lock);
}

int ngb_quick_take_open(void)
{
    SDL_AtomicLock(&s_lock);
    unsigned category = SDL_GetTicks64() - s_request_at < 250 ? s_request : 0;
    s_request = 0;
    if (!category)
        s_request_step = 0;                        /* a stale Left / Right does not move a later opening */
    SDL_AtomicUnlock(&s_lock);
    return category;
}

/* Whether the menu has the controls (s_lock held): open and reading them -- not while it waits for the game to allow
 * it (the action finishing: as NG2's, every button the game's until then, the combo going on) -- or, closed, a
 * button it had still held */
/* An open menu's controls its own: with Quick Menu Pause on only once the game allows it (as NG2's, the buttons the
 * game's while it waits: the combo goes on); off, from the start, as before #360 (it waits for nothing, a menu the
 * game allows none closing after a second, src/quick_select.c) */
static int menu_live(void)
{
    return s_menu.ready || !ngb_pc_setting(19);
}
static int quick_controls(void)
{
    return s_open ? menu_live() : s_block;
}

int ngb_quick_controls_active(void)
{
    if (!ngb_pc_setting(20)) return 0;
    SDL_AtomicLock(&s_lock);
    int active = quick_controls();
    SDL_AtomicUnlock(&s_lock);
    return active;
}
int ngb_quick_available(void)
{
    SDL_AtomicLock(&s_lock);
    int ready = s_renderer_ready;
    SDL_AtomicUnlock(&s_lock);
    return ready;
}

int ngb_quick_event(const void *event)
{
    const SDL_Event *ev = event;
    if (ev->type == SDL_KEYDOWN || ev->type == SDL_KEYUP)
    {
        unsigned sc = ev->key.keysym.scancode;
        if (sc < SDL_NUM_SCANCODES)
            s_keys[sc] = ev->type == SDL_KEYDOWN;
    }
    if (ev->type == SDL_MOUSEBUTTONDOWN)
        s_mouse |= SDL_BUTTON(ev->button.button);
    if (ev->type == SDL_MOUSEBUTTONUP)
        s_mouse &= ~SDL_BUTTON(ev->button.button);
    if (ev->type == SDL_WINDOWEVENT && ev->window.event == SDL_WINDOWEVENT_FOCUS_LOST)
    {
        memset(s_keys, 0, sizeof s_keys);
        s_mouse = 0;
    }
    SDL_AtomicLock(&s_lock);
    int used = s_open && menu_live() && ngb_pc_setting(20);   /* (waiting for the game: the keys the game's) */
    if (used && ev->type == SDL_KEYDOWN && ev->key.keysym.sym == SDLK_F1)
    {
        s_open = 0;
        s_sound = 3;
        used = 0;
    }
    SDL_AtomicUnlock(&s_lock);
    return used;
}

void ngb_quick_open(const NgbQuickMenu *menu)
{
    SDL_AtomicLock(&s_lock);
    s_menu = *menu;
    if (s_menu.category < 1 || s_menu.category > NGB_QUICK_CATEGORIES)
        s_menu.category = NGB_QUICK_MELEE;
    s_edges = s_request = 0;
    s_navigation = 0;
    s_confirm_ready = 0;
    s_repeat = 0;
    s_message[0] = 0;
    s_revision++;
    s_open = 1;
    s_hold = 0;
    s_sound = 1;
    s_block = menu_live();   /* (waiting for the game: none of the buttons its until it reads them) */
    int step = s_request_step;
    s_request_step = 0;
    NgbQuickView *opened = &s_menu.views[s_menu.category - 1];
    if (step && opened->count > 1) {                  /* opened by Left / Right: that card at once, */
        opened->index = (opened->index + step + opened->count) % opened->count;
        s_navigation++;                                /* its sound (and not the menu's own), */
        s_sound = 0;
        s_repeat = step < 0 ? Q_LEFT : Q_RIGHT;        /* and held, on as inside the menu */
        s_repeat_at = SDL_GetTicks64() + 380;
    }
    int category = s_menu.category;
    SDL_AtomicUnlock(&s_lock);
    const NgbQuickView *view = &menu->views[category - 1];
    fprintf(stderr, "[QUICK] menu open category=%d count=%d pause=%d ready=%d%s\n", view->category,
            view->count, view->freeze, menu->ready, step ? step < 0 ? " (Left: the card before)" : " (Right: the next card)" : "");
}

int ngb_quick_take_sound(void)
{
    SDL_AtomicLock(&s_lock);
    int sound = s_sound;
    s_sound = 0;
    SDL_AtomicUnlock(&s_lock);
    return sound;
}

/* A weapon or Ninpo chosen: the menu stays up, taking no input, while the game loads it (NG2's), then closes */
void ngb_quick_hold(void)
{
    SDL_AtomicLock(&s_lock);
    s_hold = s_open;
    s_repeat = 0;
    SDL_AtomicUnlock(&s_lock);
}

void ngb_quick_close(void)
{
    SDL_AtomicLock(&s_lock);
    s_open = 0;
    s_hold = 0;
    s_command = 0;
    s_navigation = 0;
    SDL_AtomicUnlock(&s_lock);
}

int ngb_quick_category(void)
{
    SDL_AtomicLock(&s_lock);
    int category = s_open ? s_menu.category : 0;
    SDL_AtomicUnlock(&s_lock);
    return category;
}

void ngb_quick_refresh(const NgbQuickMenu *menu)
{
    SDL_AtomicLock(&s_lock);
    if (s_open && s_menu.ready != menu->ready)
    {
        s_menu.ready = menu->ready;
        /* A press during the unfinished action cannot become a category
         * change or confirmation as soon as that action ends. */
        s_edges &= ~(Q_UP | Q_DOWN | Q_LEFT | Q_RIGHT | Q_CONFIRM | Q_CANCEL);
        if (menu->ready)
            s_block = 1;   /* (its buttons its own from here, until let go after it closes) */
        s_repeat = 0;
        s_command = 0;
        s_confirm_ready = !(s_held & (Q_CONFIRM | Q_CANCEL));
        s_revision++;
        fprintf(stderr, "[QUICK] action ready=%d\n", menu->ready);
    }
    for (int c = 0; s_open && c < NGB_QUICK_CATEGORIES; c++)
    {
        NgbQuickView *old = &s_menu.views[c];
        const NgbQuickView *view = &menu->views[c];
        uint16_t selected = old->count ? old->entries[old->index].id : 0xFFFF;
        int changed = old->count != view->count || old->freeze != view->freeze;
        for (int i = 0; i < view->count; i++)
        {
            if (i >= old->count || memcmp(&old->entries[i], &view->entries[i], sizeof view->entries[i]))
                changed = 1;
        }
        if (changed)
        {
            *old = *view;
            for (int i = 0; i < old->count; i++)
                if (old->entries[i].id == selected)
                    old->index = i;
            s_revision++;
        }
    }
    SDL_AtomicUnlock(&s_lock);
}

int ngb_quick_wanted(void)
{
    SDL_AtomicLock(&s_lock);
    int open = s_open;
    SDL_AtomicUnlock(&s_lock);
    return open;
}

int ngb_quick_frozen(void)
{
    if (!ngb_pc_setting(20)) return 0;
    SDL_AtomicLock(&s_lock);
    int freeze = s_open && s_menu.ready && s_menu.views[s_menu.category - 1].freeze;
    SDL_AtomicUnlock(&s_lock);
    return freeze;
}

/* Whether the game's pad reads as let go: the menu frozen, but not through a weapon's load (ngb_quick_hold). The pad is
 * read again there, less the menu's own buttons (ngb_quick_controls_active), so that a guard held all along is down
 * when the pause ends (src/quick_select.c pause_menu, #124): read as let go until the menu closed, it dropped for a
 * frame, and nearby essence flew to Ryu. */
int ngb_quick_mutes_pad(void)
{
    if (!ngb_pc_setting(20)) return 0;
    SDL_AtomicLock(&s_lock);   /* (as ngb_quick_frozen, but in one go: the menu closing between two reads muted one more) */
    int mute = s_open && !s_hold && s_menu.ready && s_menu.views[s_menu.category - 1].freeze;
    SDL_AtomicUnlock(&s_lock);
    return mute;
}

int ngb_quick_take_command(uint16_t *item, int *category)
{
    SDL_AtomicLock(&s_lock);
    int ready = s_command;
    if (ready)
    {
        *item = s_command_item;
        *category = s_command_category;
        s_command = 0;
    }
    SDL_AtomicUnlock(&s_lock);
    return ready;
}

int ngb_quick_take_navigation(void)
{
    SDL_AtomicLock(&s_lock);
    int steps = s_navigation;
    s_navigation = 0;
    SDL_AtomicUnlock(&s_lock);
    return steps;
}

static uint32_t u32(const unsigned char *p)
{
    return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
}

typedef struct
{
    char name[24];
    uint32_t *px;
    int w, h, x0, y0, x1, y1;
} Icon;
static Icon s_icons[64];
static int s_icon_count;

static unsigned spread(unsigned v, unsigned mask)
{
    unsigned r = 0;
    for (unsigned bit = 1; mask; bit <<= 1)
    {
        unsigned low = mask & -mask;
        if (v & bit)
            r |= low;
        mask &= mask - 1;
    }
    return r;
}

static void spr_load(Icon *it, const char *name, float *uv);

/* XPR0 .spr packages contain sprite definitions and Xbox texture resources.
 * Inventory pictures use one image; Costume Selection uses several. */
static Icon *icon(const char *name)
{
    if (!*name)
        return NULL;
    for (int i = 0; i < s_icon_count; i++)
        if (!strcmp(s_icons[i].name, name))
            return &s_icons[i];
    if (s_icon_count == 64)
        return NULL;
    Icon *it = &s_icons[s_icon_count++];
    spr_load(it, name, NULL);
    return it;
}

/* For the game thread (src/pause_tab.c: the Options menu's pieces on the pause menu's page, where that menu's
 * textures are not loaded): a sprite's whole texture, read here as for an icon but kept by the caller, and its
 * texture coordinates. 0 when it could not be read. */
int ngb_spr_sprite(const char *name, uint32_t **px, int *w, int *h, float uv[4])
{
    Icon it;
    memset(&it, 0, sizeof it);
    spr_load(&it, name, uv);
    if (!it.px)
        return 0;
    *px = it.px;
    *w = it.w;
    *h = it.h;
    return 1;
}

/* Reads the sprite "archive/file#sprite" into it (its name kept, px NULL when it could not be read) */
static void spr_load(Icon *it, const char *name, float *uv)
{
    /* "archive/file#sprite": another archive than spr.afs (the HUD's game.spr is in demo.afs) */
    char archive[16] = "spr.afs", filename[32];
    const char *slash = strchr(name, '/');
    if (slash && slash - name < (int)sizeof archive) {
        snprintf(archive, sizeof archive, "%.*s", (int)(slash - name), name);
        snprintf(filename, sizeof filename, "%s", slash + 1);
    } else
        snprintf(filename, sizeof filename, "%s", name);
    char *part = strchr(filename, '#');
    unsigned sprite = part ? (unsigned)strtoul(part + 1, NULL, 10) : 0;
    if (part)
        *part = 0;
    snprintf(it->name, sizeof it->name, "%s", name);
    char path[4200];
    FILE *f = xbox_mod_file(archive, path, sizeof path) ? fopen(path, "rb") : NULL;   /* (a mod's, as the game
                                                                                         * reads it: #179) */
    if (!f && ngb_game_file_path(archive, path, sizeof path))
        f = fopen(path, "rb");
    if (!f)
        return;
    unsigned char header[8];
    if (fread(header, 1, 8, f) != 8 || memcmp(header, "AFS\0", 4))
    {
        fclose(f);
        return;
    }
    unsigned n = u32(header + 4);
    if (!n || n > 4096)
    {
        fclose(f);
        return;
    }
    unsigned char *table = malloc((n + 1u) * 8u);
    unsigned char *names = malloc(n * 48u);
    if (!table || !names)
        goto done;
    if (fread(table, 8, n + 1u, f) != n + 1u)
        goto done;
    unsigned noff = u32(table + n * 8u), nsize = u32(table + n * 8u + 4);
    if (nsize < n * 48u || fseek(f, noff, SEEK_SET) || fread(names, 48, n, f) != n)
        goto done;
    for (unsigned i = 0; i < n; i++)
    {
        if (strncmp((char *)names + i * 48u, filename, 32))
            continue;
        unsigned off = u32(table + i * 8u), size = u32(table + i * 8u + 4);
        if (size < 0x80 || size > 0x400000)
            break;
        unsigned char *b = malloc(size);
        if (!b)
            break;
        if (fseek(f, off, SEEK_SET) || fread(b, 1, size, f) != size || memcmp(b, "XPR0", 4))
        {
            free(b);
            break;
        }
        unsigned data = u32(b + 8), definitions = u32(b + 0x10);
        unsigned resource = 0x14u + definitions;
        if (definitions % 24 || sprite >= definitions / 24 || (uint64_t)definitions + 0x14 > data ||
            data > size)
        {
            free(b);
            break;
        }
        unsigned texture = u32(b + 0x14 + sprite * 24 + 16);
        if (uv)                                        /* (the sprite's own part of the texture) */
            for (int k = 0; k < 4; k++) {
                uint32_t bits = u32(b + 0x14 + sprite * 24 + 4 * (unsigned)k);
                memcpy(&uv[k], &bits, 4);
            }
        for (unsigned t = 0; t < texture && resource + 20 <= data; t++)
        {
            resource += 20;
            if (resource + 12 <= data && (u32(b + resource) >> 16 & 7) == 3)
                resource += 12;
        }
        if (resource + 32 > data || (u32(b + resource) >> 16 & 7) != 4 ||
            (u32(b + resource + 20) >> 16 & 7) != 3)
        {
            free(b);
            break;
        }
        unsigned fmt = u32(b + resource + 12);
        unsigned lw = fmt >> 20 & 15, lh = fmt >> 24 & 15, kind = fmt >> 8 & 255;
        unsigned toff = data + u32(b + resource + 4), poff = data + u32(b + resource + 24);
        if (kind != 0x0B || lw > 10 || lh > 10 || data >= size || (uint64_t)toff + (1u << (lw + lh)) > size ||
            (uint64_t)poff + 1024 > size)
        {
            free(b);
            break;
        }
        it->w = 1 << lw;
        it->h = 1 << lh;
        it->px = malloc((size_t)it->w * it->h * 4);
        if (!it->px)
        {
            free(b);
            break;
        }
        unsigned mx = 0, my = 0, mask = 1;
        for (unsigned bit = 1; bit < (unsigned)it->w || bit < (unsigned)it->h; bit <<= 1)
        {
            if (bit < (unsigned)it->w)
            {
                mx |= mask;
                mask <<= 1;
            }
            if (bit < (unsigned)it->h)
            {
                my |= mask;
                mask <<= 1;
            }
        }
        it->x0 = it->w;
        it->y0 = it->h;
        for (int y = 0; y < it->h; y++)
            for (int x = 0; x < it->w; x++)
            {
                unsigned at = spread((unsigned)x, mx) | spread((unsigned)y, my);
                uint32_t c = u32(b + poff + b[toff + at] * 4u);
                it->px[y * it->w + x] = c;
                if ((c >> 24) > 16)
                {
                    if (x < it->x0)
                        it->x0 = x;
                    if (y < it->y0)
                        it->y0 = y;
                    if (x + 1 > it->x1)
                        it->x1 = x + 1;
                    if (y + 1 > it->y1)
                        it->y1 = y + 1;
                }
            }
        free(b);
        fprintf(stderr, "[QUICK] Black asset %s %dx%d bounds=%d,%d,%d,%d\n", name, it->w, it->h, it->x0,
                it->y0, it->x1, it->y1);
        break;
    }
done:
    free(table);
    free(names);
    fclose(f);
    return;
}

static uint32_t *s_px;
static int s_w, s_h;
static void blend(int x, int y, uint32_t c, unsigned a)
{
    if (x < 0 || y < 0 || x >= s_w || y >= s_h || !a)
        return;
    uint32_t d = s_px[y * s_w + x];
    unsigned r = (((c >> 16) & 255) * a + ((d >> 16) & 255) * (255 - a)) / 255;
    unsigned g = (((c >> 8) & 255) * a + ((d >> 8) & 255) * (255 - a)) / 255;
    unsigned b = ((c & 255) * a + (d & 255) * (255 - a)) / 255;
    unsigned opacity = a + (d >> 24) * (255 - a) / 255;
    s_px[y * s_w + x] = opacity << 24 | r << 16 | g << 8 | b;
}

static void art(Icon *it, float cx, float cy, float size, unsigned alpha)
{
    if (!it || !it->px || it->x1 <= it->x0 || it->y1 <= it->y0)
        return;
    /* Visible bounds set the icon's size and centre, but are not a scissor.
     * Black's faint bottle glow extends beyond that opacity threshold. Draw
     * the full texture so the halo keeps its original transparent falloff. */
    float scale = size / (float)((it->x1 - it->x0) > (it->y1 - it->y0) ? it->x1 - it->x0 : it->y1 - it->y0);
    int w = (int)(it->w * scale + 0.5f), h = (int)(it->h * scale + 0.5f);
    if (w <= 0 || h <= 0)
        return;
    int left = (int)(cx - (it->x0 + it->x1) * 0.5f * scale);
    int top = (int)(cy - (it->y0 + it->y1) * 0.5f * scale);
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++)
        {
            uint32_t c = it->px[(y * it->h / h) * it->w + x * it->w / w];
            blend(left + x, top + y, c, (c >> 24) * alpha / 255);
        }
}

/* Frames may stretch independently on each axis. Draw their complete native
 * texture, positioning the visible bounds inside the requested rectangle. */
static void art_rect(Icon *it, float cx, float cy, float width, float height, unsigned alpha)
{
    if (!it || !it->px || it->x1 <= it->x0 || it->y1 <= it->y0) return;
    float sx = width / (it->x1 - it->x0), sy = height / (it->y1 - it->y0);
    int w = (int)(it->w * sx + 0.5f), h = (int)(it->h * sy + 0.5f);
    int left = (int)(cx - (it->x0 + it->x1) * 0.5f * sx);
    int top = (int)(cy - (it->y0 + it->y1) * 0.5f * sy);
    if (w < 1 || h < 1) return;
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++)
        {
            uint32_t c = it->px[(y * it->h / h) * it->w + x * it->w / w];
            blend(left + x, top + y, c, (c >> 24) * alpha / 255);
        }
}
static void art_fit(Icon *it, float cx, float cy, float width, float height, unsigned alpha)
{
    if (!it || !it->px || it->x1 <= it->x0 || it->y1 <= it->y0) return;
    float bw = (float)(it->x1 - it->x0), bh = (float)(it->y1 - it->y0);
    float sx = width / bw, sy = height / bh;
    art(it, cx, cy, (sx < sy ? sx : sy) * (bw > bh ? bw : bh), alpha);
}
/* A bow's arrows (#173), as the HUD shows them when the bow is out: its arrow
 * from game.spr (sprite 80, the dark-fletched 81 for explosive arrows) with the glow at the head that tells them
 * apart -- the orange one (85) for explosive arrows, the blue streak (83) for APFSDS cores. kind: e->badge. */
static void badge(const char *kind, float cx, float cy, int size, unsigned alpha)
{
    float s = (float)size, head = s * 0.28f;   /* the arrow's head is at the bottom left */
    if (!strcmp(kind, "fire"))
        art_fit(icon("demo.afs/game.spr#85"), cx - head, cy + head, s * 0.75f, s * 0.75f, alpha);
    art_fit(icon(!strcmp(kind, "fire") ? "demo.afs/game.spr#81" : "demo.afs/game.spr#80"), cx, cy, s, s, alpha);
    if (!strcmp(kind, "core"))
        art_fit(icon("demo.afs/game.spr#83"), cx - head * 0.6f, cy + head * 0.6f, s * 0.7f, s * 0.7f, alpha);
}
static void panel(float cx, float cy, int width, int height, unsigned alpha)
{
    /* Save/Load's silver panel supplies the etched background. Use its plain
     * right-hand area; the flower emblem belongs to that screen's label. The
     * complete border is Mission Selection's own rectangular frame. */
    Icon *paper = icon("saveload.spr#20");
    if (paper && paper->px && paper->w == 128 && paper->h == 64)
        for (int y = 0; y < height - 4; y++)
            for (int x = 0; x < width - 4; x++)
            {
                uint32_t c = paper->px[(8 + y * 40 / (height - 4)) * paper->w +
                                       62 + x * 52 / (width - 4)];
                /* Two 33% reductions leave the native paper at 44.89%
                 * brightness. Frame and icons are drawn afterward. */
                unsigned r = ((c >> 16) & 255) * 4489 / 10000;
                unsigned g = ((c >> 8) & 255) * 4489 / 10000;
                unsigned b = (c & 255) * 4489 / 10000;
                c = (c & 0xFF000000u) | r << 16 | g << 8 | b;
                blend((int)cx - width / 2 + 2 + x, (int)cy - height / 2 + 2 + y,
                      c, (c >> 24) * alpha / 255);
            }
    art_rect(icon("mis_menu.spr#108"), cx, cy, (float)width, (float)height, alpha);
}

static void text_at(const char *t, int x, int y, int height, uint32_t color)
{
    for (; *t; t++)
    {
        unsigned ch = (unsigned char)*t;
        if (ch < 32 || ch > 126)
            continue;
        unsigned g = ch - 32, gw = launcher_font_w[g];
        int w = (int)(gw * height / 32u);
        for (int yy = 0; yy < height; yy++)
            for (int xx = 0; xx < w; xx++)
            {
                unsigned a = launcher_font_px[launcher_font_off[g] + (unsigned)(yy * 32 / height) * gw +
                                              (unsigned)(xx * (int)gw / w)];
                blend(x + xx + 1, y + yy + 2, 0, a);
                blend(x + xx, y + yy, color, a);
            }
        x += w + 1;
    }
}

/* Deliberately simple navigation arrows; weapon/item pictures are exclusively
 * the decoded Black assets. No confirm/cancel prompt is drawn. */
/* Costume Selection uses sprite 0x75A, entry 11 of cos_menu.spr.
 * Its downward grey arrow is turned a quarter turn for either side. */
static void arrow(int cx, int cy, int direction, int radius)
{
    static Icon rotated[2];
    Icon *source = icon("cos_menu.spr#11");
    if (!source || !source->px)
        return;
    int side = direction > 0;
    Icon *it = &rotated[side];
    if (!it->px)
    {
        it->w = source->h;
        it->h = source->w;
        it->px = malloc((size_t)it->w * it->h * 4);
        if (!it->px)
            return;
        for (int y = 0; y < source->h; y++)
            for (int x = 0; x < source->w; x++)
            {
                int dx = side ? y : source->h - 1 - y;
                int dy = side ? source->w - 1 - x : x;
                it->px[dy * it->w + dx] = source->px[y * source->w + x];
            }
        it->x0 = side ? source->y0 : source->h - source->y1;
        it->x1 = side ? source->y1 : source->h - source->y0;
        it->y0 = side ? source->w - source->x1 : source->x0;
        it->y1 = side ? source->w - source->x0 : source->x1;
    }
    art(it, cx, cy, radius * 2.6f, 255);
}

static void category_arrow(int cx, int cy, int down, unsigned alpha)
{
    static Icon up;
    Icon *source = icon("cos_menu.spr#11");
    if (!source || !source->px) return;
    if (!down && !up.px)
    {
        up = *source;
        up.px = malloc((size_t)up.w * up.h * 4);
        if (!up.px) return;
        for (int y = 0; y < up.h; y++)
            for (int x = 0; x < up.w; x++)
                up.px[(up.h - 1 - y) * up.w + up.w - 1 - x] = source->px[y * up.w + x];
        up.x0 = up.w - source->x1; up.x1 = up.w - source->x0;
        up.y0 = up.h - source->y1; up.y1 = up.h - source->y0;
    }
    art(down ? source : &up, (float)cx, (float)cy, 20, alpha);
}

/* The category above or below; wrap 0: held, it stops at the top or the bottom (the same one back) */
/* Up from the first category to the last, and Down from the last to the first: only with NGB_QUICK_WRAP=1 -- by
 * default the ends stop there (Down in the items no longer the Ninpo) */
static int category_wrap(void)
{
    static int wrap = -1;
    if (wrap < 0) {
        const char *e = getenv("NGB_QUICK_WRAP");
        wrap = e && *e && strcmp(e, "0") != 0;
    }
    return wrap;
}

static int category_step(int category, int direction, int wrap)
{
    /* Visual order is independent of the native inventory class numbers. */
    static const int order[] = {NGB_QUICK_NINPO, NGB_QUICK_PROJECTILES,
                                NGB_QUICK_MELEE, NGB_QUICK_ITEMS};
    for (int i = 0; i < NGB_QUICK_CATEGORIES; i++)
        if (order[i] == category) {
            int j = i + direction;
            if (!wrap && (j < 0 || j >= NGB_QUICK_CATEGORIES))
                return category;
            return order[(j + NGB_QUICK_CATEGORIES) % NGB_QUICK_CATEGORIES];
        }
    return NGB_QUICK_MELEE;
}

static void category_panel(int category, const NgbQuickEntry *entry, int cy, unsigned alpha)
{
    static const char *const fallback[] = { "katana.spr", "syuri.spr", "scr_1.spr", "re_hp_s.spr" };
    panel(184, (float)cy, 128, 30, alpha);
    art_fit(icon(entry->art[0] ? entry->art : fallback[category - 1]),
            184, (float)cy, 76, 22, entry->art[0] ? alpha : alpha / 3);
}

/* Bow Crosshair (#228): the game's own glow at an arrow's head (game.spr, sprite 85: white at its middle, orange
 * around), on a clear size x size picture, premultiplied as the quick menu's layer. 0 while the sprite is missing. */
int ngb_crosshair_picture(uint32_t *pixels, int size)
{
    Icon *it = icon("demo.afs/game.spr#85");
    if (!it || !it->px)
        return 0;
    memset(pixels, 0, (size_t)size * size * 4);
    s_px = pixels;
    s_w = size;
    s_h = size;
    art_fit(it, size * 0.5f, size * 0.5f, size * 0.8f, size * 0.8f, 255);   /* (room for the faint halo past its bounds) */
    return 1;
}

/* The menu slides up into place as it fades in, and back down as it fades out (NG2's): how far it is shown,
 * 0 to 1, rising over QUICK_IN_MS once open and falling over QUICK_OUT_MS once closed; and as far the background's
 * blur and dimming, which follow the game's pause behind it. Stepped by ngb_quick_layer, once a frame. */
#define QUICK_IN_MS 200.0f
#define QUICK_OUT_MS 150.0f
/* The background's time, as measured in a recording of NG2's own: in and out over 10 frames, straight */
#define QUICK_BLUR_NG2_MS 167.0f

static uint64_t s_shown_at;   /* the last step (SDL ms), 0 while nothing moves */

static float quick_toward(float v, int up, float dt)
{
    v += up ? dt / QUICK_IN_MS : -dt / QUICK_OUT_MS;
    return v < 0 ? 0 : v > 1 ? 1 : v;
}

void ngb_quick_motion(float *shift, float *blur, int *held)
{
    SDL_AtomicLock(&s_lock);
    *shift = s_shift;
    /* Held through a weapon's load (ngb_quick_hold), the game shows a picture of the screen taken as the load
     * began, already blurred and dimmed here (under the HUD, in the game's own picture: backend.cpp Draw, #217):
     * held, the presenter puts none over a frame with no 3D (that picture), or the load was seen twice as dark --
     * but the strength stays as it is, the first frame after the load (drawn knowing the frame before's) blurred
     * under its HUD as any other. */
    *blur = s_blur;
    *held = s_hold;
    SDL_AtomicUnlock(&s_lock);
}

int ngb_quick_layer(uint32_t *pixels)
{
    if (!ngb_pc_setting(20)) {
        SDL_AtomicLock(&s_lock);   /* (turned Off: nothing left fading, and the next open from the start) */
        s_shown = s_blur = 0;
        s_shift = 1;
        s_shown_at = 0;
        SDL_AtomicUnlock(&s_lock);
        return 0;
    }
    SDL_AtomicLock(&s_lock);
    s_renderer_ready = 1;
    int busy = s_open || s_shown > 0 || s_blur > 0;   /* (closed, the menu drawn on while it fades out) */
    if (!busy || !pixels)   /* (no pixels: only whether it is drawn) */
    {
        if (!busy)
            s_shown_at = 0;
        SDL_AtomicUnlock(&s_lock);
        return !pixels && busy;
    }
    /* (held, fading out, or waiting for the game to allow it -- as NG2's, which reads nothing until then: drawn, its
     * input left alone) */
    int live = s_open && !s_hold && menu_live();
    unsigned bits = live ? s_held : 0, pressed = live ? s_edges : 0;
    if (s_open)
        s_edges = 0;
    uint64_t now = SDL_GetTicks64();
    NgbQuickView *view = &s_menu.views[s_menu.category - 1];
    uint32_t dir = bits & Q_DIRECTIONS;
    if (!dir || (dir & (dir - 1)))
    {
        s_repeat = 0;
        dir = 0;
    }
    if (dir && ((pressed & dir) || (s_repeat == dir && now >= s_repeat_at)))
    {
        /* A press steps a category (round past the ends with NGB_QUICK_WRAP=1); held, Up goes to the melee weapons and Down to the
         * items -- where each opens the menu -- and stays */
        int next = (dir == Q_UP || dir == Q_DOWN) && s_menu.ready
                 ? (pressed & dir) ? category_step(s_menu.category, dir == Q_UP ? -1 : 1, category_wrap())
                                   : dir == Q_UP ? NGB_QUICK_MELEE : NGB_QUICK_ITEMS : 0;
        if (next && next != s_menu.category)
        {
            s_menu.category = next;
            view = &s_menu.views[s_menu.category - 1];
            s_navigation++;
            s_revision++;
            s_message[0] = 0;
            fprintf(stderr, "[QUICK] category=%d\n", s_menu.category);
        }
        else if ((dir == Q_LEFT || dir == Q_RIGHT) && view->count > 1)
        {
            /* A press steps and goes round; held, it steps on to the first or the last card and
             * stops there, as Up / Down do with the categories */
            int i = view->index + (dir == Q_LEFT ? -1 : 1);
            if (pressed & dir)
                i = (i + view->count) % view->count;
            if (i >= 0 && i < view->count && i != view->index)
            {
                view->index = i;
                s_navigation++;
                s_revision++;
                s_message[0] = 0;
                fprintf(stderr, "[QUICK] selected category=%d item=%04X\n", view->category,
                        view->entries[view->index].id);
            }
        }
        if (s_menu.ready || dir == Q_LEFT || dir == Q_RIGHT)
        {
            s_repeat_at = now + (s_repeat == dir ? 110 : 380);
            s_repeat = dir;
        }
    }
    if (s_confirm_ready && (pressed & Q_CANCEL))
    {
        s_open = 0;
        s_sound = 3;
        fprintf(stderr, "[QUICK] cancelled category=%d\n", view->category);
    }
    if (s_open && s_menu.ready && s_confirm_ready && (pressed & Q_CONFIRM) && view->count)
    {
        NgbQuickEntry *e = &view->entries[view->index];
        /* The weapon or Ninpo already equipped: closed as a cancel is. The game loads nothing for it
         * (src/quick_select.c apply), but closing through the command's path -- held, the confirmation sound,
         * closed by the game's thread -- set Ryu's run back to its first step, which a cancel does not */
        if (view->category != NGB_QUICK_ITEMS && e->id == view->equipped && !e->other_slot)
        {
            s_open = 0;
            s_sound = 5;   /* (only the sound: nothing else of the command's path) */
        }
        else if (e->usable)
        {
            s_command_item = e->id;
            s_command_category = view->category;
            s_command = 1;
            /* The guest acknowledges this only after rechecking the action
             * gate. A live-mode race must leave the menu open and waiting. */
            fprintf(stderr, "[QUICK] requested category=%d item=%04X\n", view->category, e->id);
        }
        else
        {
            snprintf(s_message, sizeof s_message, "Already full");
            s_message_until = now + 1400;
            s_revision++;
        }
    }
    NgbQuickView v = *view;
    int above_category = category_step(s_menu.category, -1, category_wrap());
    int below_category = category_step(s_menu.category, 1, category_wrap());
    /* (at an end, without the wrap: nothing that way, its folded card and arrow not drawn) */
    const int any_above = above_category != s_menu.category, any_below = below_category != s_menu.category;
    const NgbQuickView *above = &s_menu.views[above_category - 1];
    const NgbQuickView *below = &s_menu.views[below_category - 1];
    NgbQuickEntry above_entry = {0}, below_entry = {0};
    if (above->count) above_entry = above->entries[above->index];
    if (below->count) below_entry = below->entries[below->index];
    int ready = s_menu.ready;
    char message[sizeof s_message];
    snprintf(message, sizeof message, "%s", s_message);
    uint64_t message_until = s_message_until;
    int open = s_open;
    unsigned revision = s_revision;
    /* (a frame's time, at most: the first step after a wait is one frame's) */
    float dt = s_shown_at && now - s_shown_at < 100 ? (float)(now - s_shown_at) : 16.7f;
    s_shown_at = now;
    s_shown = quick_toward(s_shown, open, dt);
    int frozen = open && s_menu.ready && view->freeze;   /* (as ngb_quick_frozen) */
    /* (10 frames each way, in a straight line, as NG2's own) */
    s_blur += frozen ? dt / QUICK_BLUR_NG2_MS : -dt / QUICK_BLUR_NG2_MS;
    s_blur = s_blur < 0 ? 0 : s_blur > 1 ? 1 : s_blur;
    /* Eased out both ways, as NG2's: opening, it rises fast and settles; closing, it drops away fast */
    float shown = s_shown, out = 1 - shown;
    s_shift = open ? out * out * out : 1 - shown * shown;
    float fade = open ? 1 - out * out : shown;
    SDL_AtomicUnlock(&s_lock);
    const int w = NGB_QUICK_WIDTH, h = NGB_QUICK_HEIGHT;
    memset(pixels, 0, (size_t)w * h * 4);
    s_px = pixels;
    s_w = w;
    s_h = h;
    /* NG2's cross: one expanded row, with the adjacent categories folded
     * above and below it. Every texture here comes from Black's spr.afs. Drawn the same waiting for the game to
     * allow it as ready (NG2's: only the background, with the pause, comes then). */
    const float cx = 184, cy = 145;
    if (any_above) {
        category_panel(above_category, &above_entry, 72, 220);
        category_arrow(184, 40, 0, 255);
    }
    if (any_below) {
        category_panel(below_category, &below_entry, 218, 220);
        category_arrow(184, 250, 1, 255);
    }
    if (v.count)
    {
        int order[] = {-1, 1, 0};
        for (int q = 0; q < 3; q++)
        {
            int relative = order[q];
            if (relative && (v.count < 2 || (v.count == 2 && relative == 1)))
                continue;
            int i = (v.index + relative + v.count) % v.count;
            NgbQuickEntry *e = &v.entries[i];
            float x = cx + relative * 89, y = cy;
            panel(x, y, relative ? 66 : 96, relative ? 66 : 96, relative ? 150 : 235);
            art_fit(icon(e->art), x, y, relative ? 52 : 82, relative ? 52 : 82, relative ? 180 : 255);
            if (e->badge[0])   /* a bow's arrows, at the top left of the card (#173; its count is bottom right) */
                badge(e->badge, x - (relative ? 16 : 24), y - (relative ? 16 : 24), relative ? 26 : 38,
                      relative ? 180 : 255);
            if (e->quantity)
            {
                char qty[12];
                snprintf(qty, sizeof qty, "%u", e->count);
                text_at(qty, (int)(x + (relative ? 15 : 24)), (int)(y + (relative ? 9 : 20)),
                        relative ? 18 : 24, 0xFF5757);
            }
        }
        if (v.count > 1)
        {
            arrow(39, (int)cy, -1, 8);
            arrow(329, (int)cy, 1, 8);
        }
    }
    else
    {
        panel(cx, cy, 96, 96, 150);
    }
    if (ready && message[0] && now < message_until)
        text_at(message, 34, 292, 11, 0xFFAD90);
    /* Explicit test capture: only in a scratch directory chosen by the caller. */
    static unsigned captured;
    const char *capture = getenv("NGB_QUICK_CAPTURE");
    if (capture && revision != captured)
    {
        captured = revision;
        char path[4200];
        snprintf(path, sizeof path, "%s/quick_%04u.ppm", capture, revision);
        FILE *f = fopen(path, "wb");
        if (f)
        {
            fprintf(f, "P6\n%d %d\n255\n", w, h);
            for (int i = 0; i < w * h; i++)
            {
                unsigned char c[] = {pixels[i] >> 16, pixels[i] >> 8, pixels[i]};
                fwrite(c, 1, 3, f);
            }
            fclose(f);
        }
    }
    if (fade < 1)   /* (premultiplied: every channel by the fade) */
    {
        unsigned k = (unsigned)(fade * 256);
        for (int i = 0; i < w * h; i++)
        {
            uint32_t p = pixels[i];
            pixels[i] = ((p & 0x00FF00FFu) * k >> 8 & 0x00FF00FFu) | ((p >> 8 & 0x00FF00FFu) * k & 0xFF00FF00u);
        }
    }
    return 1;
}
