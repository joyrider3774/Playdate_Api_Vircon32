/* *****************************************************************************
*  games/retrotime/src/games/CGameRamIt.h                                     *
*  --------------------------------------------------------------------------- *
*  Port of the original CGameRamIt.h/.c - drawn entirely with `fillRect` (no   *
*  sprite-sheet assets, matching CGameSnake). The 10 `LCDPattern` bar colors    *
*  used `0b`-prefixed binary literals (not supported on this dialect - see     *
*  CGameRamIt.c's own header comment) - converted to hex. Dropped the struct's  *
*  own function-pointer fields (see CGameBase.h's own header comment).        *
***************************************************************************** */

// *****************************************************************************
    // start include guard
    #ifndef CGAMERAMIT_H
    #define CGAMERAMIT_H

#define CGameRamIt_bulletsteps 6
#define CGameRamIt_playerrailwidth (10*xscale)
// upstream: 10*xscale*FPSScale, FPSScale=2 at DesiredFps=30 (see main.c)
#define CGameRamIt_playerspeed (20*xscale)
#define CGameRamIt_bulletspeed (10*xscale)
#define CGameRamIt_numblocks 16
#define CGameRamIt_blocksegments 21
#define CGameRamIt_sides 2
#define CGameRamIt_blockspacing (int)(5*yscale)
#define CGameRamIt_ticksidle 35
#define CGameRamIt_tickslevelmul 5

struct ramitblock
{
	int maxsegments;
	int segments;
	LCDColor color;
};

struct CGameRamIt {
	CGameBase* GameBase;

	int SfxShoot, SfxHit, SfxDie, SfxSucces, MusMusic;
	int speed, speedcount, playerdx, playerdeath, riblocksize, riblocksizespacing, segmentwidth;
	int playerdeathtime;
	SDL_Point playerpos;
	SDL_Point bulletpos;
	SDL_Point bulletvel;
	bool bulletalive;
	ramitblock[CGameRamIt_sides][CGameRamIt_numblocks] playfield;
};

void CGameRamIt_Draw( CGameRamIt* GameRamIt );
bool CGameRamIt_DrawObjects( CGameRamIt* GameRamIt );
void CGameRamIt_UpdateLogic( CGameRamIt* GameRamIt );
void CGameRamIt_UpdateObjects( CGameRamIt* GameRamIt, bool IsGameState );
void CGameRamIt_UnLoadSound( CGameRamIt* GameRamIt );
void CGameRamIt_LoadSound( CGameRamIt* GameRamIt );
void CGameRamIt_deinit( CGameRamIt* GameRamIt );
void CGameRamIt_init( CGameRamIt* GameRamIt );
void CGameRamIt_DrawBackground( CGameRamIt* GameRamIt );
void CGameRamIt_drawplayfield( CGameRamIt* GameRamIt );
void CGameRamIt_updateplayfield( CGameRamIt* GameRamIt, bool force );
void CGameRamIt_createplayfield( CGameRamIt* GameRamIt );
void CGameRamIt_updateplayer( CGameRamIt* GameRamIt );
void CGameRamIt_drawplayer( CGameRamIt* GameRamIt );
void CGameRamIt_createplayer( CGameRamIt* GameRamIt );
void CGameRamIt_drawbullet( CGameRamIt* GameRamIt );
void CGameRamIt_updatebullet( CGameRamIt* GameRamIt );
bool CGameRamIt_createbullet( CGameRamIt* GameRamIt );
void Destroy_CGameRamIt( CGameRamIt* GameRamIt );
CGameRamIt* Create_CGameRamIt();

// *****************************************************************************
    // end include guard
    #endif
// *****************************************************************************
