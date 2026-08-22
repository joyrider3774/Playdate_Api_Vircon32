#include "maze.h"
#include "../sprite.h"

#define N_MAZES 8
#define N_MAZE_STEP 30

int g_ycgb_maze_state = 0;
int g_ycgb_maze_maze = 0;
int g_ycgb_maze_path = 0;

#include "maze_data.inc"

int[N_MAZES][3] g_ycgb_maze_sollution;

void ycgb_initMazeSolutions() {
  g_ycgb_maze_sollution[0][0]=2; g_ycgb_maze_sollution[0][1]=0; g_ycgb_maze_sollution[0][2]=1; // Easy, striaght
  g_ycgb_maze_sollution[1][0]=1; g_ycgb_maze_sollution[1][1]=0; g_ycgb_maze_sollution[1][2]=2; // Medium, straight
  g_ycgb_maze_sollution[2][0]=2; g_ycgb_maze_sollution[2][1]=0; g_ycgb_maze_sollution[2][2]=1; // Medium, diagonal
  g_ycgb_maze_sollution[3][0]=2; g_ycgb_maze_sollution[3][1]=1; g_ycgb_maze_sollution[3][2]=0; // Medium, straight2
  g_ycgb_maze_sollution[4][0]=2; g_ycgb_maze_sollution[4][1]=0; g_ycgb_maze_sollution[4][2]=1; // Medium, crooked
  g_ycgb_maze_sollution[5][0]=0; g_ycgb_maze_sollution[5][1]=2; g_ycgb_maze_sollution[5][2]=1; // Hard, straight
  g_ycgb_maze_sollution[6][0]=2; g_ycgb_maze_sollution[6][1]=1; g_ycgb_maze_sollution[6][2]=0; // Hard, diagonal
  g_ycgb_maze_sollution[7][0]=0; g_ycgb_maze_sollution[7][1]=1; g_ycgb_maze_sollution[7][2]=2; // Hard, crooked
}

void ycgb_drawLine(PlaydateAPI* _pd, int _x1, int _y1, int _x2, int _y2, int _w, LCDColor _c) {
  if (_x1 == 0 || _x2 == 0) return;
  _pd->graphics->drawLine(_x1*SIZE, _y1*SIZE, _x2*SIZE, _y2*SIZE, _w, _c);
}

void ycgb_mazeLines(PlaydateAPI* _pd, LCDColor _c, int _w) {
  bool _l = m_player.m_position_x < SIZE*8 || getFlash(true);
  bool _p0 = _l || g_ycgb_maze_path != 0;
  bool _p1 = _l || g_ycgb_maze_path != 1;
  bool _p2 = _l || g_ycgb_maze_path != 2;
  for (int _p = 0; _p < N_MAZE_STEP - 3; _p += 2) {
    if (_p0) ycgb_drawLine(_pd, g_ycgb_maze_path0[g_ycgb_maze_maze][_p], g_ycgb_maze_path0[g_ycgb_maze_maze][_p+1],  g_ycgb_maze_path0[g_ycgb_maze_maze][_p+2], g_ycgb_maze_path0[g_ycgb_maze_maze][_p+3], _w, _c);
    if (_p1) ycgb_drawLine(_pd, g_ycgb_maze_path1[g_ycgb_maze_maze][_p], g_ycgb_maze_path1[g_ycgb_maze_maze][_p+1],  g_ycgb_maze_path1[g_ycgb_maze_maze][_p+2], g_ycgb_maze_path1[g_ycgb_maze_maze][_p+3], _w, _c);
    if (_p2) ycgb_drawLine(_pd, g_ycgb_maze_path2[g_ycgb_maze_maze][_p], g_ycgb_maze_path2[g_ycgb_maze_maze][_p+1],  g_ycgb_maze_path2[g_ycgb_maze_maze][_p+2], g_ycgb_maze_path2[g_ycgb_maze_maze][_p+3], _w, _c);
  }
}

void updateProcMaze(PlaydateAPI* _pd) {
  renderFloor(_pd, 0);

  renderStandingStone(_pd, 4, 4 + g_ycgb_maze_path*6, kColorBlack, kCircle);

  LCDColor _c1 = kColorWhite, _c2 = kColorWhite;
  int _w = 4;

  if (m_dungeon.m_level == 0) { _c1 = kColorWhite; _c2 = kColorBlack; _w = 4; }
  else if (m_dungeon.m_level == 1) { _c1 = kColorBlack; _c2 = kColorWhite; _w = 4; }
  else { _c1 = kColorWhite; _w = 1; }
  ycgb_mazeLines(_pd, _c1, _w);

  if (m_dungeon.m_level < 2) { // NOTE: This goes off of LEVEL not DIFFICULTY
    ycgb_mazeLines(_pd, _c2, _w/2);
  }

  if (m_dungeon.m_difficulty >= 2) renderClutter(_pd); // Obscure
  renderPlayer(_pd);
  renderWalls(_pd, true, true, true, true);
  renderWallClutter(_pd);
  renderArrows(_pd, 15, 5, 4);
}

bool tickMaze(PlaydateAPI* _pd, bool _doInit) {
  if (_doInit == true) {
    ycgb_initMazes();
    ycgb_initMazeSolutions();
    g_ycgb_maze_state = 0;
    m_player.m_position_x = 0;
    m_player.m_position_y = SIZE*9;
    addCluter(15, 20, 0);
    g_ycgb_maze_path = rand() % 3;
    g_ycgb_maze_maze = (m_dungeon.m_difficulty * 2) + (rand() % 4);
    g_ycgb_maze_maze = MIN(N_MAZES-1, g_ycgb_maze_maze);
    return false;
  }

 if (g_ycgb_maze_state == 0) { // start initial move
   enterRoom(&g_ycgb_maze_state);
 } else if (g_ycgb_maze_state == 1) { // initial move is done
   m_player.m_target_x = SIZE*3;
   if (g_ycgb_maze_path == 0) m_player.m_target_y = SIZE*3;
   else if (g_ycgb_maze_path == 1) m_player.m_target_y = SIZE*9;
   else if (g_ycgb_maze_path == 2) m_player.m_target_y = SIZE*15;
   setGameState(kMovePlayer);
   ++g_ycgb_maze_state;
 } else if (g_ycgb_maze_state == 2) {
   setGameState(kAwaitInput);
   ++g_ycgb_maze_state;
 } else if (g_ycgb_maze_state == 3) {
   if (getPlayerChoice() != g_ycgb_maze_sollution[g_ycgb_maze_maze][g_ycgb_maze_path]) { //Wrong solution!
     if (m_dungeon.m_lives > 0) --m_dungeon.m_lives;
     else m_dungeon.m_rooms[ m_dungeon.m_level ][ m_dungeon.m_room + 1 ] = kDeath;
   }
   moveToExit(&g_ycgb_maze_state);
 } else if (g_ycgb_maze_state == 4) {
   setGameState(kFadeOut);
 }

  return false;
}
