#include "math.h"
#include "render.h"
#include "sound.h"
#include "patterns.h"
#include "game.h"

#include "pd_api.h"

void drawBitmap(PlaydateAPI* _pd, LCDBitmap* _bitmap, int _x, int _y) {
  drawBitmapAbs(_pd, _bitmap, _x * SIZE, _y * SIZE);
}

void drawBitmapAbs(PlaydateAPI* _pd, LCDBitmap* _bitmap, int _x, int _y) {
  _pd->graphics->drawBitmap(_bitmap, _x, _y, 0);
}

void drawBitmapAbsRot(PlaydateAPI* _pd, LCDBitmap* _bitmap, int _x, int _y, float _rot) {
  _pd->graphics->drawRotatedBitmap(_bitmap,
    /*x*/ _x, /*y*/ _y, /*degrees*/ _rot,
    /*centerx*/ 0.5, /*centery*/ 0.5, /*xscale*/ 1.0, /*yscale*/ 1.0);
}

void drawCBitmap(PlaydateAPI* _pd, CBitmap* _cbitmap, int _x, int _y) {
  for (int _ww = 0; _ww < _cbitmap->w; ++_ww) {
    for (int _hh = 0; _hh < _cbitmap->h; ++_hh) {
      int _loc = (_hh * CBITMAP_MAX) + _ww;
      LCDBitmap* _region = _cbitmap->bitmap[_loc];
      drawBitmap(_pd, _region, _x + _ww, _y + _hh);
    }
  }
}

void drawCBitmapAbs(PlaydateAPI* _pd, CBitmap* _cbitmap, int _x, int _y) {
  for (int _ww = 0; _ww < _cbitmap->w; ++_ww) {
    for (int _hh = 0; _hh < _cbitmap->h; ++_hh) {
      int _loc = (_hh * CBITMAP_MAX) + _ww;
      LCDBitmap* _region = _cbitmap->bitmap[_loc];
      drawBitmapAbs(_pd, _region, _x + (_ww * SIZE), _y + (_hh * SIZE));
    }
  }
}

float g_ycgb_rotIconAngle = 0.0;
int g_ycgb_fadeProgress = 0;
int g_ycgb_fadePattern = 0;

void renderGameFrame(PlaydateAPI* _pd) {
  drawBitmapAbs(_pd, m_borderL, 0, 0);
  drawBitmapAbs(_pd, m_borderR, 144+128, 0);
  _pd->graphics->fillRect(128, 0, 144, 36, kColorBlack);
  _pd->graphics->fillRect(128, 52+168, 144, 20, kColorBlack);
  if (m_dungeon.m_rooms[ m_dungeon.m_level ][ m_dungeon.m_room ] == kStart) {
    // version text: the font always draws its own baked ink (black), so
    // requesting kDrawModeFillWhite over the plain black fill above would
    // be invisible on this shim (see this port's README) - a small white
    // box behind it, same fix already established by several prior ports.
    _pd->graphics->fillRect(48, 2, 32, 12, kColorWhite);
    PDRect _vb;
    _vb.x = 48; _vb.y = 0; _vb.width = 32; _vb.height = 16;
    renderText(_pd, "v2.0i", &_vb, kDrawModeFillBlack);

    PDRect _b;
    _b.x = 8; _b.y = 52; _b.width = 96+16; _b.height = 128+8;
    renderTextInFrame(_pd, "Best", &_b);
    _b.y += 16;
    renderText(_pd, "Played In", &_b, kDrawModeFillBlack);
    _b.y += 16;
    renderText(_pd, "Portrait", &_b, kDrawModeFillBlack);
    _b.y += 16;
    renderText(_pd, "Mode!", &_b, kDrawModeFillBlack);
    float rot = g_ycgb_rotIconAngle;
    rot -= 4.0;
    if (rot < -90.0) rot = 90.0;
    g_ycgb_rotIconAngle = rot;
    float _drawRot = rot;
    if (rot > 0.0) _drawRot = -90.0;
    drawBitmapAbsRot(_pd, m_rotate, 64, 128+5+20, _drawRot);
  }
}

void renderClear(PlaydateAPI* _pd, bool transparentCentre) {
  if (transparentCentre) {
    _pd->graphics->clear((LCDColor)(&kColorChekerboard[0]));
    _pd->graphics->fillRect(0, 0, SIZE*18, SIZE*2, kColorBlack);
    _pd->graphics->fillRect(0, 0, SIZE*2, SIZE*21, kColorBlack);
    _pd->graphics->fillRect(0, SIZE*20, SIZE*18, SIZE*(2+1), kColorBlack); // Extend the bottom
    _pd->graphics->fillRect(SIZE*17, 0, SIZE*1, SIZE*21, kColorBlack);
  } else {
    _pd->graphics->clear((LCDColor)(&kColorChekerboard[0]));
    _pd->graphics->fillRect(0, 0, SIZE*19, SIZE*24, kColorBlack);
  }
}

void renderBlack(PlaydateAPI* _pd) {
  _pd->graphics->fillRect(0, 0, SIZE*19, SIZE*24, kColorBlack);
}


void renderArrows(PlaydateAPI* _pd, int _x, int _yStart, int _yAdd) {
  renderArrows2(_pd, _x, _yStart, _yAdd, 1, 1, 1, false);
}

