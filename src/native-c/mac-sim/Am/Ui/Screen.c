#ifndef native_aclass_Am_Ui_Screen_c
#define native_aclass_Am_Ui_Screen_c

#include <libc/core.h>
#include <Am/Ui/Screen.h>
#include <Am/Ui/ScreenMode.h>
#include <mac-sim/Am/Ui/Screen.h>
#include <Am/Lang/Object.h>
#include <Am/Lang/String.h>
#include <Am/Lang/Int.h>

#include <SDL2/SDL.h>
#include <libc/core_inline_functions.h>

// Linux Am.Ui.Screen
//
// One process-singleton palette + display-bounds metadata cache.
// AmigaOS's Screen opens a custom display via OpenScreenTagList;
// Linux WMs don't expose that API at all — am-ide opens one
// window in the user's existing desktop, the "Screen" is just the
// place we hang the palette table off and the cached
// display dimensions. No SDL_Window is created here; that's
// Window.c's job.

// ---------------------------------------------------------------------------
// Process-global palette pointer.
//
// LayerGraphics needs to resolve pen indices into ARGB without a back-
// reference to the Window's Screen on every call. We expose a single
// shared pointer + count via am_ui_linux_screen_palette() that
// LayerGraphics borrows. When no Screen has been opened yet we point
// at the static default below; once openScreen runs, we re-point at
// the live Screen's data->palette array.
// ---------------------------------------------------------------------------

// Default 32-entry palette — overwritten by Program.aml's
// buildPalette() at startup. Picked to make a smoke-test build
// readable even if the AmLang side never calls setColor: pen 0 =
// dark editor bg, pen 1 = light text, pen 7 = a cyan-ish
// "selection" so the IDE chrome isn't all monochrome before the
// real palette pushes in.
// am-ui is a library — it doesn't own a palette layout; a real app pushes its
// own via Screen.open(paletteColors). BUT this is the HEADLESS TEST platform:
// tests open a Window directly and never push a palette, so without a usable
// default every pen (Button/Panel/Label use bg=0, text=1, border=1/2) would
// resolve to the SAME colour and the whole UI would render as one flat block —
// the widgets paint, but invisibly. So seed the low pens with a real dark theme
// (0 bg, 1 text, 2 border, plus a few accents) so a headless render actually
// shows distinguishable widgets. The upper slots stay neutral grey; a real app
// still overwrites the whole table. (macos-arm keeps the all-grey placeholder.)
static const Uint32 default_palette[AM_UI_LINUX_SCREEN_PALETTE_SIZE] = {
    0xFF2D2D30, 0xFFD4D4D4, 0xFF808080, 0xFF007ACC,  //  0 bg   1 text  2 border 3 accent
    0xFF4EC95A, 0xFFE68A1A, 0xFF3F3F46, 0xFFFFFFFF,  //  4 green 5 orange 6 dkbrdr 7 white
    0xFF1E1E1E, 0xFF252526, 0xFF858585, 0xFF569CD6,  //  8-11 chrome/muted/blue
    0xFFDCDCAA, 0xFFC586C0, 0xFFCE9178, 0xFF4FC1FF,  // 12-15 syntax accents
    0xFF606060, 0xFF606060, 0xFF606060, 0xFF606060,
    0xFF606060, 0xFF606060, 0xFF606060, 0xFF606060,
    0xFF606060, 0xFF606060, 0xFF606060, 0xFF606060,
    0xFF606060, 0xFF606060, 0xFF606060, 0xFF606060,
    0xFF606060, 0xFF606060, 0xFF606060, 0xFF606060,
    0xFF606060, 0xFF606060, 0xFF606060, 0xFF606060,
    0xFF606060, 0xFF606060, 0xFF606060, 0xFF606060,
    0xFF606060, 0xFF606060, 0xFF606060, 0xFF606060,
    0xFF606060, 0xFF606060, 0xFF606060, 0xFF606060,
    0xFF606060, 0xFF606060, 0xFF606060, 0xFF606060,
    0xFF606060, 0xFF606060, 0xFF606060, 0xFF606060,
    0xFF606060, 0xFF606060, 0xFF606060, 0xFF606060,
};

static const Uint32 *g_palette = default_palette;
static int          g_palette_count = AM_UI_LINUX_SCREEN_PALETTE_SIZE;

const Uint32 *am_ui_linux_screen_palette(void)        { return g_palette; }
int           am_ui_linux_screen_palette_count(void)  { return g_palette_count; }

