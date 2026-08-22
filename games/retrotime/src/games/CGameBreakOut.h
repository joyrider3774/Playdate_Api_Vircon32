/* *****************************************************************************
*  games/retrotime/src/games/CGameBreakOut.h                                  *
*  --------------------------------------------------------------------------- *
*  Port of the original CGameBreakOut.h/.c - first game using real sprite-      *
*  sheet assets (`breakout/blocks.png`/`paddle.png`/`ball.png`), the CTween     *
*  easing helper, and the (real-hardware no-op, see CImage.h's own header      *
*  comment) `CSprites_SetSpriteColour` block-death fade. `background` is       *
*  loaded but NEVER drawn even upstream - the one real draw call was wrapped    *
*  in `#ifdef SDL2API`, which is never defined on a real Playdate build        *
*  either (grepped to confirm) - kept the load for structural fidelity, still   *
*  never drawn. Dropped the whole "load PNG, unload, reload the SDL2-only       *
*  pre-dumped .bmp variant" dance (`useDefaultColorAssets` was always false      *
*  upstream, so that reload path always ran) - see CImage.h's own header       *
*  comment for why this shim never needed that optimization.                   *
***************************************************************************** */

// *****************************************************************************
    // start include guard
    #ifndef CGAMEBREAKOUT_H
    #define CGAMEBREAKOUT_H

#define CGameBreakOut_tweenblockpositions 0
#define CGameBreakOut_tweenblockdeath 1
#define CGameBreakOut_blockstatedeath 1
// upstream: 6.0*yscale*FPSScale, FPSScale=2 (DesiredFps=30, see main.c)
#define CGameBreakOut_ballspeed (12.0*yscale)
#define CGameBreakOut_ballspeedinc (0.2*yscale)
#define CGameBreakOut_ballvelsegments 5
#define CGameBreakOut_playerspeed (16.0*xscale)
#define CGameBreakOut_blockxoffset (120.0*xscale)
#define CGameBreakOut_blockyoffset (80.0*yscale)
#define CGameBreakOut_blockrows 8
#define CGameBreakOut_blockcols 17
#define CGameBreakOut_numblocks 136

struct sblockinfo
{
	int mostleft;
	int mostright;
	int mostbottom;
};

struct CGameBreakOut
{
	CGameBase* GameBase;

	Vec2F spritescale;
	Vec2F blockspritecale;

	int MusMusic, SfxDie, SfxSucces, SfxBat, SfxBrick;
	int background, spritesheetblocks, spritesheetbat, spritesheetball;
	SDL_Point backgroundtz;

	float curballspeed;
	int pattern;
	sblockinfo blockinfo;
	CSpriteObject[CGameBreakOut_numblocks] blocks;
	CTweenInfo[CGameBreakOut_numblocks][2] tweens;
	CSpriteObject player;
	CSpriteObject ball;
};

void CGameBreakOut_UpdateLogic( CGameBreakOut* GameBreakOut );
void CGameBreakOut_UpdateObjects( CGameBreakOut* GameBreakOut, bool IsGameState );
void CGameBreakOut_UnloadGraphics( CGameBreakOut* GameBreakOut );
void CGameBreakOut_LoadGraphics( CGameBreakOut* GameBreakOut );
void CGameBreakOut_deinit( CGameBreakOut* GameBreakOut );
void CGameBreakOut_UnLoadSound( CGameBreakOut* GameBreakOut );
void CGameBreakOut_LoadSound( CGameBreakOut* GameBreakOut );
void CGameBreakOut_init( CGameBreakOut* GameBreakOut );
void CGameBreakOut_Draw( CGameBreakOut* GameBreakOut );
void CGameBreakOut_DrawBackground( CGameBreakOut* GameBreakOut );
void CGameBreakOut_updateball( CGameBreakOut* GameBreakOut );
void CGameBreakOut_createball( CGameBreakOut* GameBreakOut );
void CGameBreakOut_destroyball( CGameBreakOut* GameBreakOut );
void CGameBreakOut_updateplayer( CGameBreakOut* GameBreakOut );
void CGameBreakOut_createplayer( CGameBreakOut* GameBreakOut );
void CGameBreakOut_destroyplayer( CGameBreakOut* GameBreakOut );
void CGameBreakOut_updateblocks( CGameBreakOut* GameBreakOut );
void CGameBreakOut_createblocks( CGameBreakOut* GameBreakOut, bool setlocation );
void CGameBreakOut_destroyblock( CGameBreakOut* GameBreakOut, int index );
void CGameBreakOut_destroyallblocks( CGameBreakOut* GameBreakOut );
void CGameBreakOut_updateblockinfo( CGameBreakOut* GameBreakOut );
void Destroy_CGameBreakOut( CGameBreakOut* GameBreakOut );
CGameBreakOut* Create_CGameBreakOut();

// *****************************************************************************
    // end include guard
    #endif
// *****************************************************************************
