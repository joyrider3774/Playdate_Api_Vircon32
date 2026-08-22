//
// alerts.c
//
#include "alerts.h"
#include "animation.h"
#include "pd_pointer.h"
#include "rensutils.h"
#include "transitions.h"

Animation alertArriveAnimation = newAnimation(7, 0.0005);
Animation alertLeaveAnimation = newAnimation(3, 0.01);
AlertType currentAlertType = kAlertNone;

bool g_hasLeftThisTransition = false;

LCDBitmap* alertWonImage = NULL;
LCDBitmap* alertDiedImage = NULL;

/// @brief Start and tick `alertLeaveAnimation` such that it starts the animation when a scene transition begins.
///	Returns an adjusted version of `alertLeaveAnimation.t` which is 0 when the animation should not be playing
float animateAlertLeave(void)
{
	tickAnimation(&alertLeaveAnimation);

	if (isTransitioning()) {
		if (!g_hasLeftThisTransition) {
			g_hasLeftThisTransition = true;
			startAnimation(&alertLeaveAnimation);
		}
		return alertLeaveAnimation.t;
	} else {
		g_hasLeftThisTransition = false;
		return 0.0;
	}
}

// Public functions

void spawnAlert(AlertType alertType)
{
	if (isTransitioning()) { // dont spawn an alert if the game is currently transitioning
		return;
	}

	currentAlertType = alertType;
	startAnimation(&alertArriveAnimation);
}

void removeAlert(void) { currentAlertType = kAlertNone; }

void drawCurrentAlert(void)
{
	LCDBitmap* alertImage = NULL;
	if (currentAlertType == kAlertWon) {
		lazyLoadImageAtPath(alertWonImage, "images/hints/alert_won.png");
		alertImage = alertWonImage;
	} else if (currentAlertType == kAlertDied) {
		lazyLoadImageAtPath(alertDiedImage, "images/hints/alert_died.png");
		alertImage = alertDiedImage;
	} else {
		return;
	}

	tickAnimation(&alertArriveAnimation);

	int alertWidth, alertHeight;
	gfx->getBitmapData(alertImage, &alertWidth, &alertHeight, NULL, NULL, NULL);

	int centerX = LCD_COLUMNS - alertArriveAnimation.t * (LCD_COLUMNS + alertWidth) / 2;

	centerX -= animateAlertLeave() * (LCD_COLUMNS + alertWidth) / 2;

	gfx->drawBitmap(alertImage, centerX, (LCD_ROWS - alertHeight) / 2, kBitmapUnflipped);
}
