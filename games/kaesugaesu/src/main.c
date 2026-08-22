
#include "App.h"
#include "Game/Game.h"


PlaydateAPI*	pd;
playdate_graphics*		gfx;

int		common_counter;			// 共通カウンタ


/************
    初期化
 ************/
void	init(void)
{
	pd->display->setRefreshRate(30.0);						// フレームレート設定

	srand(pd->system->getSecondsSinceEpoch(NULL));			// 乱数初期化
	common_counter = 0;				// 共通カウンタ
	init_fade();					// フェード処理初期化
	init_input();					// ボタン入力初期化

	registerKaesuGaesuAssets();		// アセット登録 (この移植でのみ必要 - vircon_assets.c参照)
	init_game();					// ゲーム初期化
}

/**********************
    フレーム毎の処理
 **********************/
int		update(void* _pd)
{
	pd  = _pd;
	gfx = ((PlaydateAPI*)_pd)->graphics;

	common_counter++;				// 共通カウンタ
	rand();
	update_fade();					// フェード処理稼働
	update_input();					// ボタン入力稼働

	update_game();					// ゲーム稼働
	draw_game();					// ゲーム描画

	draw_fade();					// フェード描画
	return	1;
}


int		eventHandler(PlaydateAPI* _pd, PDSystemEvent _event, int _arg)
{
	pd  = _pd;
	gfx = _pd->graphics;
	if ( _event == kEventInit ) {
		init();						// 初期化
		_pd->system->setUpdateCallback(&update, _pd);		// フレーム処理登録
	}
	return	0;
}
