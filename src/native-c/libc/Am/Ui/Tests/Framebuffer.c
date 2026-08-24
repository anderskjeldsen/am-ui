// Portable libc stub for the test-only Framebuffer accessor.
//
// Framebuffer has a real implementation only on `mac-sim` (which reads the
// headless SDL surface behind the Window). FramebufferRenderTest is a plain test
// class though, so it is compiled into EVERY test build. Without a libc-level
// definition the test binary fails to link on other libc-derived platforms
// (linux-x64, macos-arm, amigaos-sim). This stub links but does nothing: it
// reports no surface. FramebufferRenderTest is gated to run only on mac-sim, so
// these stubs are never exercised by an assertion.

#include <libc/core.h>
#include <Am/Ui/Tests/Framebuffer.h>
#include <libc/Am/Ui/Tests/Framebuffer.h>
#include <Am/Lang/String.h>
#include <Am/Lang/UInt.h>
#include <libc/core_inline_functions.h>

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

function_result Am_Ui_Tests_Framebuffer_renderNow_0(aobject *window)
{
    function_result __result = { .has_return_value = false };
    if (window != NULL) __increase_reference_count(window);
    if (window != NULL) __decrease_reference_count(window);
    return __result;
}

function_result Am_Ui_Tests_Framebuffer_getPixelARGB_0(aobject *window, short x, short y)
{
    function_result __result = { .has_return_value = true };
    if (window != NULL) __increase_reference_count(window);
    (void) x; (void) y;
    __result.return_value.value.uint_value = 0;
    if (window != NULL) __decrease_reference_count(window);
    return __result;
}

function_result Am_Ui_Tests_Framebuffer_dumpTga_0(aobject *window, aobject *path)
{
    function_result __result = { .has_return_value = true };
    if (window != NULL) __increase_reference_count(window);
    if (path != NULL)   __increase_reference_count(path);
    __result.return_value.value.bool_value = false;
    if (path != NULL)   __decrease_reference_count(path);
    if (window != NULL) __decrease_reference_count(window);
    return __result;
}
