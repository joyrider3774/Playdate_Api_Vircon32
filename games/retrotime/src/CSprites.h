/* *****************************************************************************
*  games/retrotime/src/CSprites.h                                             *
*  --------------------------------------------------------------------------- *
*  Port of the original CSprites.h/.c - the sprite/animation layer every game  *
*  draws through. See CSprites.c's own header comment for the real            *
*  architectural change (AnimTile-based drawing, no more runtime SrcRect      *
*  cropping or the desktop-only "pre-scaled bitmap" cache). The struct/API     *
*  SHAPE is otherwise unchanged from upstream - every game's own call sites    *
*  (`CSprites_SetSpriteImageTiles`/`CSprites_SetSpriteAnimation`/etc) needed    *
*  NO changes at all, since they already only ever dealt in frame INDICES,     *
*  never raw pixels - the SrcRect construction happened entirely inside        *
*  `CSprites_DrawSprite`'s own body, which is exactly the one function this    *
*  port rewrote.                                                              *
***************************************************************************** */

// *****************************************************************************
    // start include guard
    #ifndef CSPRITES_H
    #define CSPRITES_H

#define SHAPE_BOX 0
#define SHAPE_TRIANGLE 1
#define SHAPE_CIRCLE 2

struct CSprite {
		LCDBitmapTable* Img;
		int animInc;
		int animTimer;
		int index;
		int* imageID;
		float x;
		float y;
		float sxscale;
		float syscale;
		float xspeed;
		float yspeed;
		float xscale_speed;
		float yscale_speed;
		float rotation;
		int tileSizeX;
		int tileSizeY;
		int tilesX;
		int tilesY;
		int animTile;
		int animStartTile;
		int animEndTile;
		int animSpeed;
		int collisionShape;
		float collisionAngle;
		float collisionWidth;
		float collisionHeight;
		float collisionxoffset;
		float collisionyoffset;
		int depth;
		bool show;
		float r;
		float g;
		float b;
		float a;
		float rotation_speed;
		bool show_collision_shape;
};

void CSprites_SortSprites();
bool CSprites_DetectRectRectCollsion( CSprite* Spr, CSprite* SprOther );
bool CSprites_DetectRectCircleCollsion( CSprite* SprRect, CSprite* SprCircle );
void CSprites_Init();
void CSprites_DeInit();
CSprite* CSprites_CreateSprite();
void CSprites_RemoveSprite( CSprite* Spr );
void CSprites_GetSpriteLocation( Vec2F* out, CSprite* Spr );
void CSprites_SetForceShowCollisionShape( bool val );
void CSprites_UpdateSprites();
void CSprites_DrawSprite( CSprite* Spr );
void CSprites_DrawSprites();
int CSprites_GetSpriteAnimFrame( CSprite* Spr );
int CSprites_GetSpriteAnimFrameCount( CSprite* Spr );
void CSprites_SetSpriteImage( CSprite* Spr, int* AImageID );
void CSprites_SetSpriteImageTiles( CSprite* Spr, int* AImageID, int TilesX, int TilesY );
void CSprites_SetSpriteRotation( CSprite* Spr, float AAngle );
void CSprites_SetSpriteScale( CSprite* Spr, Vec2F* AScale );
void CSprites_SetSpriteAnimation( CSprite* Spr, int StartTile, int EndTile, int animSpeed );
void CSprites_SetSpriteCollisionShape( CSprite* Spr, int shape, float width, float height, float rotation, float xoffset, float yoffset );
void CSprites_SetSpriteLocation( CSprite* Spr, Vec2F* pos );
void CSprites_SetSpriteDepth( CSprite* Spr, int depth );
void CSprites_SetSpriteColour( CSprite* Spr, float red, float green, float blue, float alpha );
void CSprites_SetSpriteVisibility( CSprite* Spr, bool visibility );
void CSprites_SetSpriteRotationSpeed( CSprite* Spr, float rotationSpeed );
bool CSprites_DetectSpriteCollision( CSprite* Spr, CSprite* SprOther );
void CSprites_TileSize( SDL_Point* out, CSprite* Spr );
int CSprites_SpriteSlotsUsed();
int CSprites_SpriteSlotsMax();

// *****************************************************************************
    // end include guard
    #endif
// *****************************************************************************
