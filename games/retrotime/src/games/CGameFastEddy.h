/* *****************************************************************************
*  games/retrotime/src/games/CGameFastEddy.h                                  *
*  --------------------------------------------------------------------------- *
*  Port of the original CGameFastEddy.h/.c. Uses the real `FPSScale`/          *
*  `DesiredFps` macros (Common.h) directly, matching upstream's own formulas    *
*  verbatim, since this file (unlike the smaller games ported earlier in       *
*  this session) uses `FPSScale` in a runtime expression                       *
*  (`playerjumpspeeddec`), not just inside other #defines.                    *
***************************************************************************** */

// *****************************************************************************
    // start include guard
    #ifndef CGAMEFASTEDDY_H
    #define CGAMEFASTEDDY_H

#define GameFastEddy_playerstateunknown -1
#define GameFastEddy_playerstateidle 0
#define GameFastEddy_playerstateleft 1
#define GameFastEddy_playerstateleftjump 2
#define GameFastEddy_playerstateright 3
#define GameFastEddy_playerstaterightjump 4
#define GameFastEddy_playerstatejump 5
#define GameFastEddy_playerstateclimbup 6
#define GameFastEddy_playerstateclimbdown 7

#define GameFastEddy_enemystateidle 0
#define GameFastEddy_enemystatemoveleft 1
#define GameFastEddy_enemystatewaitmove 2
#define GameFastEddy_enemystatemoveright 3

#define GameFastEddy_collectablestatemoveleft 0
#define GameFastEddy_collectablestatemoveright 1
#define GameFastEddy_collectablestateidle 2

#define GameFastEddy_laddersfitrows 10
#define GameFastEddy_rowfloorsizex (400.0 * xscale)
#define GameFastEddy_rowfloorsizey (32.0 * yscale)
#define GameFastEddy_rows 5

#define GameFastEddy_playerspeed (6.4*xscale * FPSScale)
#define GameFastEddy_playerjumpspeed (2.0 * FPSScale)
#define GameFastEddy_playerclimbspeed (2.0 * yscale * FPSScale)
#define GameFastEddy_collectablespeed (2*xscale * FPSScale)

#define GameFastEddy_maxenemies 10
#define GameFastEddy_maxcollectables 2

#define GameFastEddy_maxladders 8
#define GameFastEddy_maxfloors 16

struct CGameFastEddy {
	CGameBase* GameBase;

	float playerjumpspeeddec;

	int numfloortilesperrow;
	int maxfloortiles;
	float rowspacingsize;
	float ladderwidth;
	float rowsize;
	float playerheight;
	float enemyheight;
	float playerjumpheight;
	float collectableheight;
	float keyheight;

	int spritesheet;
	int spritesheetladder;
	int spritesheetplayerclimb;
	int spritesheetplayerrun;
	int spritesheetplayeridle;
	int spritesheetplayerjump;
	int spritesheetenemy;
	int spritesheetenemy2;
	int spritesheetcollectable;
	int spritesheetkey;
	int background;
	SDL_Point backgroundtz;

	int MusMusic, SfxSucces, SfxCollect, SfxDie;
	bool playerdeath;
	int playeardeathtime;
	int rowzeroenemyindex;
	int collecteditems;
	int collectedcreated;
	CSpriteObject player;
	CSpriteObject[GameFastEddy_maxladders] ladders;
	CSpriteObject[GameFastEddy_maxfloors] floors;
	CSpriteObject[GameFastEddy_maxenemies] enemies;
	CSpriteObject[GameFastEddy_maxcollectables] collectables;
	CSpriteObject key;
};

void CGameFastEddy_Draw( CGameFastEddy* GameFastEddy );
void CGameFastEddy_UpdateLogic( CGameFastEddy* GameFastEddy );
void CGameFastEddy_UpdateObjects( CGameFastEddy* GameFastEddy, bool IsGameState );
void CGameFastEddy_UnloadGraphics( CGameFastEddy* GameFastEddy );
void CGameFastEddy_LoadGraphics( CGameFastEddy* GameFastEddy );
void CGameFastEddy_LoadSound( CGameFastEddy* GameFastEddy );
void CGameFastEddy_UnLoadSound( CGameFastEddy* GameFastEddy );
void CGameFastEddy_deinit( CGameFastEddy* GameFastEddy );
void CGameFastEddy_init( CGameFastEddy* GameFastEddy );
void CGameFastEddy_DrawBackground( CGameFastEddy* GameFastEddy );
void CGameFastEddy_createladders( CGameFastEddy* GameFastEddy );
void CGameFastEddy_destroyladders( CGameFastEddy* GameFastEddy );
void CGameFastEddy_createfloors( CGameFastEddy* GameFastEddy );
void CGameFastEddy_destroyfloors( CGameFastEddy* GameFastEddy );
void CGameFastEddy_updateplayer( CGameFastEddy* GameFastEddy );
void CGameFastEddy_createplayer( CGameFastEddy* GameFastEddy );
void CGameFastEddy_destroyplayer( CGameFastEddy* GameFastEddy );
void CGameFastEddy_updateenemies( CGameFastEddy* GameFastEddy );
void CGameFastEddy_createenemies( CGameFastEddy* GameFastEddy, bool levelsucces );
void CGameFastEddy_createenemy( CGameFastEddy* GameFastEddy, int row, float x, int state, int group, int multiply );
void CGameFastEddy_enemyenablelevelend( CGameFastEddy* GameFastEddy );
void CGameFastEddy_destroyenemies( CGameFastEddy* GameFastEddy );
void CGameFastEddy_updatecollectables( CGameFastEddy* GameFastEddy );
void CGameFastEddy_createcollectables( CGameFastEddy* GameFastEddy, int ignorerow );
void CGameFastEddy_destroycollectable( CGameFastEddy* GameFastEddy, int index );
void CGameFastEddy_destroyallcollectables( CGameFastEddy* GameFastEddy );
void CGameFastEddy_updatekey( CGameFastEddy* GameFastEddy );
void CGameFastEddy_destroykey( CGameFastEddy* GameFastEddy );
void CGameFastEddy_createkey( CGameFastEddy* GameFastEddy );
void Destroy_CGameFastEddy( CGameFastEddy* GameFastEddy );
CGameFastEddy* Create_CGameFastEddy();

// *****************************************************************************
    // end include guard
    #endif
// *****************************************************************************
