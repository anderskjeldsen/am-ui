// mac-sim native impl of the test-only Am.Ui.Tests.Framebuffer accessor.
// Reads the headless Window's in-memory ARGB surface (see mac-sim Window.c).

#include <libc/core.h>
#include <Am/Ui/Tests/Framebuffer.h>
#include <mac-sim/Am/Ui/Window.h>
#include <Am/Lang/String.h>
#include <Am/Lang/UInt.h>

#include <SDL2/SDL.h>
#include <stdio.h>
#include <libc/core_inline_functions.h>

static Am_Ui_Window_data * fb_win_data(aobject *window)
{
    if (window == NULL) return NULL;
    return (Am_Ui_Window_data *) __unwrap(window)->object_properties.class_object_properties.object_data.value.custom_value;
}

// Ensure the software renderer's queued ops are materialised into the surface.
static void fb_flush(Am_Ui_Window_data *d)
{
    if (d != NULL && d->renderer != NULL) {
        SDL_RenderPresent(d->renderer);
    }
}

// Native lifecycle hooks. Framebuffer is a static-only accessor with no instance
// state, so these are no-ops (every native class must still define them — the
// generated dispatch tables reference them).
function_result Am_Ui_Tests_Framebuffer__native_init_0(aobject * const this)
{
    function_result __result = { .has_return_value = false };
    if (this != NULL) __increase_reference_count(this);
    if (this != NULL) __decrease_reference_count(this);
    return __result;
}

function_result Am_Ui_Tests_Framebuffer__native_release_0(aobject * const this)
{
    function_result __result = { .has_return_value = false };
    return __result;
}

function_result Am_Ui_Tests_Framebuffer__native_mark_children_0(aobject * const this)
{
    function_result __result = { .has_return_value = false };
    return __result;
}

// Force a synchronous paint of the window's current view tree into the surface.
// Call once after layout()/repaint(), before reading pixels or dumping.
function_result Am_Ui_Tests_Framebuffer_renderNow_0(aobject *window)
{
    function_result __result = { .has_return_value = false };
    if (window != NULL) __increase_reference_count(window);
    am_ui_macsim_render_now(window);
    if (window != NULL) __decrease_reference_count(window);
    return __result;
}

function_result Am_Ui_Tests_Framebuffer_getPixelARGB_0(aobject *window, short x, short y)
{
    function_result __result = { .has_return_value = true };
    if (window != NULL) __increase_reference_count(window);

    unsigned int argb = 0;
    Am_Ui_Window_data *d = fb_win_data(window);
    if (d != NULL && d->surface != NULL) {
        SDL_Surface *s = d->surface;
        if (x >= 0 && y >= 0 && x < s->w && y < s->h) {
            fb_flush(d);
            Uint32 *px = (Uint32 *)((Uint8 *)s->pixels + (int)y * s->pitch + (int)x * 4);
            argb = (unsigned int) *px;
        }
    }

    __result.return_value.value.uint_value = argb;
    if (window != NULL) __decrease_reference_count(window);
    return __result;
}

function_result Am_Ui_Tests_Framebuffer_dumpTga_0(aobject *window, aobject *path)
{
    function_result __result = { .has_return_value = true };
    if (window != NULL) __increase_reference_count(window);
    if (path != NULL)   __increase_reference_count(path);

    bool ok = false;
    Am_Ui_Window_data *d = fb_win_data(window);
    string_holder *ph = (path != NULL)
        ? (string_holder *) __unwrap(path)->object_properties.class_object_properties.object_data.value.custom_value
        : NULL;

    if (d != NULL && d->surface != NULL && ph != NULL && ph->string_value != NULL) {
        fb_flush(d);
        SDL_Surface *s = d->surface;
        FILE *f = fopen(ph->string_value, "wb");
        if (f != NULL) {
            int w = s->w, h = s->h;
            // Uncompressed 32-bit TGA, top-left origin, 8-bit alpha.
            unsigned char hdr[18] = { 0 };
            hdr[2]  = 2;                       // uncompressed true-color
            hdr[12] = (unsigned char)(w & 0xFF);
            hdr[13] = (unsigned char)((w >> 8) & 0xFF);
            hdr[14] = (unsigned char)(h & 0xFF);
            hdr[15] = (unsigned char)((h >> 8) & 0xFF);
            hdr[16] = 32;                      // bits per pixel
            hdr[17] = 0x28;                    // top-left origin (0x20) + 8 alpha bits (0x08)
            fwrite(hdr, 1, 18, f);
            for (int yy = 0; yy < h; yy++) {
                Uint32 *row = (Uint32 *)((Uint8 *)s->pixels + yy * s->pitch);
                for (int xx = 0; xx < w; xx++) {
                    Uint32 c = row[xx];        // 0xAARRGGBB
                    unsigned char bgra[4] = {
                        (unsigned char)(c),         // B
                        (unsigned char)(c >> 8),    // G
                        (unsigned char)(c >> 16),   // R
                        (unsigned char)(c >> 24)    // A
                    };
                    fwrite(bgra, 1, 4, f);
                }
            }
            fclose(f);
            ok = true;
        }
    }

    __result.return_value.value.bool_value = ok;
    if (path != NULL)   __decrease_reference_count(path);
    if (window != NULL) __decrease_reference_count(window);
    return __result;
}
