#include <libc/core.h>
#include <Am/Ui/Bitmap.h>
#include <amigaos-sim/Am/Ui/Bitmap.h>
#include <Am/Lang/ClassRef.h>
#include <Am/Lang/Object.h>
#include <Am/Lang/UShort.h>
#include <Am/Ui/BitmapPixelFormat.h>
#include <Am/Ui/Window.h>
#include <Am/Imaging/Image.h>
#include <libc/core_inline_functions.h>

#include <amigaos-sim/headless_painter.h>

function_result Am_Ui_Bitmap__native_init_0(aobject * const this)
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

function_result Am_Ui_Bitmap__native_release_0(aobject * const this)
{
	function_result __result = { .has_return_value = false };
	bool __returning = false;
	headless_screen_t *s = headless_screen_for_bitmap(this);
	if (s != NULL) {
		headless_screen_free(s);
		__unwrap(this)->object_properties.class_object_properties.object_data.value.custom_value = NULL;
	}
__exit: ;
	return __result;
}

function_result Am_Ui_Bitmap__native_mark_children_0(aobject * const this)
{
	function_result __result = { .has_return_value = false };
	bool __returning = false;
__exit: ;
	return __result;
}

function_result Am_Ui_Bitmap_createEmpty_0(aobject * const this, unsigned short width, unsigned short height, aobject * window)
{
	function_result __result = { .has_return_value = false };
	bool __returning = false;
	if (this != NULL) {
		__increase_reference_count(this);
	}
	if (window != NULL) {
		__increase_reference_count(window);
	}
	// The window's offscreen buffer is a Bitmap: back it with a headless
	// byte buffer so LayerGraphics can paint into it and blitBitmapRect
	// can copy it to the window.
	if (this != NULL) {
		__unwrap(this)->object_properties.class_object_properties.object_data.value.custom_value = headless_screen_alloc(width, height);
		__unwrap(this)->object_properties.class_object_properties.properties[Am_Ui_Bitmap_P_width].nullable_value.value.ushort_value = width;
		__unwrap(this)->object_properties.class_object_properties.properties[Am_Ui_Bitmap_P_height].nullable_value.value.ushort_value = height;
		__unwrap(this)->object_properties.class_object_properties.properties[Am_Ui_Bitmap_P_pixelFormat].nullable_value.value.int_value = 1; /* BitmapPixelFormat.ZRGB */
	}
__exit: ;
	if (this != NULL) {
		__decrease_reference_count(this);
	}
	if (window != NULL) {
		__decrease_reference_count(window);
	}
	return __result;
}

function_result Am_Ui_Bitmap_createFromImage_0(aobject * const this, aobject * image, aobject * window)
{
	function_result __result = { .has_return_value = false };
	bool __returning = false;
	if (this != NULL) {
		__increase_reference_count(this);
	}
	if (image != NULL) {
		__increase_reference_count(image);
	}
	if (window != NULL) {
		__increase_reference_count(window);
	}
__exit: ;
	if (this != NULL) {
		__decrease_reference_count(this);
	}
	if (image != NULL) {
		__decrease_reference_count(image);
	}
	if (window != NULL) {
		__decrease_reference_count(window);
	}
	return __result;
}

function_result Am_Ui_Bitmap_createFromImageWithMask_0(aobject * const this, aobject * image, aobject * window)
{
	function_result __result = { .has_return_value = false };
	(void)this; (void)image; (void)window;
	return __result;
}
