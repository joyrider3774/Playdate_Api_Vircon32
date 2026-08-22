#ifndef YCGB_SPRITE_H_INCLUDED
#define YCGB_SPRITE_H_INCLUDED
#include "game.h"
#include "patterns.h"

#define SIZE 8
#define MAX_FLOOR 4
#define N_SMALL_CLUTTER 8
#define N_MED_CLUTTER 2
#define MAX_CLUTTER (N_SMALL_CLUTTER+N_MED_CLUTTER)

// Number of sprites in x and y
#define SSHEET_X 32
#define SSHEET_Y 32

void initSprite(PlaydateAPI* _pd);
void deinitSprite(void);

#define CBITMAP_MAX 6
struct CBitmap {
  LCDBitmap*[CBITMAP_MAX*CBITMAP_MAX] bitmap;
  int w;
  int h;
};

// real Playdate returns CBitmap BY VALUE here - a 38-word struct (36
// pointers + 2 ints), way over this dialect's 1-word function-boundary cap
// (VIRCON32_C_DIALECT.md section 4/15) - converted to the standard
// out-pointer idiom used throughout this whole project for any over-1-word
// struct crossing a function boundary.
void getSprite(PlaydateAPI* _pd, int _x, int _y, int _w, int _h, CBitmap* _out);

CBitmap* getOuterWall(int _d);
CBitmap* getFloor(bool _random, int m_level);
CBitmap* getClutter(bool _broken);

extern LCDBitmap* m_borderL;
extern LCDBitmap* m_borderR;

extern LCDBitmap* m_grave;
extern LCDBitmap* m_treasureBanner;

extern LCDBitmap* m_sawB;
extern LCDBitmap* m_sawA;

extern LCDBitmap* m_rotate;

extern LCDBitmap*[4] m_bomb;

extern LCDBitmap* m_spear;

extern LCDBitmap* m_hole;
extern LCDBitmap* m_target;
extern LCDBitmap* m_ball;
extern LCDBitmap* m_danger;

extern LCDBitmap* m_parchment;

extern LCDBitmap* m_wheel;
extern LCDBitmap*[3] m_spin;

extern LCDBitmap* m_ycgb;

extern LCDBitmapTable* m_floorArrow;
extern LCDBitmapTable* m_clack;
extern LCDBitmapTable* m_playerTable;

extern CBitmap[3] m_UOuterWall;
extern CBitmap[3] m_DOuterWall;
extern CBitmap[3] m_LOuterWall;
extern CBitmap[3] m_ROuterWall;

extern CBitmap[2] m_halfUpperWall;
extern CBitmap[2] m_halfLowerWall;

extern CBitmap[4] m_outerCorner;
extern CBitmap[4] m_innerCorner;
extern CBitmap[4] m_innerWall;
extern CBitmap[4] m_torchWall;

extern CBitmap m_stairs;

extern CBitmap m_arrow_u;
extern CBitmap m_arrow_r;
extern CBitmap m_arrow_d;

extern CBitmap[MAX_FRAMES] m_playerSprite;

extern CBitmap[MAX_CLUTTER] m_clutterSprite;

extern CBitmap m_LOpenDoor;
extern CBitmap m_ROpenDoor;
extern CBitmap m_RShutDoor;
extern CBitmap m_LDoorstep;
extern CBitmap m_RDoorstep;

extern CBitmap[MAX_GREEK] m_greek;
extern CBitmap[3] m_tapestrySprite;
extern CBitmap m_shieldSprite;

extern CBitmap m_guardian;
extern CBitmap[3] m_blockWall;
extern CBitmap m_block;
extern CBitmap[2] m_fire;

extern CBitmap[3] m_bridge;
extern CBitmap[3] m_flagstone;
extern CBitmap[2] m_chest;
extern CBitmap m_table;
extern CBitmap m_black;
extern CBitmap[3] m_treasure;
extern CBitmap[MAX_SYMBOL] m_symbol;

extern LCDFont* m_fontMain;
extern LCDFont* m_fontMsg;
extern LCDFont* m_fontGreek;
#endif
