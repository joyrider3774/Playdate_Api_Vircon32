/* *****************************************************************************
*  games/retrotime/src/games/CGameInvaders.h                                  *
*  --------------------------------------------------------------------------- *
*  Port of the original CGameInvaders.h/.c. `Vec2F pos` by-value parameters    *
*  (`createexplosion`/`createnemybullet`) converted to `Vec2F* pos` (2-word    *
*  struct by value is a compile error - VIRCON32_C_DIALECT.md SS15.1).          *
***************************************************************************** */

// *****************************************************************************
    // start include guard
    #ifndef CGAMEINVADERS_H
    #define CGAMEINVADERS_H

#define CGameInvaders_tweenenemypositions 0
#define CGameInvaders_tweenenemydeath 1

#define CGameInvaders_enemyrows 5
#define CGameInvaders_enemycols 7
#define CGameInvaders_enemystartxoffset (50*xscale)
#define CGameInvaders_enemystartyoffset (ScoreBarHeight + (50*yscale))
#define CGameInvaders_enemyspacing (60*yscale)
#define CGameInvaders_enemyhorzspacing (50*xscale)

// upstream: N*scale*FPSScale, FPSScale=2 (DesiredFps=30, see main.c)
#define CGameInvaders_enemyspeed (2.0*xscale)
#define CGameInvaders_enemyspeedinc (0.3*xscale)
#define CGameInvaders_playerspeed (16.0*xscale)
#define CGameInvaders_bulletspeed (20.0*yscale)
#define CGameInvaders_asteroidsoffset (150*xscale)
#define CGameInvaders_endscreenconstant ((45*xscale) + 150*xscale)
#define CGameInvaders_maxexplosion 10
#define CGameInvaders_maxasteroids 6
#define CGameInvaders_asteroidscale (2.5*xscale)
#define CGameInvaders_asteroidmaxhealthpoints 50
#define CGameInvaders_maxenemybullets 5
#define CGameInvaders_enemybulletrandomizer 100

#define CGameInvaders_maxenemies 35

struct senemyinfo
{
	int mostleft;
	int mostright;
	int mostbottom;
};

struct CGameInvaders {
	CGameBase* GameBase;

	int deaths;
	int pattern;
	float backgroundfade;
	float backgroundfadeinc;
	Vec2F enemyvel;
	Vec2F enemyscale;

	senemyinfo enemyinfo;
	CSpriteObject player;
	CSpriteObject bullet;
	CSpriteObject[CGameInvaders_maxenemies] enemies;
	CSpriteObject[CGameInvaders_maxexplosion] explosions;
	CSpriteObject[CGameInvaders_maxasteroids] asteroids;
	CSpriteObject[CGameInvaders_maxenemybullets] enemybullets;

	CTweenInfo[CGameInvaders_maxenemies][2] tweens;

	int background;

	int spritesheetBullet;
	int spritesheetExplosion;
	int spritesheetAsteroid;
	int spritesheetEnemy1;
	int spritesheetEnemy2;
	int spritesheetEnemy3;
	int spritesheetPlayer;

	SDL_Point backgroundtz;

	int MusMusic, SfxPlayerShoot, SfxPlayerDeath, SfxEnemyShoot, SfxEnemyDeath, SfxSucces, SfxDie;
};

void CGameInvaders_Draw( CGameInvaders* GameInvaders );
bool CGameInvaders_DrawObjects( CGameInvaders* GameInvaders );
void CGameInvaders_UpdateLogic( CGameInvaders* GameInvaders );
void CGameInvaders_UpdateObjects( CGameInvaders* GameInvaders, bool IsGameState );
void CGameInvaders_UnloadGraphics( CGameInvaders* GameInvaders );
void CGameInvaders_LoadGraphics( CGameInvaders* GameInvaders );
void CGameInvaders_LoadSound( CGameInvaders* GameInvaders );
void CGameInvaders_UnLoadSound( CGameInvaders* GameInvaders );
void CGameInvaders_deinit( CGameInvaders* GameInvaders );
void CGameInvaders_init( CGameInvaders* GameInvaders );
void CGameInvaders_DrawBackground( CGameInvaders* GameInvaders );
void CGameInvaders_updateplayer( CGameInvaders* GameInvaders );
void CGameInvaders_createplayer( CGameInvaders* GameInvaders );
void CGameInvaders_destroyplayer( CGameInvaders* GameInvaders );
void CGameInvaders_updateinvaders( CGameInvaders* GameInvaders );
void CGameInvaders_createinvaders( CGameInvaders* GameInvaders, bool setposition );
bool CGameInvaders_tweenactive( CGameInvaders* GameInvaders, int id );
void CGameInvaders_destroyinvader( CGameInvaders* GameInvaders, int index );
void CGameInvaders_destroyallinvaders( CGameInvaders* GameInvaders );
void CGameInvaders_updateenemyinfo( CGameInvaders* GameInvaders );
void CGameInvaders_updatebullet( CGameInvaders* GameInvaders );
void CGameInvaders_destroybullet( CGameInvaders* GameInvaders );
void CGameInvaders_createbullet( CGameInvaders* GameInvaders );
void CGameInvaders_updateasteroids( CGameInvaders* GameInvaders );
void CGameInvaders_createasteroids( CGameInvaders* GameInvaders );
void CGameInvaders_destroyasteroid( CGameInvaders* GameInvaders, int index );
void CGameInvaders_destroyallasteroids( CGameInvaders* GameInvaders );
void CGameInvaders_updateenemybullet( CGameInvaders* GameInvaders );
void CGameInvaders_createnemybullet( CGameInvaders* GameInvaders, Vec2F* pos );
void CGameInvaders_destroyenemybullet( CGameInvaders* GameInvaders, int index );
void CGameInvaders_destroyallenemybullet( CGameInvaders* GameInvaders );
void CGameInvaders_createexplosion( CGameInvaders* GameInvaders, Vec2F* pos );
void CGameInvaders_destroyexploison( CGameInvaders* GameInvaders, int index );
void CGameInvaders_destroyallexplosion( CGameInvaders* GameInvaders );
void CGameInvaders_checkexplosions( CGameInvaders* GameInvaders );
void Destroy_CGameInvaders( CGameInvaders* GameInvaders );
CGameInvaders* Create_CGameInvaders();

// *****************************************************************************
    // end include guard
    #endif
// *****************************************************************************
