
#include "Panel.h"
#include "math.h"

// Ported for the Vircon32 dialect - see Panel.h's own header comment for
// the `init_panel` signature change, and App.c's for why. Further notes:
//  - No ternary operator on this platform - every `cond ? a : b` became an
//    if/else (`set`/`reverse_h`/`reverse_v`).
//  - `cosf`/`sinf` -> `cos`/`sin` (this platform's math.h has only one
//    floating type).
//  - `init_panel` no longer does ANY drawing at all (no `pushContext`/
//    `drawBitmap`/`drawRect`) - it just stores the two already-correct
//    bitmaps (`_back` = the picture, pre-registered as a sub-region of the
//    level's background texture; `_base` = the panel's back-side graphic).
//    The 1px black + 1px white border upstream baked into the picture
//    bitmap itself (via the same pushContext block) is now drawn LIVE, as
//    a plain on-screen overlay, in `draw_panel` right after the picture is
//    drawn - functionally identical (the border position never changes,
//    and was always drawn together with the picture anyway), and it's a
//    completely ordinary (non-pushed) `drawRect` call, which already works
//    for real on this platform.
//  - `quit_panel` no longer frees `bmp[0]` - it's a table-owned bitmap now
//    (borrowed from `getTableBitmap`, see Panel.h), not a per-panel heap
//    allocation upstream's `cut_bitmap` used to hand out. Freeing it would
//    corrupt the shared table (same "caller never owns this pointer"
//    contract already established for every other `getTableBitmap` use in
//    this project, e.g. `games/waternet/src/cursor.c`).

/*******************************************
    初期化
			引数	_x, _y = 位置
					_back  = 絵ビットマップ（既に切り出し済み）
					_base  = 下地ビットマップ
 *******************************************/
void	init_panel(Panel* this, int _x, int _y, LCDBitmap* _back, LCDBitmap* _base)
{
	this->x = _x;
	this->y = _y;
	this->bmp[0] = _back;				// 絵
	this->bmp[1] = _base;				// 下地
}

/**********
    終了
 **********/
void	quit_panel(Panel* this)
{
	this->bmp[0] = NULL;
}

/***********************************
    表裏設定
			引数	_side = TRUE ：表
					      = FALSE：裏
			戻り値	表裏
 ***********************************/
bool	set(Panel* this, bool _side)
{
	if ( _side ) {
		this->side = 0;
	}
	else {
		this->side = 2;
	}
	this->cnt  = 0;
	return	_side;
}


/**************************
    稼働
			戻り値	稼働中か
 **************************/
bool	update_panel(Panel* this)
{
	if ( this->cnt > 0 ) {
		this->cnt--;
		return	true;
	}
	return	false;
}

/**********
    反転
 **********/
void	reverse_h(Panel* this)
{
	if ( this->side < 2 ) {
		this->side = 2;
	}
	else {
		this->side = 0;
	}
	this->cnt  = 12;
}

void	reverse_v(Panel* this)
{
	if ( this->side < 2 ) {
		this->side = 3;
	}
	else {
		this->side = 1;
	}
	this->cnt  = 12;
}


/**********
    描画
 **********/
void	draw_panel(Panel* this)
{
	float	_sx = 1.0, _sy = 1.0;

	if ( (this->cnt > 0) || (this->side >= 2) ) {				// 下地
		gfx->drawBitmap(this->bmp[1], this->x, this->y, kBitmapUnflipped);
	}
	switch ( this->side ) {
	  case 0 :					// 表
		if ( this->cnt > 0 ) {
			_sx = cos(this->cnt*M_PI/24);
		}
		break;

	  case 1 :					// 表
		if ( this->cnt > 0 ) {
			_sy = cos(this->cnt*M_PI/24);
		}
		break;

	  case 2 :					// 裏
		if ( this->cnt > 0 ) {
			_sx = sin(this->cnt*M_PI/24);
		}
		else {
			return;
		}
		break;

	  case 3 :					// 裏
		if ( this->cnt > 0 ) {
			// upstream bug, fixed here (not a port issue - this divisor was
			// already /48 in the original source): every OTHER case here
			// pairs a "reveal" and "hide" for the same axis using the SAME
			// divisor (case 0/2, horizontal, both /24) - case 1 (vertical
			// reveal) also uses /24, so case 3 (vertical hide) should too,
			// but used /48 instead. At cnt=12 (the very first animation
			// frame), sin(12*PI/24)=1.0 (case 2's correct "starts at full
			// scale") vs sin(12*PI/48)=0.707 (case 3's actual behavior) -
			// a vertical hide transition visibly SNAPPED to 70% scale on
			// its first frame instead of starting smoothly at 100%, then
			// eased the rest of the way to 0 over the remaining 12 frames.
			// Whether a flip looked broken depended on which move
			// DIRECTION triggered it (vertical hides only), which in turn
			// depends on the random level's mix of horizontal/vertical
			// moves - different per level/background, matching reports
			// that it looked fine on some backgrounds and not others.
			_sy = sin(this->cnt*M_PI/24);
		}
		else {
			return;
		}
		break;
	}

	if ( (_sx == 1.0) && (_sy == 1.0) ) {						// 絵
		gfx->drawBitmap(this->bmp[0], this->x, this->y, kBitmapUnflipped);
	}
	else {														// 回転中
		gfx->drawScaledBitmap(this->bmp[0], this->x + (int)((1.0 - _sx)*PANEL_W/2), this->y + (int)((1.0 - _sy)*PANEL_H/2), _sx, _sy);
	}

	// 枠 (upstream baked this into the picture bitmap itself via
	// pushContext - drawn live here instead, see this file's own header
	// comment)
	gfx->drawRect(this->x, this->y, PANEL_W - 1, PANEL_H - 1, kColorBlack);
	gfx->drawRect(this->x, this->y, PANEL_W, PANEL_H, kColorWhite);
}