void renderArrows2(PlaydateAPI* _pd, int _x, int _yStart, int _yAdd, bool _0, bool _1, bool _2, bool _force) {
  if ((getGameState() == kAwaitInput || getGameState() == kLevelSpecificWButtons) && (_force || getFrameCount() < ANIM_FPS/2)) {
    if (_0) drawCBitmap(_pd, &m_arrow_u, _x, _yStart);
    if (_1) drawCBitmap(_pd, &m_arrow_r, _x, _yStart + _yAdd);
    if (_2) drawCBitmap(_pd, &m_arrow_d, _x, _yStart + _yAdd + _yAdd);
  }
}

void renderHintNumber(PlaydateAPI* _pd, PDRect* _r, int _value, bool _invert) {
  int[8] _hintText;
  _hintText[0] = 0;
  ycgb_appendInt(_hintText, _value);
  renderBorderText(_pd, _r, m_fontMain, _hintText, 1, _invert);
}

void renderClutter(PlaydateAPI* _pd) {
  int _hint = m_dungeon.m_roomGiveHint[ m_dungeon.m_level ][ m_dungeon.m_room];
  int _hintValue = m_dungeon.m_roomGiveHintValue[ m_dungeon.m_level ][ m_dungeon.m_room];
  for (int _c = 0; _c < m_clutter.m_nClutter; ++_c) {
    if (_c == 0 && _hint == kGreekLetter) {
      drawCBitmap(_pd, getClutter(true), m_clutter.m_position_x[_c], m_clutter.m_position_y[_c]);
      int _px = (m_clutter.m_position_x[_c] * SIZE) + 4;
      int _py = (m_clutter.m_position_y[_c] * SIZE) + 2;
      if (getFlash(false)) _pd->graphics->setDrawMode(kDrawModeInverted);
      drawCBitmapAbs(_pd, &m_greek[ _hintValue ], _px, _py);
      _pd->graphics->setDrawMode(kDrawModeCopy);
    } else if (_c == 0 && _hint == kNumber) {
      drawCBitmap(_pd, getClutter(true), m_clutter.m_position_x[_c], m_clutter.m_position_y[_c]);
      PDRect r;
      r.x = m_clutter.m_position_x[_c] * SIZE; r.y = (m_clutter.m_position_y[_c] * SIZE)+3; r.width = 16; r.height = 16;
      renderHintNumber(_pd, &r, _hintValue, /*invert*/getFlash(false));
    } else {
      drawCBitmap(_pd, getClutter(false), m_clutter.m_position_x[_c], m_clutter.m_position_y[_c]);
    }
  }
}

void renderProgressBar(PlaydateAPI* _pd, bool isRotated) {
  _pd->graphics->setLineCapStyle(kLineCapStyleRound);
  if (isRotated) {
    int _x1 = SIZE;
    int _y1 = 0;
    int _x2 = SIZE;
    int _y2 = ( (240/2) * m_dungeon.m_roomsVisited ) / m_dungeon.m_totalRooms;
    _pd->graphics->drawLine(_x1, _y1, _x2, _y2, /*width=*/ 4, kColorWhite);
  } else {
    int _x1 = 0;
    int _w = 144;
    int _x2 = ( _w * m_dungeon.m_roomsVisited ) / m_dungeon.m_totalRooms;
    int _h = 168;
    _pd->graphics->drawLine(_x1, _h, _x1 + _x2, _h, /*width=*/ 4, kColorWhite);
  }
}

void renderStandingStoneFloor(PlaydateAPI* _pd) {
  renderLinePath(_pd, 4, 10,   7, 6); // to upper
  renderLinePath(_pd, 4, 10,   15, 10); // straight accross
  renderLinePath(_pd, 4, 10,   7, 14); // to lower

  renderLinePath(_pd, 7, 6,    15, 6); //upper accross
  renderLinePath(_pd, 7, 14,   15, 14); // lower accross

  renderLinePath(_pd, 11, 6,    11, 14); // middle down

  renderLinePath(_pd, 7, 6,    15, 14); // cross \.
  renderLinePath(_pd, 7, 14,   15, 6); // cross /

  renderLinePath(_pd, 7, 10,   11, 6);  //diamond
  renderLinePath(_pd, 7, 10,   11, 14);
  renderLinePath(_pd, 11, 6,   15, 10);
  renderLinePath(_pd, 11, 14,  15, 10);
}


void renderStandingStoneGrid(PlaydateAPI* _pd,
  int* _coloursA,
  int* _coloursB,
  int* _coloursC,
  int* _correct,
  int _state,
  bool _isPattern)
{
  int _st = kCircle;

  renderStandingStone(_pd, 4, 10, kColorWhite, _st);

  if (_isPattern) {

    //x:7,11,15
    //y:6,10,14
    _st = _coloursA[ _correct[0] ];

    renderStandingStone(_pd, 7, 6, kColorWhite, _coloursA[0]); // Left col
    renderStandingStone(_pd, 7, 10, kColorWhite, _coloursA[1]); // Middle col
    renderStandingStone(_pd, 7, 14, kColorWhite, _coloursA[2]); // Right col

    if (_state > 6) {
      renderStandingStone(_pd, 11, 6, kColorWhite, _st);
      renderStandingStone(_pd, 11, 10, kColorWhite, _st);
      renderStandingStone(_pd, 11, 14, kColorWhite, _st);
    }
    if (_state > 8) {
      renderStandingStone(_pd, 15, 6, kColorWhite, _st);
      renderStandingStone(_pd, 15, 10, kColorWhite, _st);
      renderStandingStone(_pd, 15, 14, kColorWhite, _st);
    }

  } else {

    for (int _s = 0; _s < 3; ++_s) {
      renderStandingStone(_pd, 7, 6 + (4 * _s), getShieldColor(_coloursA[_s]), _st); // Top row
      renderStandingStone(_pd, 11, 6 + (4 * _s), getShieldColor(_coloursB[_s]), _st); // Middle row
      renderStandingStone(_pd, 15, 6 + (4 * _s), getShieldColor(_coloursC[_s]), _st); // Bottom row
    }
  }

}

