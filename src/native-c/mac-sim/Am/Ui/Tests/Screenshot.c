// mac-sim native impl of Am.Ui.Tests.Screenshot: reads the SCREEN's composited
// virtual-display surface (see mac-sim Screen.c / Window.c). The Screen owns the
// framebuffer; windows blit onto it in am_ui_macsim_render_now.

#include <libc/core.h>
#include <Am/Ui/Tests/Screenshot.h>
#include <mac-sim/Am/Ui/Window.h>
#include <mac-sim/Am/Ui/Screen.h>
#include <Am/Lang/String.h>
#include <Am/Lang/UInt.h>

#include <SDL2/SDL.h>
#include <stdio.h>
#include <libc/core_inline_functions.h>

function_result Am_Ui_Tests_Screenshot__native_init_0(aobject * const this)
{
    function_result __result = { .has_return_value = false };
    if (this != NULL) __increase_reference_count(this);
    if (this != NULL) __decrease_reference_count(this);
    return __result;
}

function_result Am_Ui_Tests_Screenshot__native_release_0(aobject * const this)
{
    function_result __result = { .has_return_value = false };
    return __result;
}

function_result Am_Ui_Tests_Screenshot__native_mark_children_0(aobject * const this)
{
    function_result __result = { .has_return_value = false };
    return __result;
}

function_result Am_Ui_Tests_Screenshot_renderNow_0(aobject *window)
{
    function_result __result = { .has_return_value = false };
    if (window != NULL) __increase_reference_count(window);
    am_ui_macsim_render_now(window);
    if (window != NULL) __decrease_reference_count(window);
    return __result;
}

function_result Am_Ui_Tests_Screenshot_getPixelARGB_0(aobject *screen, short x, short y)
{
    function_result __result = { .has_return_value = true };
    if (screen != NULL) __increase_reference_count(screen);

    unsigned int argb = 0;
    SDL_Surface *s = am_ui_macsim_screen_surface(screen);
    if (s != NULL && x >= 0 && y >= 0 && x < s->w && y < s->h) {
        Uint32 *px = (Uint32 *)((Uint8 *)s->pixels + (int)y * s->pitch + (int)x * 4);
        argb = (unsigned int) *px;
    }

    __result.return_value.value.uint_value = argb;
    if (screen != NULL) __decrease_reference_count(screen);
    return __result;
}

function_result Am_Ui_Tests_Screenshot_dumpTga_0(aobject *screen, aobject *path)
{
    function_result __result = { .has_return_value = true };
    if (screen != NULL) __increase_reference_count(screen);
    if (path != NULL)   __increase_reference_count(path);

    bool ok = false;
    SDL_Surface *s = am_ui_macsim_screen_surface(screen);
    string_holder *ph = (path != NULL)
        ? (string_holder *) __unwrap(path)->object_properties.class_object_properties.object_data.value.custom_value
        : NULL;

    if (s != NULL && ph != NULL && ph->string_value != NULL) {
        FILE *f = fopen(ph->string_value, "wb");
        if (f != NULL) {
            int w = s->w, h = s->h;
            unsigned char hdr[18] = { 0 };
            hdr[2]  = 2;                        // uncompressed true-color
            hdr[12] = (unsigned char)(w & 0xFF);
            hdr[13] = (unsigned char)((w >> 8) & 0xFF);
            hdr[14] = (unsigned char)(h & 0xFF);
            hdr[15] = (unsigned char)((h >> 8) & 0xFF);
            hdr[16] = 32;                       // bits per pixel
            hdr[17] = 0x28;                     // top-left origin + 8 alpha bits
            fwrite(hdr, 1, 18, f);
            for (int yy = 0; yy < h; yy++) {
                Uint32 *row = (Uint32 *)((Uint8 *)s->pixels + yy * s->pitch);
                for (int xx = 0; xx < w; xx++) {
                    Uint32 c = row[xx];         // 0xAARRGGBB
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
    if (screen != NULL) __decrease_reference_count(screen);
    return __result;
}
