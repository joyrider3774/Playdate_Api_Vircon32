#ifndef	___PANEL_H___
#define	___PANEL_H___

#include "../App.h"

// Ported for the Vircon32 dialect:
//  - `#include "App.h"` -> `#include "../App.h"` - nested quoted includes
//    resolve relative to the INCLUDING file's own directory on this
//    platform (confirmed, see CLAUDE.md), not via a compiler include-path
//    search the way the real Playdate SDK's build does, so a same-name
//    include one directory up needs the explicit `../`.
//  - `typedef struct {...} Panel;` -> named `struct Panel {...};` (see
//    App.h's own header comment for why).
//  - `init_panel`'s signature changed: no longer takes the FULL source
//    picture bitmap + a crop position (`LCDBitmap* _back, int _x, int _y`
//    it would crop from) - it now takes the ALREADY-CORRECT panel picture
//    bitmap directly (looked up via `getTableBitmap` at the call site,
//    `Game.c`'s `start_game`), since runtime cropping via `cut_bitmap` is
//    gone (see `App.c`'s header comment).

#define	PANEL_W		56					// パネルの大きさ
#define	PANEL_H		PANEL_W

/************
    パネル
 ************/
struct Panel
{
	LCDBitmap*[2]	bmp;			// ビットマップ
	int			x, y;			// 位置
	int			side;			// 表裏
	int			cnt;			// 返しカウンタ
};


void	init_panel(Panel* _this, int _x, int _y, LCDBitmap* _back, LCDBitmap* _base);		// 初期化
void	quit_panel(Panel* _this);				// 終了
bool	set(Panel* _this, bool _side);				// 表裏設定
bool	update_panel(Panel* _this);			// 稼働
void	reverse_h(Panel* _this);				// 反転
void	reverse_v(Panel* _this);
void	draw_panel(Panel* _this);				// 描画

#endif