void renderLinePath(PlaydateAPI* _pd, int _x1, int _y1, int _x2, int _y2) {
  // Draw GColorDarkGray width=7 then GColorLightGray width=3
  _pd->graphics->drawLine(_x1*SIZE, _y1*SIZE, _x2*SIZE, _y2*SIZE, /*width=*/ 7, kColorBlack); // TODO, use gray
  _pd->graphics->drawLine(_x1*SIZE, _y1*SIZE, _x2*SIZE, _y2*SIZE, /*width=*/ 3, kColorWhite);
}

#define L_W ((SIZE*3)/2)
void renderPatternLine(PlaydateAPI* _pd, float _x, float _y, float _a, LCDColor _c1, LCDColor _c2, int _w1, int _w2) {
  int _x1 = (int)(_x*SIZE + (float)(L_W*sin(_a)));
  int _y1 = (int)(_y*SIZE + (float)(L_W*cos(_a)));
  int _x2 = (int)(_x*SIZE + (float)(L_W*sin(_a + pi)));
  int _y2 = (int)(_y*SIZE + (float)(L_W*cos(_a + pi)));
  _pd->graphics->drawLine(_x1, _y1, _x2, _y2, /*width=*/ _w1, _c1);
  _pd->graphics->drawLine(_x1, _y1, _x2, _y2, /*width=*/ _w2, _c2);
}

void renderPatternUnder(PlaydateAPI* _pd, float _x, float _y, int _id1, int _id2) {
  _x *= SIZE;
  _y *= SIZE;
  if (_id2 == 0) { _y -= SIZE; }
  else if (_id2 == 1) { _y += SIZE; _x -= SIZE; }
  else if (_id2 == 2) { _y += SIZE; _x += SIZE; }

  if (_id1 == kTriangle) {
    _pd->graphics->fillEllipse(_x - SIZE+0, _y - SIZE+0, (SIZE*2)-0, (SIZE*2)-0, 0, 0, kColorBlack);
    _pd->graphics->fillEllipse(_x - SIZE+1, _y - SIZE+1, (SIZE*2)-2, (SIZE*2)-2, 0, 0, kColorWhite);
    _pd->graphics->fillEllipse(_x - SIZE+2, _y - SIZE+2, (SIZE*2)-4, (SIZE*2)-4, 0, 0, kColorBlack);
  } else if (_id1 == kCircle) {
    if (_id2 == 1) { _x += SIZE/2; _y -= SIZE/2; }
    else if (_id2 == 2) { _x -= SIZE/2; _y -= SIZE/2; }
    _pd->graphics->fillRect(_x - SIZE+0, _y - SIZE+0, (SIZE*2)-0, (SIZE*2)-0, kColorBlack);
    _pd->graphics->fillRect(_x - SIZE+1, _y - SIZE+1, (SIZE*2)-2, (SIZE*2)-2, kColorWhite);
    _pd->graphics->fillRect(_x - SIZE+2, _y - SIZE+2, (SIZE*2)-4, (SIZE*2)-4, kColorBlack);
  } else if (_id1 == kSquare) {
    if (_id2 == 0) { _y -= 5; }
    else if (_id2 == 1) { _y -= SIZE; _x -= 5; }
    else if (_id2 == 2) { _y -= SIZE; _x += 5; }
    if (_id2 == 0) { // Top
      _pd->graphics->fillTriangle(_x, _y - SIZE+0,
        _x - SIZE+0, _y + SIZE-0,
        _x + SIZE-0, _y + SIZE-0,
        kColorBlack);
      _pd->graphics->fillTriangle(_x, _y - SIZE+2,
        _x - SIZE+1, _y + SIZE-1,
        _x + SIZE-1, _y + SIZE-1,
        kColorWhite);
      _pd->graphics->fillTriangle(_x, _y - SIZE+4,
        _x - SIZE+3, _y + SIZE-2,
        _x + SIZE-3, _y + SIZE-2,
        kColorBlack);
    } else if (_id2 == 1) { // Bottom left
      _pd->graphics->fillTriangle(_x - SIZE+0, _y,
        _x + SIZE-0, _y - SIZE+0,
        _x + SIZE-0, _y + SIZE-0,
        kColorBlack);
      _pd->graphics->fillTriangle(_x - SIZE+2, _y,
        _x + SIZE-1, _y - SIZE+1,
        _x + SIZE-1, _y + SIZE-1,
        kColorWhite);
      _pd->graphics->fillTriangle(_x - SIZE+4, _y,
        _x + SIZE-2, _y - SIZE+3,
        _x + SIZE-2, _y + SIZE-3,
        kColorBlack);
    } else if (_id2 == 2) { // Bottom right
      _pd->graphics->fillTriangle(_x + SIZE-0, _y,
        _x - SIZE+0, _y - SIZE+0,
        _x - SIZE+0, _y + SIZE-0,
        kColorBlack);
      _pd->graphics->fillTriangle(_x + SIZE-2, _y,
        _x - SIZE+1, _y - SIZE+1,
        _x - SIZE+1, _y + SIZE-1,
        kColorWhite);
      _pd->graphics->fillTriangle(_x + SIZE-4, _y,
        _x - SIZE+2, _y - SIZE+3,
        _x - SIZE+2, _y + SIZE-3,
        kColorBlack);
    }
  }
}

