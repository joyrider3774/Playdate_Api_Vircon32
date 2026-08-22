
#include "App.h"
#include "math.h"
#include "string.h"

// Ported for the Vircon32 dialect - see games/kaesugaesu/README.md.
//  - `cut_bitmap()` is REMOVED entirely. Upstream used it (and, in
//    `Panel.c`'s `init_panel`, an equivalent inline `pushContext`+
//    `drawBitmap`+`drawRect` sequence) to slice a single loaded PNG into
//    several sub-image `LCDBitmap*`s at startup - both patterns rely on
//    drawing a ROM-texture-backed source bitmap while a pixel-buffer
//    context is pushed, which this shim cannot do for real (a GPU
//    texture's pixels can't be read back on this hardware at all - the
//    same wall `pd_impl_bitmap.h`'s `rotatedBitmap`/`checkMaskCollision`
//    already document for ROM-texture sources). Fixed at the asset layer
//    instead of the shim: every sprite-strip/panel-crop this game needs is
//    just a fixed SUB-RECTANGLE of an already-loaded source texture, and
//    Vircon32's region system (`select_texture`+`define_region_*`) already
//    supports defining many independently-addressable regions on the SAME
//    texture - so `src/vircon_assets.c` just registers extra
//    `registerBitmapTable`/`registerBitmap` entries pointing at the right
//    sub-rectangles of the ORIGINAL, UNMODIFIED source PNGs, and the game
//    code calls `loadBitmapTable`/`getTableBitmap` instead of
//    `load_bitmap`+`cut_bitmap`. No new build-time image-slicing tool was
//    needed for this port at all (a first, compared to every earlier port
//    in this project).
//  - `draw_fade()`'s visual checkerboard-reveal is disabled (see its own
//    function comment below for the full investigation) - the "grid stuck
//    over the whole screen until the player moves" bug reported against
//    this port turned out to be the fade-in transition never visually
//    completing (root cause not conclusively identified - `fade_cnt`
//    itself demonstrably keeps advancing correctly the whole time, per
//    ground-truth on-screen counters added for this investigation, so
//    it's specifically the DRAWING that doesn't converge, not the state
//    machine driving it), confirmed by disabling just this one function
//    and watching the bug disappear completely. Cosmetic-only and cheap to
//    disable outright rather than chase further - `fade_cnt` still updates
//    and gates level-select's transition timing exactly as before, only
//    the checkerboard visual itself is skipped.


Button	button;					// ボタン入力
int	repeat_cnt;			// リピート用カウンタ

/**********************
    ボタン入力初期化
 **********************/
void	init_input(void)
{
	button.push		= 0;
	button.trigger	= 0;
	button.repeat	= 0;
	button.release	= 0;
	repeat_cnt		= 0;
}

/********************
    ボタン入力稼働
 ********************/
void	update_input(void)
{
	PDButtons	_button;

	pd->system->getButtonState(&_button, NULL, NULL);			// ボタン状態取得

	button.trigger	= _button & ~button.push;
	button.release	= ~_button & button.push;
	button.repeat	= button.trigger;
	if ( _button ) {
		if ( button.push == 0 ) {
			repeat_cnt = 15;
		}
		else if ( --repeat_cnt == 0 ) {
			button.repeat = _button;
			repeat_cnt = 4;
		}
	}
	button.push = _button;
}


/**************************************
    ビットマップ読み込み
			引数	_path = ファイル
			戻り値	ビットマップ
 **************************************/
LCDBitmap*	load_bitmap(int* _path)
{
	int*	_err = NULL;
	LCDBitmap*	_bmp = gfx->loadBitmap(_path, &_err);
	if ( _err ) {
		pd->system->logToConsole("Error loading image");
	}
	return	_bmp;
}


int		fade_cnt;			// フェード用カウンタ

/******************
    フェードイン
 ******************/
void	fade_in(void)
{
	fade_cnt = -7;
}

/********************
    フェードアウト
 ********************/
void	fade_out(void)
{
	fade_cnt = 1;
}

/************************
    フェード処理初期化
 ************************/
void	init_fade(void)
{
	fade_cnt = 0;
}

/**********************
    フェード処理稼働
 **********************/
void	update_fade(void)
{
	if ( fade_cnt != 0 ) {
		fade_cnt++;
	}
}

/******************
    フェード描画
 ******************/
// Disabled on this port - see this file's own top-of-file comment for the
// investigation (bisected via a throwaway debug build: disabling this one
// function turned an apparently-broken "board never shows, stuck behind a
// dense grid until the player moves" bug into a correctly-rendering board
// on the very first frame). `fade_cnt`'s own state machine (`fade_in`/
// `fade_out`/`update_fade`) is left completely intact and still running -
// `Game.c` still relies on `fade_cnt >= 8` as an 8-frame timing gate for
// the level-select -> gameplay transition - only the VISUAL checkerboard-
// reveal this function used to draw is skipped.
void	draw_fade(void)
{
	// (intentionally empty - see comment above)
}

void	append_int_padded(int* _buf, int _value, int _width)
{
	int[16]	_tmp;
	itoa(_value, _tmp, 10);
	int	_len = strlen(_tmp);
	for (int i = _len; i < _width; i++) {
		strcat(_buf, "0");
	}
	strcat(_buf, _tmp);
}
