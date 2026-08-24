// Portable libc stub for the test-only Am.Ui.Tests.Screenshot accessor. The real
// implementation (reading the mac-sim Screen's virtual-display surface) exists
// only on mac-sim; this links the shared test build everywhere. ScreenshotRenderTest
// is gated to mac-sim, so these stubs are never exercised by an assertion.

#include <libc/core.h>
#include <Am/Ui/Tests/Screenshot.h>
#include <libc/Am/Ui/Tests/Screenshot.h>
#include <Am/Lang/String.h>
#include <Am/Lang/UInt.h>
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
    if (window != NULL) __decrease_reference_count(window);
    return __result;
}

function_result Am_Ui_Tests_Screenshot_getPixelARGB_0(aobject *screen, short x, short y)
{
    function_result __result = { .has_return_value = true };
    if (screen != NULL) __increase_reference_count(screen);
    (void) x; (void) y;
    __result.return_value.value.uint_value = 0;
    if (screen != NULL) __decrease_reference_count(screen);
    return __result;
}

function_result Am_Ui_Tests_Screenshot_dumpTga_0(aobject *screen, aobject *path)
{
    function_result __result = { .has_return_value = true };
    if (screen != NULL) __increase_reference_count(screen);
    if (path != NULL)   __increase_reference_count(path);
    __result.return_value.value.bool_value = false;
    if (path != NULL)   __decrease_reference_count(path);
    if (screen != NULL) __decrease_reference_count(screen);
    return __result;
}