void renderStandingStone(PlaydateAPI* _pd, float _x, float _y, LCDColor _c, int _st) {
  _x *= SIZE;
  _y *= SIZE;
  // Fill GColorLightGray, then SIZE-2 with GColorBlack then SIZE-4 with c
  if (_st == kCircle) {
    _pd->graphics->fillEllipse(_x - SIZE+0, _y - SIZE+0, (SIZE*2)-0, (SIZE*2)-0, 0, 0, kColorWhite);
    _pd->graphics->fillEllipse(_x - SIZE+1, _y - SIZE+1, (SIZE*2)-2, (SIZE*2)-2, 0, 0, kColorBlack);
    _pd->graphics->fillEllipse(_x - SIZE+2, _y - SIZE+2, (SIZE*2)-4, (SIZE*2)-4, 0, 0, _c);
  } else if (_st == kSquare) {
    _pd->graphics->fillRect(_x - SIZE+0, _y - SIZE+0, (SIZE*2)-0, (SIZE*2)-0, kColorWhite);
    _pd->graphics->fillRect(_x - SIZE+1, _y - SIZE+1, (SIZE*2)-2, (SIZE*2)-2, kColorBlack);
    _pd->graphics->fillRect(_x - SIZE+2, _y - SIZE+2, (SIZE*2)-4, (SIZE*2)-4, _c);
  } else if (_st == kTriangle) {
    _pd->graphics->fillTriangle(_x, _y - SIZE+0,
      _x - SIZE+0, _y + SIZE-0,
      _x + SIZE-0, _y + SIZE-0,
      kColorWhite);

    _pd->graphics->fillTriangle(_x, _y - SIZE+2,
      _x - SIZE+1, _y + SIZE-1,
      _x + SIZE-1, _y + SIZE-1,
      kColorBlack);

    _pd->graphics->fillTriangle(_x, _y - SIZE+4,
      _x - SIZE+3, _y + SIZE-2,
      _x + SIZE-3, _y + SIZE-2,
      _c);
  }
}

void renderBoxGrid(PlaydateAPI* _pd, int* _coloursA, int* _coloursB, int* _coloursC, int* _offset) {
  int _o = 0;
  for (int _s = 0; _s < 3; ++_s) {
    renderBoxGridBox(_pd, 5, 5 + (4 * _s), getShieldColor(_coloursA[_s]), _offset[_o]); _o = _o + 1; // Top row
    renderBoxGridBox(_pd, 8, 5 + (4 * _s), getShieldColor(_coloursB[_s]), _offset[_o]); _o = _o + 1; // Middle row
    renderBoxGridBox(_pd, 11, 5 + (4 * _s), getShieldColor(_coloursC[_s]), _offset[_o]); _o = _o + 1; // Bottom row
  }

}

void renderBoxGridBox(PlaydateAPI* _pd, int _x1, int _y1, LCDColor _c, int _offset) {
  drawCBitmapAbs(_pd, &m_clutterSprite[2], _x1*SIZE + _offset, _y1*SIZE + _offset);
  _pd->graphics->fillRect(_x1*SIZE + 4 + _offset, _y1*SIZE + 2 + _offset, SIZE, SIZE, _c);
}


void renderGreekText(PlaydateAPI* _pd, int* _msg, int _i) {
  PDRect _b;
  _b.x = 8*SIZE; _b.y = 5*SIZE + (4*_i*SIZE); _b.width = 6*SIZE; _b.height = 2*SIZE;
  int _text_y_offset = 2;
  // custom-registered font always draws its own baked ink (black), which
  // already matches this level's own white parchment background - no
  // setDrawMode-vs-font-color mismatch here, unlike renderGameFrame's
  // version text above.
  _pd->graphics->setFont(m_fontGreek);
  int _len = _pd->graphics->getTextWidth(m_fontGreek, _msg, strlen(_msg), kUTF8Encoding, /*tracking*/ 0);
  _b.x += (_b.width - _len)/2;
  _pd->graphics->drawText(_msg, strlen(_msg), kUTF8Encoding, _b.x, _b.y + _text_y_offset);
}

void renderGreekFrames(PlaydateAPI* _pd, int* _a, int* _b, int* _c) {
  PDRect _rect;
  _rect.x = 8*SIZE; _rect.y = 5*SIZE; _rect.width = 6*SIZE; _rect.height = 2*SIZE;
  for (int _i = 0; _i < 3; ++_i) {
    _pd->graphics->fillRect(_rect.x, _rect.y, _rect.width, _rect.height, kColorWhite);
    _pd->graphics->drawRect(_rect.x+2, _rect.y+2, _rect.width-4, _rect.height-4, kColorBlack);
    drawBitmapAbs(_pd, m_parchment, _rect.x - 8, _rect.y - 4);
    _rect.y += 4*SIZE;
  }
  renderGreekText(_pd, _a, 0);
  renderGreekText(_pd, _b, 1);
  renderGreekText(_pd, _c, 2);

}

void renderFrame(PlaydateAPI* _pd, PDRect* _bPtr) {
  PDRect _b = *_bPtr;
  _pd->graphics->fillRect(_b.x, _b.y, _b.width, _b.height, kColorBlack);
  _pd->graphics->drawRect(_b.x+2, _b.y+2, _b.width-4, _b.height-4, kColorWhite);
}

