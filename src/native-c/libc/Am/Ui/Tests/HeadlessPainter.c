// Portable libc stub for the test-only HeadlessPainter accessor.
//
// HeadlessPainter has a real implementation only on `amigaos-sim` (which backs
// each Window with a 150x100 pen-index buffer). But HeadlessPainterTest is a
// plain test class, so it is compiled into EVERY test build regardless of the
// target platform. Without a libc-level definition the test binary fails to link
// on any other libc-derived platform (linux-x64, macos-arm, mac-sim). This stub
// provides that definition: it reports every pixel as untouched (0), which keeps
// the test's "outside the widget == 0" assertion valid on platforms that don't
// carry the pen-index simulator. `amigaos-sim` still wins (deepest match) and
// uses its real buffer-backed implementation.

#include <libc/core.h>
#include <Am/Ui/Tests/HeadlessPainter.h>
#include <libc/Am/Ui/Tests/HeadlessPainter.h>
#include <Am/Lang/UByte.h>
#include <libc/core_inline_functions.h>

function_result Am_Ui_Tests_HeadlessPainter__native_init_0(aobject * const this)
{
    function_result __result = { .has_return_value = false };
    if (this != NULL) __increase_reference_count(this);
    if (this != NULL) __decrease_reference_count(this);
    return __result;
}

function_result Am_Ui_Tests_HeadlessPainter__native_release_0(aobject * const this)
{
    function_result __result = { .has_return_value = false };
    return __result;
}

function_result Am_Ui_Tests_HeadlessPainter__native_mark_children_0(aobject * const this)
{
    function_result __result = { .has_return_value = false };
    return __result;
}

function_result Am_Ui_Tests_HeadlessPainter_getPixelAt_0(aobject *window, short x, short y)
{
    function_result __result = { .has_return_value = true };
    if (window != NULL) __increase_reference_count(window);
    (void) x; (void) y;
    // No pen-index simulator on this platform: report untouched.
    __result.return_value.value.uchar_value = 0;
    if (window != NULL) __decrease_reference_count(window);
    return __result;
}

function_result Am_Ui_Tests_HeadlessPainter_clear_0(aobject *window)
{
    function_result __result = { .has_return_value = false };
    if (window != NULL) __increase_reference_count(window);
    if (window != NULL) __decrease_reference_count(window);
    return __result;
}
