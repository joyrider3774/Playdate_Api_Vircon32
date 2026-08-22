#ifndef	___APP_H___
#define	___APP_H___

#include "pd_api.h"

// Ported for the Vircon32 dialect - see games/kaesugaesu/README.md for the
// full write-up. Notes for this file:
//  - `#include <stdio.h>`/`<stdlib.h>`/`<math.h>` (angle brackets) dropped
//    - no stdio.h on this platform at all; math.h is pulled in by whichever
//    .c file actually needs it, as a bare quoted include (this platform's
//    own math.h, not a system one).
//  - `#ifndef true/#define true 1` etc. dropped - `bool`/`true`/`false`
//    are native keywords on this dialect, no header/macro needed.
//  - `const char*` -> `int*` (this shim's function-pointer typedefs are
//    non-const, matching every other port in this project).
//  - `cut_bitmap()` is REMOVED - see App.c's own header comment for why
//    (the short version: every one of its 5 call sites in the original
//    Game.c got replaced by real build-time-registered sub-regions of the
//    already-loaded source textures instead, so nothing calls it anymore).

#define	M_PI	3.14159265358979

extern PlaydateAPI*	pd;
extern playdate_graphics*		gfx;

extern int	common_counter;			// 共通カウンタ


/****************
    ボタン入力
 ****************/
// `typedef struct {...} Button;` (anonymous struct + typedef) is REJECTED
// by this dialect's parser - named `struct Button {...};` instead, used
// directly as `Button` per this dialect's C++-style struct-declares-a-type
// rule (no call-site changes needed anywhere else).
struct Button
{
	PDButtons	push;
	PDButtons	trigger;
	PDButtons	repeat;
	PDButtons	release;
};

extern Button	button;				// ボタン入力


void	init_input(void);					// ボタン入力初期化
void	update_input(void);					// ボタン入力稼働

LCDBitmap*	load_bitmap(int* _path);							// ビットマップ読み込み

extern int	fade_cnt;				// フェード用カウンタ

void	fade_in(void);						// フェードイン
void	fade_out(void);						// フェードアウト
void	init_fade(void);					// フェード処理初期化
void	update_fade(void);					// フェード処理稼働
void	draw_fade(void);					// フェード描画

// NOT part of the original source - no printf family exists on this
// platform, so `pd->system->formatString`'s upstream call sites (which
// this shim reduces to a fixed-arity, no-format signature anyway - see
// CLAUDE.md) needed a real replacement. Zero-pads `_value` to at least
// `_width` digits (0/1 = no padding) and appends it to `_buf`.
void	append_int_padded(int* _buf, int _value, int _width);

#endif