void renderTextInFrame(PlaydateAPI* _pd, int* _msg, PDRect* _bPtr) {
  PDRect _b = *_bPtr;
  _pd->graphics->fillRect(_b.x, _b.y, _b.width, _b.height, kColorWhite);
  _pd->graphics->drawRect(_b.x+2, _b.y+2, _b.width-4, _b.height-4, kColorBlack);
  renderText(_pd, _msg, &_b, kDrawModeFillBlack);
}

void renderText(PlaydateAPI* _pd, int* _msg, PDRect* _bPtr, LCDBitmapDrawMode _dm) {
  PDRect _b = *_bPtr;
  int _text_y_offset = SIZE*2;
  _pd->graphics->setDrawMode(_dm);
  _pd->graphics->setFont(m_fontMsg);
  int _len = _pd->graphics->getTextWidth(m_fontMsg, _msg, strlen(_msg), kASCIIEncoding, /*tracking*/ 0);
  _b.x += (_b.width - _len)/2;
  _pd->graphics->drawText(_msg, strlen(_msg), kASCIIEncoding, _b.x, _b.y + _text_y_offset);
  _pd->graphics->setDrawMode(kDrawModeCopy);
}

void renderMessage(PlaydateAPI* _pd, int* _msg, bool _isRotated) {
  int _x = 0;
  int _w = 18*SIZE;
  if (_isRotated) { _x = SIZE*3; _w = 15*SIZE; }
  PDRect _b;
  _b.x = _x; _b.y = 8*SIZE; _b.width = _w; _b.height = 5*SIZE;
  _pd->graphics->setFont(m_fontMain);
  renderTextInFrame(_pd, _msg, &_b);
}

void renderWalls(PlaydateAPI* _pd, bool _l, bool _rA, bool _rB, bool _rC) {
  drawCBitmap(_pd, &m_outerCorner[0], 1, 0);
  drawCBitmap(_pd, &m_outerCorner[1], 15, 0);
  drawCBitmap(_pd, &m_outerCorner[2], 1, 18);
  drawCBitmap(_pd, &m_outerCorner[3], 15, 18);
  bool _torches = (rand() % 2 == 0);
  for (int _x = 3; _x < 15; _x += 2) {  //Draw top and bottom wall
    if (_torches && (_x == 5 || _x == 11)) {
      drawCBitmap(_pd, &m_torchWall[0], _x, 0);
      drawCBitmap(_pd, &m_torchWall[2], _x, 18);
    } else {
      drawCBitmap(_pd, getOuterWall(0), _x, 0); // top
      drawCBitmap(_pd, getOuterWall(2), _x, 18);
    }
  }
  _torches = (rand() % 2 == 0);
  for (int _y = 2; _y < 18; _y += 2) { // Draw left wall
    if (_y == 8 && _l == true) {
      drawCBitmap(_pd, &m_LOpenDoor, 0,  _y);
      _y += 2;
    } else if (_torches && (_y == 6 || _y == 12)) {
      drawCBitmap(_pd, &m_torchWall[1], 0,  _y);
    } else {
      drawCBitmap(_pd, getOuterWall(1), 1,  _y);
    }
  }
  _torches = (rand() % 2 == 0);
  for (int _y = 2; _y < 18; _y += 2) { // draw right wall
    int _open = rand() % 2; // zero=wall, 1=closed door, 2=open door
    if (_y == 4) { if (_rA == true) _open = 2; }
    else if (_y == 8) { if (_rB == true) _open = 2; }
    else if (_y == 12) { if (_rC == true) _open = 2; }
    else { _open = 0; }
    if (_open == 1) {
      drawCBitmap(_pd, &m_RShutDoor, 15,  _y);
      _y += 2;
    } else if (_open == 2) {
      drawCBitmap(_pd, &m_ROpenDoor, 15,  _y);
      _y += 2;
    } else if (_torches && (_y == 2 || _y == 16)) {
      drawCBitmap(_pd, &m_torchWall[3], 15,  _y);
    } else {
      drawCBitmap(_pd, getOuterWall(3), 15, _y);
    }
  }
}

void renderWallClutter(PlaydateAPI* _pd) {
    int _hint = m_dungeon.m_roomGiveHint[ m_dungeon.m_level ][ m_dungeon.m_room];
    int _hintValue = m_dungeon.m_roomGiveHintValue[ m_dungeon.m_level ][ m_dungeon.m_room];
    int _r = 4 + (rand()%6);
    if (_hint == kShield) {   // Check shield
      int _px = (_r + 1) * SIZE;
      int _py = SIZE;
      int _w = 8;
      if (getFlash(false)) _pd->graphics->setDrawMode(kDrawModeInverted);
      drawCBitmap(_pd, &m_shieldSprite, _r, 0);
      _pd->graphics->setDrawMode(kDrawModeCopy);
      _pd->graphics->fillEllipse(_px - _w/2, _py - _w/2, /*sizeH*/_w, /*sizeV*/_w, /*aStart*/0, /*aEnd*/0, getShieldColor(getShieldA(_hintValue)));
      _pd->graphics->drawEllipse(_px - _w/2, _py - _w/2, _w, _w, /*lineWidth*/1, 0, 0, kColorBlack);
      _px += SIZE*2;
      _pd->graphics->fillEllipse(_px - _w/2, _py - _w/2, /*sizeH*/_w, /*sizeV*/_w, /*aStart*/0, /*aEnd*/0, getShieldColor(getShieldC(_hintValue)));
      _pd->graphics->drawEllipse(_px - _w/2, _py - _w/2, _w, _w, /*lineWidth*/1, 0, 0, kColorBlack);
      _px -= SIZE;
      _pd->graphics->fillEllipse(_px - _w/2, _py - _w/2, /*sizeH*/_w, /*sizeV*/_w, /*aStart*/0, /*aEnd*/0, getShieldColor(getShieldB(_hintValue)));
      _pd->graphics->drawEllipse(_px - _w/2, _py - _w/2, _w, _w, /*lineWidth*/1, 0, 0, kColorBlack);
    } else if (_hint == kSpell) { // Check spell
      drawCBitmap(_pd, &m_tapestrySprite[0], _r, 0);
      for (int _i=1; _i<5; ++_i) drawCBitmap(_pd, &m_tapestrySprite[1], _r+_i, 0);
      drawCBitmap(_pd, &m_tapestrySprite[2], _r+5, 0);
      PDRect rect;
      rect.x = _r * SIZE; rect.y = 4; rect.width = 48; rect.height = 16;
      renderBorderText(_pd, &rect, m_fontMain, m_spellNames[_hintValue], 1, /*invert*/getFlash(false));
    } else if (_hint == kSymbol) { // Check symbol
      if (getFlash(false)) _pd->graphics->setDrawMode(kDrawModeInverted);
      drawCBitmap(_pd, &m_symbol[_hintValue], _r, 18);
      _pd->graphics->setDrawMode(kDrawModeCopy);
    }
}

