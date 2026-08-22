//
//  rensutils.c
//
#include "rensutils.h"
#include "pd_pointer.h"

int[2] ICON_A_STR;
int[2] ICON_POUND_STR;

void setupRensUtils(void)
{
	ICON_A_STR[0] = 127;
	ICON_A_STR[1] = 0;
	ICON_POUND_STR[0] = 127;
	ICON_POUND_STR[1] = 0;
}

float rad2deg(float radians) { return radians * 180.0 / PI; }

float deg2rad(float degrees) { return degrees * PI / 180.0; }

void clamp(int* value, int min, int max)
{
	if (*value < min) {
		*value = min;
	}
	if (*value > max) {
		*value = max;
	}
}

void clampf(float* value, float min, float max)
{
	if (*value < min) {
		*value = min;
	}
	if (*value > max) {
		*value = max;
	}
}

int remEuclid(int a, int b)
{
	int r = a % b;
	if (r < 0) return r + b;
	return r;
}

// Private
bool ccw(int ax, int ay, int bx, int by, int cx, int cy) { return (cy - ay) * (bx - ax) > (by - ay) * (cx - ax); }

bool linesIntersect(int ax, int ay, int bx, int by, int cx, int cy, int dx, int dy)
{
	return ccw(ax, ay, cx, cy, dx, dy) != ccw(bx, by, cx, cy, dx, dy) &&
		   ccw(ax, ay, bx, by, cx, cy) != ccw(ax, ay, bx, by, dx, dy);
}

bool lineIntersectsRect(int x1, int y1, int x2, int y2, int rx1, int ry1, int rx2, int ry2)
{
	return linesIntersect(x1, y1, x2, y2, rx1, ry1, rx2, ry1) || linesIntersect(x1, y1, x2, y2, rx2, ry1, rx2, ry2) ||
		   linesIntersect(x1, y1, x2, y2, rx2, ry2, rx1, ry2) || linesIntersect(x1, y1, x2, y2, rx1, ry2, rx1, ry1);
}

LCDBitmap* loadImageAtPath(int* path)
{
	int* outErr = NULL;
	LCDBitmap* img = gfx->loadBitmap(path, &outErr);
	return img;
}
LCDBitmapTable* loadSpritesheetAtPath(int* path)
{
	int* outErr = NULL;
	LCDBitmapTable* img = gfx->loadBitmapTable(path, &outErr);
	return img;
}

bool isPosOnScreen(int x, int y) { return x >= 0 && x < LCD_COLUMNS && y >= 0 && y < LCD_ROWS; }

int numPlaces(int n)
{
	if (n == 0) return 1;
	// no log10() on this dialect's math.h - derive it from log() directly
	return floor(log(abs(n)) / log(10.0)) + 1;
}

float lerp(int start, int end, float ratio) { return end * ratio + start * (1.0 - ratio); }