// The Screen's virtual-display surface + renderer, so a Window opened on this
// screen can borrow the renderer (composite onto the display) and the Screenshot
// test helper can read the composited pixels. NULL if not a screen / not opened.
SDL_Surface * am_ui_macsim_screen_surface(aobject *screen)
{
    if (screen == NULL) return NULL;
    Am_Ui_Screen_data *d = (Am_Ui_Screen_data *) __unwrap(screen)->object_properties.class_object_properties.object_data.value.custom_value;
    return (d != NULL) ? d->surface : NULL;
}

SDL_Renderer * am_ui_macsim_screen_renderer(aobject *screen)
{
    if (screen == NULL) return NULL;
    Am_Ui_Screen_data *d = (Am_Ui_Screen_data *) __unwrap(screen)->object_properties.class_object_properties.object_data.value.custom_value;
    return (d != NULL) ? d->renderer : NULL;
}

// ---------------------------------------------------------------------------
// Lifecycle
// ---------------------------------------------------------------------------

function_result Am_Ui_Screen__native_init_0(aobject *const this)
{
    function_result __result = { .has_return_value = false };
    __increase_reference_count(this);

    Am_Ui_Screen_data *data = (Am_Ui_Screen_data *) calloc(1, sizeof(Am_Ui_Screen_data));
    if (data != NULL) {
        for (int i = 0; i < AM_UI_LINUX_SCREEN_PALETTE_SIZE; i++) {
            data->palette[i] = default_palette[i];
        }
        data->display_w = 0;
        data->display_h = 0;
        __unwrap(this)->object_properties.class_object_properties.object_data.value.custom_value = data;
    }

    __decrease_reference_count(this);
    return __result;
}

function_result Am_Ui_Screen__native_mark_children_0(aobject *const this)
{
    function_result __result = { .has_return_value = false };
    (void) this;
    return __result;
}

function_result Am_Ui_Screen__native_release_0(aobject *const this)
{
    function_result __result = { .has_return_value = false };

    Am_Ui_Screen_data *data = (Am_Ui_Screen_data *) __unwrap(this)->object_properties.class_object_properties.object_data.value.custom_value;
    if (data != NULL) {
        if (g_palette == data->palette) {
            // We were the live palette source; revert to the static
            // default so any straggling paint after the Screen is
            // gone still resolves something.
            g_palette = default_palette;
            g_palette_count = AM_UI_LINUX_SCREEN_PALETTE_SIZE;
        }
        if (data->renderer != NULL) { SDL_DestroyRenderer(data->renderer); data->renderer = NULL; }
        if (data->surface  != NULL) { SDL_FreeSurface(data->surface);      data->surface  = NULL; }
        free(data);
        __unwrap(this)->object_properties.class_object_properties.object_data.value.custom_value = NULL;
    }

    return __result;
}

// ---------------------------------------------------------------------------
// open / close
//
// On AmigaOS this is OpenScreenTagList. On Linux it's a metadata cache:
// pull SDL_GetDisplayBounds(0) for the user's primary display so callers
// that ask getWidth / getHeight have something to layout against.
// SDL_Init(SDL_INIT_VIDEO) is invoked by Startup.c — by the time any
// AmLang code opens a Screen the subsystem is already up.
// ---------------------------------------------------------------------------