void renderSawFloor(PlaydateAPI* _pd, int _offset) {
  int _level = m_dungeon.m_level;
  for (int _x = 0; _x < 20; _x += 2) {
    for (int _y = 6; _y < 12; _y += 2) {
      drawCBitmapAbs(_pd, getFloor(false, _level), (_x*SIZE) - _offset, _y*SIZE);
    }
    drawCBitmapAbs(_pd, &m_halfUpperWall[0], (_x*SIZE) - _offset, 5*SIZE);
    drawCBitmapAbs(_pd, &m_halfLowerWall[0], (_x*SIZE) - _offset, 12*SIZE);
  }
}

void renderSawWalls(PlaydateAPI* _pd, int _offset) {
  _pd->graphics->fillRect(0, 0, SIZE*19, SIZE*2, kColorBlack);
  _pd->graphics->fillRect(0, SIZE*15, SIZE*19, SIZE*6, kColorBlack);
  for (int _x = 0; _x < 20; _x += 2) {
    drawCBitmapAbs(_pd, &m_halfUpperWall[1], (_x*SIZE) - _offset, 4*SIZE);
    drawCBitmapAbs(_pd, &m_halfLowerWall[1], (_x*SIZE) - _offset, 13*SIZE);
    drawCBitmapAbs(_pd, &m_black, (_x*SIZE) - _offset, 2*SIZE);
    drawCBitmapAbs(_pd, &m_black, (_x*SIZE) - _offset, 14*SIZE);

  }
}

void renderShortcutFloor(PlaydateAPI* _pd) {
  int _level = m_dungeon.m_level;
  for (int _x = 0; _x < 20; _x += 2) {
    drawCBitmapAbs(_pd, getFloor(true, _level), (_x*SIZE), 8*SIZE);
    drawCBitmapAbs(_pd, &m_halfUpperWall[0], (_x*SIZE), 7*SIZE);
    drawCBitmapAbs(_pd, &m_halfLowerWall[0], (_x*SIZE), 10*SIZE);
  }
}

void renderShortcutWalls(PlaydateAPI* _pd) {
  _pd->graphics->fillRect(0, 0, SIZE*19, SIZE*6, kColorBlack);
  _pd->graphics->fillRect(0, SIZE*13, SIZE*19, SIZE*8, kColorBlack);
  for (int _x = 0; _x < 20; _x += 2) {
    drawCBitmapAbs(_pd, &m_halfUpperWall[1], (_x*SIZE), 6*SIZE);
    drawCBitmapAbs(_pd, &m_halfLowerWall[1], (_x*SIZE), 11*SIZE);
    drawCBitmapAbs(_pd, &m_black, (_x*SIZE), 4*SIZE);
    drawCBitmapAbs(_pd, &m_black, (_x*SIZE), 12*SIZE);
  }
}

void renderFloor(PlaydateAPI* _pd, int _mode) {
  int _level = m_dungeon.m_level;
  for (int _x = 3; _x < 15; _x += 2) {
    if (_mode == 1 && !(_x == 3 || _x == 13)) continue; // Pit
    int _l = _level;
    if (_mode == 2 && (_x == 5 || _x == 9 || _x == 13)) _l = (_level + 1) % 3; // spikes
    for (int _y = 2; _y < 18; _y += 2) {
      drawCBitmap(_pd, getFloor(true, _l), _x, _y);
    }
  }
  if (_mode == 1) { // Pit with one space on either side
    for (int _y = 4; _y < 16; _y += 2) {
      drawCBitmap(_pd, &m_innerWall[0], 5,  _y);
      drawCBitmap(_pd, &m_innerWall[1], 11, _y);
    }
    drawCBitmap(_pd, &m_innerCorner[0], 5,  2);
    drawCBitmap(_pd, &m_innerCorner[1], 11, 2);
    drawCBitmap(_pd, &m_innerCorner[2], 11, 16);
    drawCBitmap(_pd, &m_innerCorner[3], 5,  16);
    drawCBitmap(_pd, &m_innerWall[2], 7, 2);
    drawCBitmap(_pd, &m_innerWall[2], 9, 2);
    drawCBitmap(_pd, &m_innerWall[3], 7, 16);
    drawCBitmap(_pd, &m_innerWall[3], 9, 16);
  }
  // Extra bits where the doors can go
  drawCBitmap(_pd, &m_LDoorstep, 2, 8); // TODO this on its own call
  drawCBitmap(_pd, &m_RDoorstep, 15, 4);
  drawCBitmap(_pd, &m_RDoorstep, 15, 8);
  drawCBitmap(_pd, &m_RDoorstep, 15, 12);
}

