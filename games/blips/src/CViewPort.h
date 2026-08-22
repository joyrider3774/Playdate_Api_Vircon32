/* *****************************************************************************
*  games/blips/src/CViewPort.h                                                *
*  --------------------------------------------------------------------------- *
*  Port of the original CViewPort.h. Dropped the redundant                     *
*  `typedef struct CViewPort CViewPort;` line before the struct's own          *
*  definition - `struct CViewPort` on a typedef's right-hand side is a USE     *
*  site, illegal under this dialect's "struct is a definition-only keyword"    *
*  rule (confirmed since the pdxlander port); the struct tag is already        *
*  directly usable as a type name the moment it's defined, no typedef needed   *
*  at all.                                                                    *
***************************************************************************** */

#ifndef CVIEWPORT_H
#define CVIEWPORT_H

struct CViewPort
{
    int VPMinX,VPMinY,VPMaxX,VPMaxY,MinScreenX,MinScreenY,MaxScreenX,MaxScreenY,Width,Height,VPLimitMinX,VPLimitMaxX,VPLimitMinY,VPLimitMaxY;
};

CViewPort* CViewPort_Create( int MinX, int MinY, int MaxX, int MaxY, int MinX2, int MinY2, int MaxX2, int MaxY2 );
void CViewPort_SetVPLimit( CViewPort* ViewPort, int MinX, int MinY, int MaxX, int MaxY );
void CViewPort_Move( CViewPort* ViewPort, int Xi, int Yi );
void CViewPort_SetViewPort( CViewPort* ViewPort, int MinX, int MinY, int MaxX, int MaxY );
void CViewPort_Destroy( CViewPort* ViewPort );

#endif
