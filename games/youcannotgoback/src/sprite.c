#include "sprite.h"

LCDBitmapTable* m_spriteMap;
LCDBitmap* m_sawA;
LCDBitmap* m_sawB;
LCDBitmap*[4] m_bomb;

LCDBitmap* m_borderL;
LCDBitmap* m_borderR;

LCDBitmap* m_treasureBanner;

LCDBitmap* m_grave;

LCDBitmap* m_rotate;

LCDBitmap* m_spear;

LCDBitmap* m_hole;
LCDBitmap* m_target;
LCDBitmap* m_ball;
LCDBitmap* m_danger;

LCDBitmap* m_parchment;

LCDBitmap* m_wheel;
LCDBitmap*[3] m_spin;

LCDBitmap* m_ycgb;

LCDBitmapTable* m_floorArrow;
LCDBitmapTable* m_clack;
LCDBitmapTable* m_playerTable;

LCDFont* m_fontMain;
LCDFont* m_fontMsg;
LCDFont* m_fontGreek;

CBitmap[3] m_UOuterWall;
CBitmap[3] m_DOuterWall;
CBitmap[3] m_LOuterWall;
CBitmap[3] m_ROuterWall;

CBitmap[4] m_outerCorner;
CBitmap[4] m_innerCorner;
CBitmap[4] m_innerWall;
CBitmap[4] m_torchWall;

CBitmap[MAX_FLOOR] m_floorA;
CBitmap[MAX_FLOOR] m_floorB;
CBitmap[MAX_FLOOR] m_floorC;

CBitmap m_LOpenDoor;
CBitmap m_ROpenDoor;
CBitmap m_RShutDoor;
CBitmap m_LDoorstep;
CBitmap m_RDoorstep;

CBitmap[MAX_GREEK] m_greek;
CBitmap[MAX_FRAMES] m_playerSprite;
CBitmap m_stairs;
CBitmap m_arrow_u;
CBitmap m_arrow_r;
CBitmap m_arrow_d;
CBitmap[MAX_CLUTTER] m_clutterSprite;
CBitmap[3] m_tapestrySprite;
CBitmap m_shieldSprite;

CBitmap m_guardian;
CBitmap[3] m_blockWall;
CBitmap m_block;
CBitmap[3] m_bridge;
CBitmap[2] m_fire;
CBitmap[3] m_flagstone;
CBitmap[2] m_chest;
CBitmap m_table;
CBitmap m_black;
CBitmap[3] m_treasure;
CBitmap[MAX_SYMBOL] m_symbol;
CBitmap[2] m_halfUpperWall;
CBitmap[2] m_halfLowerWall;

LCDBitmap* loadImageAtPath(PlaydateAPI* _pd, int* _path) {
  int* _outErr = NULL;
  LCDBitmap* _img = _pd->graphics->loadBitmap(_path, &_outErr);
  if (_outErr != NULL) {
    _pd->system->error("Error loading image");
  }
  return _img;
}

LCDBitmapTable* loadImageTableAtPath(PlaydateAPI* _pd, int* _path) {
  int* _outErr = NULL;
  LCDBitmapTable* _table = _pd->graphics->loadBitmapTable(_path, &_outErr);
  if (_outErr != NULL) {
    _pd->system->error("Error loading image table");
  }
  return _table;
}

LCDFont* loadFontAtPath(PlaydateAPI* _pd, int* _path) {
  int* _outErr = NULL;
  LCDFont* _f = _pd->graphics->loadFont(_path, &_outErr);
  if (_outErr != NULL) {
    _pd->system->error("Error loading font");
  }
  return _f;
}