void renderPit(PlaydateAPI* _pd) {
  for (int _y = 4; _y < 16; _y += 2) {
    drawCBitmap(_pd, &m_innerWall[0], 3,  _y);
    drawCBitmap(_pd, &m_innerWall[1], 13, _y);
  }
  for (int _x = 5; _x < 15; _x += 2) {
    drawCBitmap(_pd, &m_innerWall[2], _x, 2);
    drawCBitmap(_pd, &m_innerWall[3], _x, 16);
  }
  drawCBitmap(_pd, &m_innerCorner[0], 3,  2);
  drawCBitmap(_pd, &m_innerCorner[1], 13, 2);
  drawCBitmap(_pd, &m_innerCorner[2], 13, 16);
  drawCBitmap(_pd, &m_innerCorner[3], 3,  16);

  // Extra bits where the doors can go
  drawCBitmap(_pd, &m_LDoorstep, 2, 8); // TODO this on its own call
  drawCBitmap(_pd, &m_RDoorstep, 15, 4);
  drawCBitmap(_pd, &m_RDoorstep, 15, 8);
  drawCBitmap(_pd, &m_RDoorstep, 15, 12);
}

void renderFinalPit(PlaydateAPI* _pd) {
  for (int _w = 0; _w < 4; ++_w) { //0=l, 1=r
    drawCBitmap(_pd, &m_innerWall[0], 7, 6 + (_w*2));
    drawCBitmap(_pd, &m_innerWall[1], 9, 6 + (_w*2));
    if (_w >= 2) continue;
    drawCBitmap(_pd, &m_innerWall[2], 9 + (_w*2), 2);
    drawCBitmap(_pd, &m_innerWall[3], 9 + (_w*2), 6);
    drawCBitmap(_pd, &m_innerWall[2], 9 + (_w*2), 12);
    drawCBitmap(_pd, &m_innerWall[3], 9 + (_w*2), 16);
  }

  drawCBitmap(_pd, &m_innerWall[0], 7, 4);
  drawCBitmap(_pd, &m_innerWall[1], 13, 4);

  drawCBitmap(_pd, &m_innerWall[0], 7, 14);
  drawCBitmap(_pd, &m_innerWall[1], 13, 14);

  drawCBitmap(_pd, &m_innerCorner[0], 7, 2);
  drawCBitmap(_pd, &m_innerCorner[1], 13, 2);
  drawCBitmap(_pd, &m_innerCorner[2], 13, 16);
  drawCBitmap(_pd, &m_innerCorner[3], 7, 16);

  drawCBitmap(_pd, &m_innerCorner[2], 13, 6);
  drawCBitmap(_pd, &m_innerCorner[1], 13, 12);

  drawCBitmap(_pd, &m_outerCorner[0], 9, 6);
  drawCBitmap(_pd, &m_outerCorner[2], 9, 12);

  drawCBitmap(_pd, &m_black, 9, 14);
  drawCBitmap(_pd, &m_black, 11, 14);
  drawCBitmap(_pd, &m_black, 9, 4);
  drawCBitmap(_pd, &m_black, 11, 4);
}

void renderPlayer(PlaydateAPI* _pd) {
  int _pos_x = m_player.m_position_x;
  int _pos_y = m_player.m_position_y;
  if (m_player.m_playerFrame == 1 || m_player.m_playerFrame == 4) --_pos_y;
  LCDBitmap* _ps = _pd->graphics->getTableBitmap(m_playerTable, m_player.m_playerFrame);
  if (m_player.m_rotation != 0.0) {
    drawBitmapAbsRot(_pd, _ps, _pos_x + 8, _pos_y + 8, m_player.m_rotation);
  } else {
    drawBitmapAbs(_pd, _ps, _pos_x, _pos_y);
  }
}

void renderBomb(PlaydateAPI* _pd, int _bomb, int _location) {
  int _off = 0;
  if (_bomb == 3) _off = 1;
  if (getFlash(true)) {
    _pd->graphics->setDrawMode(kDrawModeInverted);
  }
  int _bombIdx = _bomb;
  if (_bombIdx > 3) _bombIdx = 3;
  drawBitmap(_pd, m_bomb[_bombIdx], 10 - _off, 4 + (4 * _location) - _off);
  _pd->graphics->setDrawMode(kDrawModeCopy);

}

void renderBorderText(PlaydateAPI* _pd, PDRect* _locPtr, LCDFont* _f, int* _buffer, int _offset, bool _invert) {
  PDRect _loc = *_locPtr;
  _pd->graphics->setFont(_f);
  _pd->graphics->setDrawMode(kDrawModeFillBlack);
  if (_invert == true) _pd->graphics->setDrawMode(kDrawModeFillWhite);

  int _len = _pd->graphics->getTextWidth(_f, _buffer, strlen(_buffer), kASCIIEncoding, /*tracking*/ 0);
  _loc.x += (_loc.width - _len)/2;

  _loc.y += _offset; // CU
  _pd->graphics->drawText(_buffer, strlen(_buffer), kASCIIEncoding, _loc.x, _loc.y);
  _loc.x += _offset; // RU
  _loc.y -= _offset; // CR
  _pd->graphics->drawText(_buffer, strlen(_buffer), kASCIIEncoding, _loc.x, _loc.y);
  _loc.y -= _offset; // DR
  _loc.x -= _offset; // DC
  _pd->graphics->drawText(_buffer, strlen(_buffer), kASCIIEncoding, _loc.x, _loc.y);
  _loc.x -= _offset; // DR
  _loc.y += _offset; // CR
  _pd->graphics->drawText(_buffer, strlen(_buffer), kASCIIEncoding, _loc.x, _loc.y);

  // main
  _pd->graphics->setDrawMode(kDrawModeFillWhite);
  if (_invert == true) _pd->graphics->setDrawMode(kDrawModeFillBlack);
  _loc.x += _offset; // O
  _pd->graphics->drawText(_buffer, strlen(_buffer), kASCIIEncoding, _loc.x, _loc.y);

  // reset
  _pd->graphics->setDrawMode(kDrawModeCopy);
}

