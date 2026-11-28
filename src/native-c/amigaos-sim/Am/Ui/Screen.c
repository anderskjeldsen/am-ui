#include <libc/core.h>
#include <Am/Ui/Screen.h>
#include <amigaos-sim/Am/Ui/Screen.h>
#include <Am/Lang/ClassRef.h>
#include <Am/Lang/Object.h>
#include <Am/Lang/Int.h>
#include <libc/core_inline_functions.h>
#include <amigaos-sim/headless_painter.h>

function_result Am_Ui_Screen__native_init_0(aobject * const this)
{
	function_result __result = { .has_return_value = false };
	bool __returning = false;
	if (this != NULL) {
		__increase_reference_count(this);
	}
__exit: ;
	if (this != NULL) {
		__decrease_reference_count(this);
	}
	return __result;
}

function_result Am_Ui_Screen__native_release_0(aobject * const this)
{
	function_result __result = { .has_return_value = false };
	bool __returning = false;
__exit: ;
	return __result;
}

function_result Am_Ui_Screen__native_mark_children_0(aobject * const this)
{
	function_result __result = { .has_return_value = false };
	bool __returning = false;
__exit: ;
	return __result;
}

function_result Am_Ui_Screen_open_0(aobject * const this, int width, int height, int depth, int displayId, aobject * title, aobject * systemPens, aobject * paletteColors)
{
	function_result __result = { .has_return_value = false };
	bool __returning = false;
	if (this != NULL) {
		__increase_reference_count(this);
	}
__exit: ;
	if (this != NULL) {
		__decrease_reference_count(this);
	}
	return __result;
}

function_result Am_Ui_Screen_close_0(aobject * const this)
{
	function_result __result = { .has_return_value = false };
	bool __returning = false;
	if (this != NULL) {
		__increase_reference_count(this);
	}
__exit: ;
	if (this != NULL) {
		__decrease_reference_count(this);
	}
	return __result;
}

// ---- stubs for the rest of Screen's natives (the sim has no real screen;
// sizes report the headless buffer) ----

function_result Am_Ui_Screen_getBarHeight_0(aobject * const this)
{
	function_result __result = { .has_return_value = true };
	(void)this;
	__result.return_value.value.ushort_value = 0;
	return __result;
}

function_result Am_Ui_Screen_getWidth_0(aobject * const this)
{
	function_result __result = { .has_return_value = true };
	(void)this;
	__result.return_value.value.ushort_value = HEADLESS_SCREEN_WIDTH;
	return __result;
}

function_result Am_Ui_Screen_getHeight_0(aobject * const this)
{
	function_result __result = { .has_return_value = true };
	(void)this;
	__result.return_value.value.ushort_value = HEADLESS_SCREEN_HEIGHT;
	return __result;
}

function_result Am_Ui_Screen_bestModeId_0(int width, int height, int depth)
{
	function_result __result = { .has_return_value = true };
	(void)width; (void)height; (void)depth;
	__result.return_value.value.int_value = 0;
	return __result;
}

function_result Am_Ui_Screen_fillDefaultScreenMode_0(aobject * mode)
{
	function_result __result = { .has_return_value = false };
	(void)mode;
	return __result;
}

function_result Am_Ui_Screen_setColor_0(aobject * const this, int index, unsigned char r, unsigned char g, unsigned char b)
{
	function_result __result = { .has_return_value = false };
	(void)this; (void)index; (void)r; (void)g; (void)b;
	return __result;
}

function_result Am_Ui_Screen_copyHostPens_0(aobject * const this, int count)
{
	function_result __result = { .has_return_value = false };
	(void)this; (void)count;
	return __result;
}

function_result Am_Ui_Screen_fillHostPaletteColors_0(aobject * out, int count)
{
	function_result __result = { .has_return_value = false };
	(void)out; (void)count;
	return __result;
}

function_result Am_Ui_Screen_fillHostDrawInfoPens_0(aobject * out, int count)
{
	function_result __result = { .has_return_value = false };
	(void)out; (void)count;
	return __result;
}