void getSprite(PlaydateAPI* _pd, int _x, int _y, int _w, int _h, CBitmap* _out) {
  if (_w > CBITMAP_MAX || _h > CBITMAP_MAX) {
    _pd->system->error("Cannot request such a large sprite");
    return;
  }
  _out->w = _w;
  _out->h = _h;
  for (int _ww = 0; _ww < _w; ++_ww) {
    for (int _hh = 0; _hh < _h; ++_hh) {
      int _loc_internal = (_hh * CBITMAP_MAX) + _ww;
      int _loc_global = ((_y + _hh) * SSHEET_X) + (_x + _ww);
      LCDBitmap* region = _pd->graphics->getTableBitmap(m_spriteMap, _loc_global);
      _out->bitmap[_loc_internal] = region;
    }
  }
}

CBitmap* getClutter(bool _broken) {
  if (_broken) return &m_clutterSprite[ 2 ];
  return &m_clutterSprite[ rand() % MAX_CLUTTER ];
}

CBitmap* getOuterWall(int _d) {
  int _r = rand() % 3;
  if (_d == 0) return &m_UOuterWall[_r];
  if (_d == 1) return &m_ROuterWall[_r];
  if (_d == 2) return &m_DOuterWall[_r];
  return &m_LOuterWall[_r];
}

CBitmap* getFloor(bool _random, int _level) {
  int _r = rand() % MAX_FLOOR;
  if (_random == false) _r = 0;
  if (_level == 0) return &m_floorA[_r];
  if (_level == 1) return &m_floorB[_r];
  return &m_floorC[_r];
}

