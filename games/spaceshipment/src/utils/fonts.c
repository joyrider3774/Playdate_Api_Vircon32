//
//  fonts.c
//
#include "fonts.h"
#include "pd_pointer.h"

LCDFont* g_fullCircleFont = NULL;
LCDFont* g_fullCircle2xFont = NULL;

LCDFont* loadFontAtPath(int* path)
{
	int* outErr = NULL;
	return gfx->loadFont(path, &outErr);
}

LCDFont* getFullCircleFont(void)
{
	if (g_fullCircleFont == NULL) g_fullCircleFont = loadFontAtPath("fonts/full-circle");
	return g_fullCircleFont;
}

LCDFont* getFullCircle2xFont(void)
{
	if (g_fullCircle2xFont == NULL) g_fullCircle2xFont = loadFontAtPath("fonts/full-circle-2x");
	return g_fullCircle2xFont;
}
