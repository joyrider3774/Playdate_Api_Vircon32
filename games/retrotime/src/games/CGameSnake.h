/* *****************************************************************************
*  games/retrotime/src/games/CGameSnake.h                                     *
*  --------------------------------------------------------------------------- *
*  Port of the original CGameSnake.h/.c - drawn entirely with `fillRect`, no    *
*  sprite-sheet assets (grepped: this game never calls `CImage_LoadImage` at   *
*  all upstream either, matching `retrotime_vircon32`'s own snakey/           *
*  ramit backgrounds being a LATER, native-only addition - see this game's     *
*  own header comment in TitleScreen.c for the general dialect-conversion      *
*  pattern applied here). Dropped the struct's own function-pointer fields     *
*  (see CGameBase.h's own header comment for why) - every game in this port    *
*  calls its own functions directly (`CGameSnake_X(GameSnake)`), never through  *
*  a vtable field.                                                            *
***************************************************************************** */

// *****************************************************************************
    // start include guard
    #ifndef CGAMESNAKE_H
    #define CGAMESNAKE_H

#define CGameSnake_snakesize 10
#define CGameSnake_rows 20
#define CGameSnake_cols 38
// upstream: 8 / FPSScale, FPSScale = 60/DesiredFps = 60/30 = 2 (this port
// runs the update callback at the same 30fps DesiredFps as upstream - see
// main.c) -> 8/2 = 4
#define CGameSnake_updateticks 4
#define CGameSnake_totalcells 760

struct CGameSnake {
	CGameBase* GameBase;
	LCDColor snakeheadcolor;
	LCDColor snakebodycolor;
	LCDColor snakefoodcolor;

	bool movedone;
	int snakelength;
	int ticks;
	SDL_Point head;
	SDL_Point[CGameSnake_totalcells] body;
	SDL_Point dir;
	SDL_Point food;
	int playerdeathtime;
	int playerdeath;
	int MusMusic, SfxFood, SfxDie;
};

void CGameSnake_Draw( CGameSnake* GameSnake );
bool CGameSnake_DrawObjects( CGameSnake* GameSnake );
void CGameSnake_UpdateLogic( CGameSnake* GameSnake );
void CGameSnake_UpdateObjects( CGameSnake* GameSnake, bool IsGameState );
void CGameSnake_UnLoadSound( CGameSnake* GameSnake );
void CGameSnake_LoadSound( CGameSnake* GameSnake );
void CGameSnake_deinit( CGameSnake* GameSnake );
void CGameSnake_init( CGameSnake* GameSnake );
void CGameSnake_DrawBackground( CGameSnake* GameSnake );
void CGameSnake_updatesnake( CGameSnake* GameSnake );
void CGameSnake_drawsnake( CGameSnake* GameSnake );
void CGameSnake_createsnake( CGameSnake* GameSnake );
void CGameSnake_updatefood( CGameSnake* GameSnake );
void CGameSnake_drawfood( CGameSnake* GameSnake );
void CGameSnake_createfood( CGameSnake* GameSnake );
void Destroy_CGameSnake( CGameSnake* GameSnake );
CGameSnake* Create_CGameSnake();

// *****************************************************************************
    // end include guard
    #endif
// *****************************************************************************