function_result Am_Ui_Screen_open_0(aobject *const this,
                                    int width, int height, int depth, int displayId,
                                    aobject *title, aobject *systemPens, aobject *paletteColors)
{
    function_result __result = { .has_return_value = false };
    __increase_reference_count(this);
    if (title != NULL)         __increase_reference_count(title);
    if (systemPens != NULL)    __increase_reference_count(systemPens);
    if (paletteColors != NULL) __increase_reference_count(paletteColors);

    Am_Ui_Screen_data *data = (Am_Ui_Screen_data *) __unwrap(this)->object_properties.class_object_properties.object_data.value.custom_value;
    if (data == NULL) goto __exit;

    // Headless (dummy video driver): no real display to query. Use a fixed
    // virtual screen so layout is deterministic.
    data->display_w = (width  > 0) ? width  : 1280;
    data->display_h = (height > 0) ? height : 768;
    (void) depth;
    (void) displayId;

    // Virtual-display framebuffer: an in-memory ARGB surface + software renderer
    // the size of the display. Windows opened ON this screen borrow this renderer
    // and composite onto this surface, so it holds the whole composited display
    // (headless: dummy video driver, no real display/window).
    SDL_setenv("SDL_VIDEODRIVER", "dummy", 1);
    if (!SDL_WasInit(SDL_INIT_VIDEO)) { SDL_Init(SDL_INIT_VIDEO); }
    if (data->surface == NULL) {
        data->surface = SDL_CreateRGBSurfaceWithFormat(0, data->display_w, data->display_h, 32, SDL_PIXELFORMAT_ARGB8888);
        if (data->surface != NULL) {
            data->renderer = SDL_CreateSoftwareRenderer(data->surface);
        }
        if (data->renderer != NULL) {
            // Clear to opaque black so an unrendered display reads as 0x000000,
            // not uninitialised garbage.
            SDL_SetRenderDrawColor(data->renderer, 0, 0, 0, 255);
            SDL_RenderClear(data->renderer);
            SDL_RenderPresent(data->renderer);
        }
    }

    // Seed this Screen's palette from the distinct default first, so a screen
    // opened WITHOUT an explicit palette (paletteColors == NULL) still resolves
    // pens to usable colours instead of the calloc'd all-zero (black) table —
    // g_palette is published from data->palette unconditionally below.
    for (int i = 0; i < AM_UI_LINUX_SCREEN_PALETTE_SIZE; i++) {
        data->palette[i] = default_palette[i];
    }

    // If the caller passed a palette colour array, copy it into the
    // Screen's palette table. AmigaOS reads this back to SetRGB32; we
    // just store it for paint-time lookup.
    if (paletteColors != NULL) {
        array_holder *ah = (array_holder *) &paletteColors[1];
        unsigned int *src = (unsigned int *) ah->array_data;
        int n = (int) ah->size;
        if (n > AM_UI_LINUX_SCREEN_PALETTE_SIZE) n = AM_UI_LINUX_SCREEN_PALETTE_SIZE;
        for (int i = 0; i < n; i++) {
            // AmLang sends 0x00RRGGBB; we store 0xFFRRGGBB so an SDL
            // SDL_SetRenderDrawColor at paint time gets a non-zero
            // alpha and actually draws.
            Uint32 c = src[i];
            if ((c & 0xFF000000u) == 0) c |= 0xFF000000u;
            data->palette[i] = c;
        }
    }
    // systemPens is the host-DRI pen INDEX array (UByte). On Linux
    // there's no host DRI so we ignore it — the IDE will overwrite
    // every chrome pen via setColor() anyway.
    (void) systemPens;
    (void) title;

    // Publish this Screen's palette as the global lookup. The next
    // Window opened will resolve pens against it.
    g_palette = data->palette;
    g_palette_count = AM_UI_LINUX_SCREEN_PALETTE_SIZE;

__exit:
    if (paletteColors != NULL) __decrease_reference_count(paletteColors);
    if (systemPens != NULL)    __decrease_reference_count(systemPens);
    if (title != NULL)         __decrease_reference_count(title);
    __decrease_reference_count(this);
    return __result;
}

function_result Am_Ui_Screen_close_0(aobject *const this)
{
    function_result __result = { .has_return_value = false };
    __increase_reference_count(this);
    // Nothing native to tear down — palette stays in the data struct
    // until _native_release_0 frees it. We deliberately don't reset
    // the global g_palette here in case a Window is still painting.
    __decrease_reference_count(this);
    return __result;
}

// ---------------------------------------------------------------------------
// Geometry accessors
// ---------------------------------------------------------------------------

function_result Am_Ui_Screen_getBarHeight_0(aobject *const this)
{
    function_result __result = { .has_return_value = true };
    __increase_reference_count(this);
    // WM owns the title bar — content area already excludes it.
    __result.return_value.value.ushort_value = (unsigned short) 0;
    __decrease_reference_count(this);
    return __result;
}

function_result Am_Ui_Screen_getWidth_0(aobject *const this)
{
    function_result __result = { .has_return_value = true };
    __increase_reference_count(this);
    Am_Ui_Screen_data *data = (Am_Ui_Screen_data *) __unwrap(this)->object_properties.class_object_properties.object_data.value.custom_value;
    __result.return_value.value.ushort_value = (unsigned short) (data ? data->display_w : 0);
    __decrease_reference_count(this);
    return __result;
}

function_result Am_Ui_Screen_getHeight_0(aobject *const this)
{
    function_result __result = { .has_return_value = true };
    __increase_reference_count(this);
    Am_Ui_Screen_data *data = (Am_Ui_Screen_data *) __unwrap(this)->object_properties.class_object_properties.object_data.value.custom_value;
    __result.return_value.value.ushort_value = (unsigned short) (data ? data->display_h : 0);
    __decrease_reference_count(this);
    return __result;
}

// ---------------------------------------------------------------------------
// Screen-mode metadata
// ---------------------------------------------------------------------------

