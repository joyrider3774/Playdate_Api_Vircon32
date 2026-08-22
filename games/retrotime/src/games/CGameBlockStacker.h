/* *****************************************************************************
*  games/retrotime/src/games/CGameBlockStacker.h                              *
*  --------------------------------------------------------------------------- *
*  Port of the original CGameBlockStacker.h/.c - drawn entirely with           *
*  `fillRect` (background image aside). Dropped the struct's own function-    *
*  pointer fields (see CGameBase.h's own header comment).                     *
***************************************************************************** */

// *****************************************************************************
    // start include guard
    #ifndef CGAMEBLOCKSTACKER_H
    #define CGAMEBLOCKSTACKER_H

#define CGameBlockStacker_numcols 12
#define CGameBlockStacker_numrows 18
#define CGameBlockStacker_blocksize ((ScreenHeight - ScoreBarHeight) / CGameBlockStacker_numrows)
#define CGameBlockStacker_ticksidle 1
#define CGameBlockStacker_ticksinputidle 2
#define CGameBlockStacker_totalelements 216

struct CGameBlockStacker {
	CGameBase* GameBase;
	int background;
	SDL_Point backgroundtz;
	int[CGameBlockStacker_totalelements] playfield;
	int currpiece, rotation, speed, speedcount, piececount, lineclear, plrx, plry;
	bool rotateblock, dropblock;
	int MusMusic, SfxDie, SfxLineClear, SfxDrop, SfxRotate;
};

bool CGameBlockStacker_DrawObjects( CGameBlockStacker* BlockStacker );
void CGameBlockStacker_UpdateObjects( CGameBlockStacker* BlockStacker, bool IsGameState );
void CGameBlockStacker_UpdateLogic( CGameBlockStacker* BlockStacker );
void CGameBlockStacker_deinit( CGameBlockStacker* BlockStacker );
void CGameBlockStacker_UnLoadSound( CGameBlockStacker* BlockStacker );
void CGameBlockStacker_LoadSound( CGameBlockStacker* BlockStacker );
void CGameBlockStacker_UnloadGraphics( CGameBlockStacker* BlockStacker );
void CGameBlockStacker_LoadGraphics( CGameBlockStacker* BlockStacker );
void CGameBlockStacker_init( CGameBlockStacker* BlockStacker );
void CGameBlockStacker_Draw( CGameBlockStacker* BlockStacker );
void CGameBlockStacker_DrawBackground( CGameBlockStacker* BlockStacker );
void CGameBlockStacker_drawplayfield( CGameBlockStacker* BlockStacker );
void CGameBlockStacker_drawplayfieldcell( CGameBlockStacker* BlockStacker, int x, int y, int piece );
void CGameBlockStacker_updateplayfield( CGameBlockStacker* BlockStacker, bool force );
void CGameBlockStacker_createplayfield( CGameBlockStacker* BlockStacker );
void CGameBlockStacker_updateplayer( CGameBlockStacker* BlockStacker );
bool CGameBlockStacker_piecefits( CGameBlockStacker* BlockStacker, int tetrimo, int rotation, int posx, int posy );
void Destroy_CGameBlockStacker( CGameBlockStacker* BlockStacker );
CGameBlockStacker* Create_CGameBlockStacker();

// *****************************************************************************
    // end include guard
    #endif
// *****************************************************************************