#define SPIKES 4
#define SIZE_FINE (SIZE/2)
// This shim can't apply a per-pixel LCDBitmap mask to a ROM-texture bitmap
// (setBitmapMask only samples a REAL pixel-buffer bitmap's own bits, and a
// ROM-texture bitmap's own drawBitmap path never checks its mask field at
// all - see games/youcannotgoback's README). The real, pixel-verified
// upstream mask (images/smask-table-N.png) turned out to be exactly
// redundant with the spear sprite's own alpha shape - it only ever hides
// rows BELOW a fixed baseline, i.e. a pure vertical squash/reveal. Real
// per-pixel clipping isn't available either (setClipRect only bounding-box
// rejects a bitmap draw, never partially clips it - CLAUDE.md's own
// pd_impl_context.h notes), so this is approximated with a real
// drawScaledBitmap squash anchored at the same fixed baseline instead -
// same overall "spear grows up out of the ground" motion, at the cost of
// visually squashing the artwork vertically during the reveal rather than
// cropping it.
void renderSpikes(PlaydateAPI* _pd, float* _off, bool _top) {

  int[SPIKES] s_y1;
  s_y1[0] = 0; s_y1[1] = SIZE_FINE*7; s_y1[2] = SIZE_FINE*14; s_y1[3] = SIZE_FINE*21;

  int _spearH = 48; // images/spear.png real height

  for (int _x = 0; _x < 3; ++_x) {
    int _iStart = 0, _iEnd = SPIKES;
    if (_top) { _iStart = 0; _iEnd = 2; } else { _iStart = 2; _iEnd = SPIKES; }
    for (int _i = _iStart; _i < _iEnd; ++_i) {
      int _fx = (SIZE*5) + (SIZE*4*_x);
      int _ioff = round(_off[_x]);
      if (_ioff > _spearH) _ioff = _spearH;
      _pd->graphics->fillEllipse(0 + _fx, s_y1[_i] + S_OFF - SIZE_FINE + 0, SIZE_FINE*4 - 0, SIZE_FINE*2 - 0, 0.0, 0.0, kColorBlack);
      _pd->graphics->fillEllipse(1 + _fx, s_y1[_i] + S_OFF - SIZE_FINE + 1, SIZE_FINE*4 - 2, SIZE_FINE*2 - 2, 0.0, 0.0, kColorWhite);
      _pd->graphics->fillEllipse(2 + _fx, s_y1[_i] + S_OFF - SIZE_FINE + 2, SIZE_FINE*4 - 4, SIZE_FINE*2 - 4, 0.0, 0.0, kColorBlack);
      if (_ioff > 0) {
        float _scale = (float)_ioff / (float)_spearH;
        int _drawY = s_y1[_i] + S_OFF - _ioff;
        _pd->graphics->drawScaledBitmap(m_spear, _fx, _drawY, 1.0, _scale);
      }
    }
  }
}


void renderFade(PlaydateAPI* _pd, bool _in, bool _isRotated) {
  if (_in == false && m_dungeon.m_fallingDeath == true) m_player.m_position_y += 4;

  if (_in == false && (m_dungeon.m_fallingDeath == true
    || m_dungeon.m_spinningDeath == true)) m_player.m_rotation += 24.0;

  if (m_dungeon.m_rooms[m_dungeon.m_level][m_dungeon.m_room] == kShortcut) m_player.m_position_x += PLAYER_SPEED;

  int _flag = FADE_LEVELS - g_ycgb_fadeProgress - 1;
  if (_in == false) _flag = g_ycgb_fadeProgress;

  LCDColor _p = (LCDColor)(&kPattern0[_flag][0]);
  if (g_ycgb_fadePattern == 1) _p = (LCDColor)(&kPattern1[_flag][0]);
  else if (g_ycgb_fadePattern == 2) _p = (LCDColor)(&kPattern2[_flag][0]);

  if (_isRotated) {
    _pd->graphics->fillRect(0, 0, 400, 240, _p);
  } else {
    _pd->graphics->fillRect(128, 0, 144, 240, _p);
  }

  g_ycgb_fadeProgress = g_ycgb_fadeProgress + 1;
  if (g_ycgb_fadeProgress == FADE_LEVELS) {
    g_ycgb_fadeProgress = 0;
    g_ycgb_fadePattern = rand() % PATTERNS;
    if (_in == true) setGameState(kLevelSpecific); // Done fade in, let level choose what next
    else setGameState(kNewRoom);
  }
}

LCDColor getShieldColor(int _value) {
  if (_value == 0) return kColorBlack;
  if (_value == 1) return kColorWhite;
  if (_value == 2) return (LCDColor)(&kColorChekerboard[0]);
  return kColorBlack;
}