function_result Am_Ui_Screen_bestModeId_0(int width, int height, int depth)
{
    function_result __result = { .has_return_value = true };
    (void) width; (void) height; (void) depth;
    // No mode enumeration on Linux WMs — always returns 0.
    __result.return_value.value.int_value = 0;
    return __result;
}
function_result Am_Ui_Screen_fillDefaultScreenMode_0(aobject *mode)
{
    function_result __result = { .has_return_value = false };
    if (mode != NULL) __increase_reference_count(mode);

    SDL_Rect bounds = { 0, 0, 1280, 768 };

    if (mode != NULL) {
        __unwrap(mode)->object_properties.class_object_properties.properties[Am_Ui_ScreenMode_P_width].nullable_value.value.int_value     = bounds.w;
        __unwrap(mode)->object_properties.class_object_properties.properties[Am_Ui_ScreenMode_P_height].nullable_value.value.int_value    = bounds.h;
        __unwrap(mode)->object_properties.class_object_properties.properties[Am_Ui_ScreenMode_P_depth].nullable_value.value.int_value     = 32;
        __unwrap(mode)->object_properties.class_object_properties.properties[Am_Ui_ScreenMode_P_displayId].nullable_value.value.int_value = 0;
    }

    if (mode != NULL) __decrease_reference_count(mode);
    return __result;
}

// ---------------------------------------------------------------------------
// Palette read / write
// ---------------------------------------------------------------------------

function_result Am_Ui_Screen_setColor_0(aobject *const this, int index, unsigned char r, unsigned char g, unsigned char b)
{
    function_result __result = { .has_return_value = false };
    __increase_reference_count(this);

    Am_Ui_Screen_data *data = (Am_Ui_Screen_data *) __unwrap(this)->object_properties.class_object_properties.object_data.value.custom_value;
    if (data != NULL && index >= 0 && index < AM_UI_LINUX_SCREEN_PALETTE_SIZE) {
        data->palette[index] = 0xFF000000u
                             | ((Uint32) r << 16)
                             | ((Uint32) g << 8)
                             |  (Uint32) b;
    }

    __decrease_reference_count(this);
    return __result;
}

function_result Am_Ui_Screen_copyHostPens_0(aobject *const this, int count)
{
    function_result __result = { .has_return_value = false };
    __increase_reference_count(this);

    Am_Ui_Screen_data *data = (Am_Ui_Screen_data *) __unwrap(this)->object_properties.class_object_properties.object_data.value.custom_value;
    if (data != NULL && count > 0) {
        if (count > AM_UI_LINUX_SCREEN_PALETTE_SIZE) count = AM_UI_LINUX_SCREEN_PALETTE_SIZE;
        for (int i = 0; i < count; i++) {
            data->palette[i] = default_palette[i];
        }
    }

    __decrease_reference_count(this);
    return __result;
}

function_result Am_Ui_Screen_fillHostPaletteColors_0(aobject *out, int count)
{
    function_result __result = { .has_return_value = false };
    if (out != NULL) __increase_reference_count(out);

    if (out == NULL || count <= 0) goto __exit;

    array_holder *ah = (array_holder *) &out[1];
    unsigned int *dst = (unsigned int *) ah->array_data;
    int cap = (int) ah->size;
    if (count > cap) count = cap;
    if (count > AM_UI_LINUX_SCREEN_PALETTE_SIZE) count = AM_UI_LINUX_SCREEN_PALETTE_SIZE;

    for (int i = 0; i < count; i++) {
        // AmLang side expects 0x00RRGGBB on this read path (see
        // Program.aml — it copies these into Palette.colors).
        dst[i] = default_palette[i] & 0x00FFFFFFu;
    }

__exit:
    if (out != NULL) __decrease_reference_count(out);
    return __result;
}

function_result Am_Ui_Screen_fillHostDrawInfoPens_0(aobject *out, int count)
{
    function_result __result = { .has_return_value = false };
    if (out != NULL) __increase_reference_count(out);

    if (out == NULL || count <= 0) goto __exit;

    array_holder *ah = (array_holder *) &out[1];
    unsigned char *dst = (unsigned char *) ah->array_data;
    int cap = (int) ah->size;
    if (count > cap) count = cap;

    // Identity mapping — pen role i = palette index i. AmigaOS samples
    // the host DRI here so a new screen inherits the user's Workbench
    // pen role mapping; on Linux there's no role-mapping concept, so
    // we hand back 0..count-1 and let the IDE chrome's per-role
    // assignments in Program.buildPalette do the real work.
    for (int i = 0; i < count; i++) {
        dst[i] = (unsigned char) i;
    }

__exit:
    if (out != NULL) __decrease_reference_count(out);
    return __result;
}

#endif
