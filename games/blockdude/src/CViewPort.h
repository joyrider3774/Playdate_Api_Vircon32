/* *****************************************************************************
*  games/blockdude/src/CViewPort.h                                            *
*  --------------------------------------------------------------------------- *
*  Port of the original cviewport.h/.c - pure integer math + pd->system->realloc,*
*  no drawing calls at all, so this needed only dialect syntax fixes: no       *
*  `typedef struct X X;` opaque-forward-declare (bare `struct CViewPort;`      *
*  instead - VIRCON32_C_DIALECT.md / this project's own "struct is            *
*  definition-only" finding), no boolean-returning ternaries anywhere so no    *
*  further changes needed.                                                    *
***************************************************************************** */

#ifndef CVIEWPORT_H
#define CVIEWPORT_H

struct CViewPort
{
	int VPMinX;
	int VPMinY;
	int VPMaxX;
	int VPMaxY;
	int MinScreenX;
	int MinScreenY;
	int MaxScreenX;
	int MaxScreenY;
	int Width;
	int Height;
	int VPLimitMinX;
	int VPLimitMaxX;
	int VPLimitMinY;
	int VPLimitMaxY;
	int BackgroundX;
	int BackgroundY;
};

CViewPort* CViewPort_Create(int MinX, int MinY, int MaxX, int MaxY, int MinX2, int MinY2, int MaxX2, int MaxY2);
void CViewPort_SetVPLimit(CViewPort* self, int MinX, int MinY, int MaxX, int MaxY);
bool CViewPort_Move(CViewPort* self, int Xi, int Yi);
void CViewPort_SetViewPort(CViewPort* self, int MinX, int MinY, int MaxX, int MaxY);
void CViewPort_deinit(CViewPort* self);

#endif