void initSprite(PlaydateAPI* _pd) {
  m_grave = loadImageAtPath(_pd, "images/gameover");
  m_sawA = loadImageAtPath(_pd, "images/saw_a");
  m_sawB = loadImageAtPath(_pd, "images/saw_b");
  m_treasureBanner = loadImageAtPath(_pd, "images/treasure_banner");
  m_borderL = loadImageAtPath(_pd, "images/border_left");
  m_borderR = loadImageAtPath(_pd, "images/border_right");

  m_bomb[0] = loadImageAtPath(_pd, "images/bomb0");
  m_bomb[1] = loadImageAtPath(_pd, "images/bomb1");
  m_bomb[2] = loadImageAtPath(_pd, "images/bomb2");
  m_bomb[3] = loadImageAtPath(_pd, "images/explosion");

  m_spear = loadImageAtPath(_pd, "images/spear");

  m_rotate = loadImageAtPath(_pd, "images/rotate");

  m_hole = loadImageAtPath(_pd, "images/hole");
  m_target = loadImageAtPath(_pd, "images/target");
  m_ball = loadImageAtPath(_pd, "images/ball");
  m_danger = loadImageAtPath(_pd, "images/danger");

  m_parchment = loadImageAtPath(_pd, "images/parchment");

  m_wheel = loadImageAtPath(_pd, "images/wheel_frame");
  m_spin[0] = loadImageAtPath(_pd, "images/wheel_inner0");
  m_spin[1] = loadImageAtPath(_pd, "images/wheel_inner1");
  m_spin[2] = loadImageAtPath(_pd, "images/wheel_inner2");

  m_ycgb = loadImageAtPath(_pd, "images/ycgb");

  m_floorArrow = loadImageTableAtPath(_pd, "images/floorArrow");
  m_clack = loadImageTableAtPath(_pd, "images/clack");
  m_playerTable = loadImageTableAtPath(_pd, "images/player");
  m_spriteMap = loadImageTableAtPath(_pd, "images/spritesheet");

  m_fontMain = loadFontAtPath(_pd, "fonts/font-Bitmore-Medieval-Bold");
  m_fontMsg = loadFontAtPath(_pd, "fonts/Roobert-9-Mono-Condensed");
  m_fontGreek = loadFontAtPath(_pd, "fonts/Greek-8");

  _pd->graphics->setFont(m_fontMain);

  for (int _w = 0; _w < 3; ++_w) { // Walls
    getSprite(_pd, _w + 0, 6, 2, 2, &m_UOuterWall[_w]);
    getSprite(_pd, _w + 4, 8, 2, 2, &m_DOuterWall[_w]);
    getSprite(_pd, 0, _w + 9, 2, 2, &m_ROuterWall[_w]);
    getSprite(_pd, 2, _w + 8, 2, 2, &m_LOuterWall[_w]);

    getSprite(_pd, 12 + (_w * 2), 12, 2, 2, &m_flagstone[_w]);
  }

  getSprite(_pd, 2, 7, 2, 1, &m_halfUpperWall[0]);
  getSprite(_pd, 2, 6, 2, 1, &m_halfUpperWall[1]);
  getSprite(_pd, 4, 8, 2, 1, &m_halfLowerWall[0]);
  getSprite(_pd, 4, 9, 2, 1, &m_halfLowerWall[1]);

  getSprite(_pd, 6, 0, 2, 2, &m_outerCorner[0]);
  getSprite(_pd, 8, 0, 2, 2, &m_outerCorner[1]);
  getSprite(_pd, 6, 2, 2, 2, &m_outerCorner[2]);
  getSprite(_pd, 8, 2, 2, 2, &m_outerCorner[3]);

  getSprite(_pd, 0, 0, 2, 2, &m_innerCorner[0]);
  getSprite(_pd, 4, 0, 2, 2, &m_innerCorner[1]);
  getSprite(_pd, 4, 4, 2, 2, &m_innerCorner[2]);
  getSprite(_pd, 0, 4, 2, 2, &m_innerCorner[3]);

  getSprite(_pd, 0, 2, 2, 2, &m_innerWall[0]);
  getSprite(_pd, 4, 2, 2, 2, &m_innerWall[1]);
  getSprite(_pd, 2, 0, 2, 2, &m_innerWall[2]);
  getSprite(_pd, 2, 4, 2, 2, &m_innerWall[3]);

  getSprite(_pd, 10, 2, 2, 2, &m_torchWall[0]);
  getSprite(_pd, 7,  4, 3, 2, &m_torchWall[1]);
  getSprite(_pd, 10, 4, 2, 3, &m_torchWall[2]);
  getSprite(_pd, 6,  6, 3, 2, &m_torchWall[3]);

  getSprite(_pd, 10, 0, 2, 2, &m_arrow_d);
  getSprite(_pd, 0, 14, 2, 2, &m_arrow_u);
  getSprite(_pd, 2, 14, 2, 2, &m_arrow_r);

  getSprite(_pd, 10, 8, 2, 2, &m_stairs);

  for (int _f = 0; _f < MAX_FLOOR; ++_f) { // Floor
    getSprite(_pd, 12 + (_f*2), 4, 2, 2, &m_floorA[_f]);
    getSprite(_pd, 12 + (_f*2), 2, 2, 2, &m_floorB[_f]);
    getSprite(_pd, 12 + (_f*2), 0, 2, 2, &m_floorC[_f]);
  }

  getSprite(_pd, 23, 6, 3, 4, &m_LOpenDoor);
  getSprite(_pd, 18, 6, 3, 4, &m_ROpenDoor);
  getSprite(_pd, 14, 6, 3, 4, &m_RShutDoor);

  getSprite(_pd, 27, 6, 1, 4, &m_LDoorstep);
  getSprite(_pd, 26, 6, 1, 4, &m_RDoorstep);

  for (int _g = 0; _g < MAX_GREEK/2; ++_g) {
    getSprite(_pd, 4 + _g, 12, 1, 1, &m_greek[_g]);
    getSprite(_pd, 4 + _g, 13, 1, 1, &m_greek[_g + MAX_GREEK/2]);
  }

  for (int _g = 0; _g < MAX_SYMBOL/2; ++_g) {
    getSprite(_pd, 24 + (_g*2), 0, 2, 2, &m_symbol[_g]);
    getSprite(_pd, 24 + (_g*2), 2, 2, 2, &m_symbol[_g + MAX_SYMBOL/2]);
  }

  int _player = 0;
  getSprite(_pd, 28, 8, 2, 2, &m_playerSprite[_player]); _player = _player + 1;
  getSprite(_pd, 30, 8, 2, 2, &m_playerSprite[_player]); _player = _player + 1;
  //
  getSprite(_pd, 28, 10, 2, 2, &m_playerSprite[_player]); _player = _player + 1;
  getSprite(_pd, 30, 10, 2, 2, &m_playerSprite[_player]); _player = _player + 1;
  //
  getSprite(_pd, 28, 12, 2, 2, &m_playerSprite[_player]); _player = _player + 1;
  getSprite(_pd, 30, 12, 2, 2, &m_playerSprite[_player]); _player = _player + 1;

  int _clutter = 0;
  getSprite(_pd, 28, 0, 2, 2, &m_clutterSprite[_clutter]); _clutter = _clutter + 1; // small 1
  getSprite(_pd, 30, 0, 2, 2, &m_clutterSprite[_clutter]); _clutter = _clutter + 1; // small 2

  getSprite(_pd, 28, 2, 2, 2, &m_clutterSprite[_clutter]); _clutter = _clutter + 1; // small 3
  getSprite(_pd, 30, 2, 2, 2, &m_clutterSprite[_clutter]); _clutter = _clutter + 1; // small 4

  getSprite(_pd, 28, 4, 2, 2, &m_clutterSprite[_clutter]); _clutter = _clutter + 1; // small 5
  getSprite(_pd, 30, 4, 2, 2, &m_clutterSprite[_clutter]); _clutter = _clutter + 1; // small 6

  getSprite(_pd, 28, 6, 2, 2, &m_clutterSprite[_clutter]); _clutter = _clutter + 1; // small 7
  getSprite(_pd, 30, 6, 2, 2, &m_clutterSprite[_clutter]); _clutter = _clutter + 1; // small 8

  getSprite(_pd, 24, 10,  2, 4, &m_clutterSprite[_clutter]); _clutter = _clutter + 1; // med 1
  getSprite(_pd, 26, 10,  2, 4, &m_clutterSprite[_clutter]); _clutter = _clutter + 1; // med 2

  getSprite(_pd, 20, 12,  1, 2, &m_tapestrySprite[0]);
  getSprite(_pd, 21, 12,  1, 2, &m_tapestrySprite[1]);
  getSprite(_pd, 22, 12,  1, 2, &m_tapestrySprite[2]);
  getSprite(_pd, 20, 10,  4, 2, &m_shieldSprite);

  getSprite(_pd, 20, 0, 4, 6, &m_guardian);
  getSprite(_pd, 12, 6, 2, 2, &m_blockWall[0]);
  getSprite(_pd, 12, 8, 2, 2, &m_blockWall[1]);
  getSprite(_pd, 12, 10, 2, 2, &m_blockWall[2]);
  getSprite(_pd, 10, 10, 2, 2, &m_block);
  getSprite(_pd, 8, 12, 4, 2, &m_fire[0]);
  getSprite(_pd, 10, 7, 2, 1, &m_fire[1]);

  getSprite(_pd, 6, 4, 1, 2, &m_bridge[0]);
  getSprite(_pd, 9, 6, 1, 2, &m_bridge[1]);
  getSprite(_pd, 14, 10, 1, 2, &m_bridge[2]);

  getSprite(_pd, 8, 10, 2, 2, &m_chest[0]); // bad
  getSprite(_pd, 4, 14, 2, 2, &m_chest[1]); // good
  getSprite(_pd, 4, 10, 4, 2, &m_table);
  getSprite(_pd, 2, 2, 2, 2, &m_black);

  getSprite(_pd, 16, 10, 2, 2, &m_treasure[0]);
  getSprite(_pd, 18, 10, 2, 2, &m_treasure[1]);
  getSprite(_pd, 23, 12, 1, 1, &m_treasure[2]);
}

void deinitSprite() {
}
