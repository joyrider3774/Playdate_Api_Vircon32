/* *****************************************************************************
*  games/puzzleland/src/gameobjects/cspaceship.h                              *
*  --------------------------------------------------------------------------- *
*  Port of the original cspaceship.h - bare `struct CSpaceShip {...};`.       *
***************************************************************************** */

// *****************************************************************************
    // start include guard
    #ifndef CSPACESHIP_H
    #define CSPACESHIP_H

struct CSpaceShip
{
    int X, Y;
    LCDBitmap* Image;
};

void CSpaceShip_destroy(CSpaceShip* spaceShip);
int CSpaceShip_GetX(CSpaceShip* spaceShip);
void CSpaceShip_Move(CSpaceShip* spaceShip);
void CSpaceShip_Draw(CSpaceShip* spaceShip);
CSpaceShip* CSpaceShip_Create(void);

// *****************************************************************************
    // end include guard
    #endif
// *****************************************************************************
