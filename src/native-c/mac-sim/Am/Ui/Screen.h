#ifndef native_linux_aclass_Am_Ui_Screen_h
#define native_linux_aclass_Am_Ui_Screen_h

#include <libc/core.h>
#include <Am/Ui/Screen.h>

#include <SDL2/SDL.h>

// Sized at 64 entries to cover the same address space as a
// 6-bitplane AmigaOS screen (the maximum AGA pen range). Consuming
// apps decide what each slot means and what to write into it.
//
// LayerGraphics.setForegroundPen does `(pen < palette_count) ? pal[pen]
// : 0xFFFFFFFFu` for the bounds check — anything past this limit
// renders as solid white. Apps that need pens past 63 should bump
// this constant in lockstep with their own buildPalette logic.
#define AM_UI_LINUX_SCREEN_PALETTE_SIZE 64

// Native data for Am.Ui.Screen on Linux.
//
// Linux WMs don't let an app open a custom display mode the way
// AmigaOS does, so Screen is a process-wide palette + display-
// bounds metadata cache rather than a native handle. The first
// openScreen call allocates this struct; subsequent calls return
// the same instance (the global pointer at file scope inside
// Screen.c).
//
// `palette` is the 64-entry ARGB lookup table that pen-based
// drawing resolves against. setColor / setPalette write to it;
// LayerGraphics reads it at paint time. AmigaOS pushes this to
// SetRGB32; on Linux there is no hardware register to push it
// to — the table IS the truth.
typedef struct _Am_Ui_Screen_data Am_Ui_Screen_data;
struct _Am_Ui_Screen_data {
    Uint32 palette[AM_UI_LINUX_SCREEN_PALETTE_SIZE];

    // Display bounds at openScreen-time, captured from
    // SDL_GetDisplayBounds(0). Re-queried only by an explicit
    // ScreenModeRequester call later — we don't follow a monitor
    // hot-plug, the IDE is one process / one window anyway.
    int    display_w;
    int    display_h;

    // mac-sim only: the Screen is a virtual display. It owns an in-memory ARGB
    // surface + software renderer the size of the display; Windows opened ON this
    // screen borrow this renderer and composite onto this surface (so the surface
    // holds the whole composited display). The Am.Ui.Tests.Screenshot helper reads
    // pixels out of it. NULL until openScreen creates them.
    SDL_Surface  *surface;
    SDL_Renderer *renderer;
};

// mac-sim: the Screen's display surface (composited framebuffer), or NULL. Used
// by the test-only Screenshot helper to read the display without knowing the
// struct layout.
SDL_Surface * am_ui_macsim_screen_surface(aobject *screen);
SDL_Renderer * am_ui_macsim_screen_renderer(aobject *screen);

// Accessor used by LayerGraphics to pull the palette pointer without
// knowing the struct layout. NULL when no Screen has been opened
// yet — paint paths fall back to a hardcoded default palette in
// that case.
const Uint32 * am_ui_linux_screen_palette(void);
int            am_ui_linux_screen_palette_count(void);

#endif
