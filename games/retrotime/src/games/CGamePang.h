/* *****************************************************************************
*  games/retrotime/src/games/CGamePang.h                                      *
*  --------------------------------------------------------------------------- *
*  Port of the original CGamePang.h/.c - see CGamePang.c's own header comment  *
*  for the one real behavioural simplification (the bullet's screen-capture    *
*  "hide bottom overflow" trick).                                             *
***************************************************************************** */

// *****************************************************************************
    // start include guard
    #ifndef CGAMEPANG_H
    #define CGAMEPANG_H

#define CGamePang_backgroundcopyheight (30*yscale)

// upstream: N*scale*FPSScale, FPSScale=2 (DesiredFps=30, see main.c)
#define CGamePang_enemyspeed (2.0*yscale)
#define CGamePang_playerspeed (16.0*xscale)
#define CGamePang_bulletspeed (20.0*yscale)

#define CGamePang_playerstateidle 0
#define CGamePang_playerstatemoveleft 2
#define CGamePang_playerstatemoveright 4
#define CGamePang_playerstateshoot 8
#define CGamePang_playerstatereviving 16

#define CGamePang_ballbig 3
#define CGamePang_ballmedium 2
#define CGamePang_ballsmall 1

#define CGamePang_maxbigballs 6
#define CGamePang_maxballs 42

struct CGamePang
{
	CGameBase* GameBase;

	Vec2F playerscale;
	Vec2F bulletscale;
	Vec2F ballscale;

	int background;
	int spritesheetplayer;
	int spritesheetbullet;
	int spritesheetball;

	SDL_Point backgroundtz;
	SDL_Point spritesheetballtz;

	int deaths;
	bool levelcleared;
	CSpriteObject[CGamePang_maxballs] balls;
	CSpriteObject player;
	CSpriteObject bullet;

	int MusMusic, SfxSucces, SfxDie, SfxShoot, SfxPop;
};

void CGamePang_Draw( CGamePang* GamePang );
bool CGamePang_DrawObjects( CGamePang* GamePang );
void CGamePang_UpdateLogic( CGamePang* GamePang );
void CGamePang_UpdateObjects( CGamePang* GamePang, bool IsGameState );
void CGamePang_UnloadGraphics( CGamePang* GamePang );
void CGamePang_LoadGraphics( CGamePang* GamePang );
void CGamePang_LoadSound( CGamePang* GamePang );
void CGamePang_UnLoadSound( CGamePang* GamePang );
void CGamePang_deinit( CGamePang* GamePang );
void CGamePang_init( CGamePang* GamePang );
void CGamePang_DrawBackground( CGamePang* GamePang );
void CGamePang_drawplayer( CGamePang* GamePang );
void CGamePang_updateplayer( CGamePang* GamePang );
void CGamePang_remplayerstate( CGamePang* GamePang, int state );
bool CGamePang_playerstate( CGamePang* GamePang, int state );
void CGamePang_addplayerstate( CGamePang* GamePang, int state );
void CGamePang_createplayer( CGamePang* GamePang );
void CGamePang_destroyplayer( CGamePang* GamePang );
void CGamePang_drawbullet( CGamePang* GamePang );
void CGamePang_updatebullet( CGamePang* GamePang );
void CGamePang_createbullet( CGamePang* GamePang );
void CGamePang_destroybullet( CGamePang* GamePang );
void CGamePang_createballs( CGamePang* GamePang );
void CGamePang_drawballs( CGamePang* GamePang );
void CGamePang_updateballs( CGamePang* GamePang );
void CGamePang_createball( CGamePang* GamePang, int size, float x, float y, float speed );
void CGamePang_destroyball( CGamePang* GamePang, int index, bool nocreate );
void CGamePang_destroyallballs( CGamePang* GamePang );
void Destroy_CGamePang( CGamePang* GamePang );
CGamePang* Create_CGamePang();

// *****************************************************************************
    // end include guard
    #endif
// *****************************************************************************
