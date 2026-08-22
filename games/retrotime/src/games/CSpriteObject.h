/* *****************************************************************************
*  games/retrotime/src/games/CSpriteObject.h                                  *
*  --------------------------------------------------------------------------- *
*  Port of the original CSpriteObject.h/.c - a plain per-entity data struct    *
*  shared by several of the 8 mini-games (player/enemy/pickup bookkeeping).    *
*  Dropped the unused `typedef struct CSpriteObject CSpriteObject;` line       *
*  (bare tag works once defined, matches every other port).                    *
*                                                                              *
*  `bgBandVisible` is a NEW field, not in upstream - see CGameFrog.c's own     *
*  header comment for the real bug it fixes (Toady's water/road/grass lane    *
*  background). Needed because `CGameFrog_updateobjects` unconditionally      *
*  re-syncs every alive object's `spr->x` from `pos.x` every frame, which      *
*  would otherwise undo the one-time draw-position recenter applied at        *
*  creation for the single visible per-row background object.                 *
***************************************************************************** */

// *****************************************************************************
    // start include guard
    #ifndef CSPRITEOBJECT_H
    #define CSPRITEOBJECT_H

struct CSpriteObject
{
		bool alive;
		Vec2F vel;
		Vec2F pos;
		SDL_Point tz;
		CSprite* spr;
		int healthpoints;
		int freeze;
		int state;
		int stateticks;
		//used in toad
		int rowtype;
		int id;
		//used in pang
		float force;
		float speed;
		float curforce;
		//used in fast eddy
		int floory;
		int jumpdown;
		int group;
		int row;
		//used in toad - see this file's own header comment
		bool bgBandVisible;
};

void Initialize_CSpriteObject( CSpriteObject* SpriteObject );

// *****************************************************************************
    // end include guard
    #endif
// *****************************************************************************
