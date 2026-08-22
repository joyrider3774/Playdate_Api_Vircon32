/* *****************************************************************************
*  games/blockdude/src/CWorldParts.c                                          *
*  --------------------------------------------------------------------------- *
*  Port of the original cworldparts.c, with every `LevelBitmap`-mode code      *
*  path removed (see CWorldParts.h's own header comment for why) - every      *
*  function below is exactly the original's own `LevelBitmap == NULL` branch,  *
*  the real, working, no-offscreen-buffer draw path the original code already  *
*  had, just no longer conditional on a parameter nothing sets true anymore.   *
*  `CWorldParts_Remove`/`_RemoveType`/`_Save`/`_SavePositional` are dropped -   *
*  level-editor-only (grepped: confirmed unused outside it - see README).      *
*                                                                              *
*  `CWorldParts_LoadFromArray` replaces the original's file-based              *
*  `CWorldParts_Load` - reads a baked `embedded int[]` level (leveldata.h) as   *
*  a flat (Type,X,Y) triplet stream terminated by (0,0,0), matching the exact  *
*  technique already proven in the real, shipped `blockdude_vircon32` native    *
*  port's own `CWorldParts_Load` (`C:\github\blockdude_vircon32\src\           *
*  cworldparts.h`) - this project's own leveldata.h explains why the (0,0,0)   *
*  terminator is guaranteed present (the real level data is always shorter     *
*  than the fixed 50*50*3 budget, and the rest is zero-padded).               *
***************************************************************************** */

CWorldParts* CWorldParts_Create(void)
{
	CWorldParts* Result = pd->system->realloc(NULL, sizeof(CWorldParts));
	if (Result)
	{
		CWorldParts_ClearPositionalItems(Result);
		Result->AllDirty = false;
		Result->ItemCount = 0;
		Result->DirtyCount = 0;
		Result->Player = NULL;
		Result->IgnorePart = NULL;
		Result->DisableSorting = false;
		Result->AttchedBoxQuedOrMoving = false;
		Result->NumPartsMoving = 0;
		Result->DrawCount = 0;
		Result->DirtyClearedCount = 0;
		Result->AllDirtyCount = 0;
		Result->NumPartsMovingQueued = 0;
		Result->NumBoxesAttachedToPlayer = 0;
		Result->NumPartsAttachedToPlayer = 0;
		Result->ViewPort = CViewPort_Create(0, 0, NrOfColsVisible - 1, NrOfRowsVisible - 1, 0, 0, NrOfCols - 1, NrOfRows - 1);
	}
	return Result;
}

void CWorldParts_FindPlayer(CWorldParts* self)
{
	for (int i = 0; i < self->ItemCount; i++)
	{
		if ((self->Items[i]->Group == GroupPlayer) && (self->Items[i] != self->IgnorePart))
		{
			self->Player = self->Items[i];
			break;
		}
	}
}

void CWorldParts_ClearPositionalItems(CWorldParts* self)
{
	for (int i = 0; i < NrOfGroups; i++)
	{
		self->PositionalItemsCount[i] = 0;
		for (int y = 0; y < NrOfRows; y++)
			for (int x = 0; x < NrOfCols; x++)
				self->PositionalItems[i][y][x] = NULL;
	}
}

void CWorldParts_CenterVPOnPlayer(CWorldParts* self)
{
	if (self->Player == NULL)
		CWorldParts_FindPlayer(self);

	if (self->Player)
	{
		CViewPort_SetViewPort(self->ViewPort, self->Player->PlayFieldX - ((NrOfColsVisible) >> 1), self->Player->PlayFieldY - ((NrOfRowsVisible) >> 1), self->Player->PlayFieldX + ((NrOfColsVisible) >> 1), self->Player->PlayFieldY + ((NrOfRowsVisible) >> 1));
		self->AllDirty = true;
	}
	else
	{
		CViewPort_SetViewPort(WorldParts->ViewPort, (NrOfCols >> 1) - ((NrOfColsVisible) >> 1), (NrOfRows >> 1) - ((NrOfRowsVisible) >> 1), (NrOfCols >> 1) + ((NrOfColsVisible) >> 1), (NrOfRows >> 1) + ((NrOfRowsVisible) >> 1));
		self->AllDirty = true;
	}
}

void CWorldParts_LimitVPLevel(CWorldParts* self)
{
	int MinX = NrOfCols, MinY = NrOfRows, MaxX = -1, MaxY = -1;
	for (int Teller = 0; Teller < self->ItemCount; Teller++)
	{
		if (self->Items[Teller]->PlayFieldX < MinX)
			MinX = self->Items[Teller]->PlayFieldX;
		if (self->Items[Teller]->PlayFieldY < MinY)
			MinY = self->Items[Teller]->PlayFieldY;
		if (self->Items[Teller]->PlayFieldX > MaxX)
			MaxX = self->Items[Teller]->PlayFieldX;
		if (self->Items[Teller]->PlayFieldY > MaxY)
			MaxY = self->Items[Teller]->PlayFieldY;
	}
	CViewPort_SetVPLimit(self->ViewPort, MinX, MinY, MaxX, MaxY);
	CWorldParts_CenterVPOnPlayer(self);
}

void CWorldParts_RemoveAll(CWorldParts* self)
{
	for (int Teller = 0; Teller < self->ItemCount; Teller++)
	{
		if (self->Items[Teller])
		{
			pd->system->realloc(self->Items[Teller], 0);
			self->Items[Teller] = NULL;
		}
	}
	CWorldParts_ClearPositionalItems(self);
	self->Player = NULL;
	self->ItemCount = 0;
	self->DirtyCount = 0;
}

void CWorldParts_Sort(CWorldParts* self)
{
	int Teller2, Group, Y;
	CWorldPart* Part;
	if (!self->DisableSorting)
	{
		for (int Teller1 = 1; Teller1 < self->ItemCount; Teller1++)
		{
			Group = self->Items[Teller1]->Group;
			Y = self->Items[Teller1]->PlayFieldY;
			Part = self->Items[Teller1];
			Teller2 = Teller1;
			while ((Teller2 > 0) && ((self->Items[Teller2 - 1]->Group > Group) || ((self->Items[Teller2 - 1]->Group == Group) && (self->Items[Teller2 - 1]->PlayFieldY < Y))))
			{
				self->Items[Teller2] = self->Items[Teller2 - 1];
				Teller2--;
			}
			self->Items[Teller2] = Part;
		}
	}
}

void CWorldParts_Add(CWorldParts* self, CWorldPart* WorldPart)
{
	if (self->ItemCount < NrOfRows * NrOfCols)
	{
		if (WorldPart->Type == IDPlayer)
			self->Player = WorldPart;
		WorldPart->ParentList = self;
		CWorldParts_AddDirty(self, WorldPart);
		self->Items[self->ItemCount] = WorldPart;
		if (WorldPart->Group != GroupNone)
		{
			self->PositionalItems[WorldPart->Group][WorldPart->PlayFieldY][WorldPart->PlayFieldX] = WorldPart;
			self->PositionalItemsCount[WorldPart->Group]++;
		}
		self->ItemCount++;
		CWorldParts_Sort(self);
	}
}

void CWorldParts_LoadFromArray(CWorldParts* self, int* Level)
{
	int X, Y, Type;
	CWorldParts_RemoveAll(self);

	self->DisableSorting = true;
	while (true)
	{
		Type = (*Level++);
		X = (*Level++);
		Y = (*Level++);

		if (Type == 0 && X == 0 && Y == 0)
			break;

		int group = GroupFloor;
		switch (Type)
		{
		case IDEmpty:
			group = GroupNone;
			break;
		case IDBox:
			group = GroupBox;
			break;
		case IDPlayer:
			group = GroupPlayer;
			break;
		case IDExit:
			group = GroupExit;
			break;
		default:
			group = GroupFloor;
			break;
		}

		CWorldParts_Add(self, CWorldPart_create(X, Y, Type, group));
	}

	self->DisableSorting = false;
	CWorldParts_Sort(self);
	CWorldParts_LimitVPLevel(self);
	CWorldParts_CenterVPOnPlayer(self);
}

bool CWorldParts_Move(CWorldParts* self)
{
	bool result = false;
	self->NumPartsMoving = 0;
	self->NumPartsMovingQueued = 0;
	self->NumPartsAttachedToPlayer = 0;
	self->NumBoxesAttachedToPlayer = 0;
	self->AttchedBoxQuedOrMoving = false;
	for (int Teller = 0; Teller < self->ItemCount; Teller++)
	{
		result |= CWorldPart_Move(self->Items[Teller]);

		if (WorldParts->Items[Teller]->IsMoving)
		{
			self->NumPartsMoving++;
		}

		if (WorldParts->Items[Teller]->Player)
		{
			self->NumPartsAttachedToPlayer++;

			if (WorldParts->Items[Teller]->Type == IDBox)
			{
				self->NumBoxesAttachedToPlayer++;
				self->AttchedBoxQuedOrMoving = (WorldParts->Items[Teller]->MoveQueBack > -1) || WorldParts->Items[Teller]->IsMoving;
			}
		}

		if (WorldParts->Items[Teller]->MoveQueBack > -1)
			self->NumPartsMovingQueued++;
	}
	return result;
}

int CWorldParts_ClearDirty(CWorldParts* self, bool BlackBackGround)
{
	self->DirtyClearedCount = 0;

	if (self->AllDirty)
	{
		self->AllDirtyCount++;
		if (BlackBackGround)
			pd->graphics->clear(kColorBlack);
		else
			pd->graphics->clear(kColorWhite);
		return self->DirtyClearedCount;
	}

	for (int Teller = 0; Teller < self->DirtyCount; Teller++)
	{
		if ((self->DirtyList[Teller]->PrevDrawPlayFieldX >= self->ViewPort->VPMinX) && (self->DirtyList[Teller]->PrevDrawPlayFieldX - 1 <= self->ViewPort->VPMaxX) &&
			(self->DirtyList[Teller]->PrevDrawPlayFieldY >= self->ViewPort->VPMinY) && (self->DirtyList[Teller]->PrevDrawPlayFieldY - 1 <= self->ViewPort->VPMaxY))
		{
			if (BlackBackGround)
				pd->graphics->fillRect(self->DirtyList[Teller]->PrevDrawX, self->DirtyList[Teller]->PrevDrawY, TileWidth, TileHeight, kColorBlack);
			else
				pd->graphics->fillRect(self->DirtyList[Teller]->PrevDrawX, self->DirtyList[Teller]->PrevDrawY, TileWidth, TileHeight, kColorWhite);
			self->DirtyClearedCount++;
		}
	}

	return self->DirtyClearedCount;
}

void CWorldParts_AddDirty(CWorldParts* self, CWorldPart* Part)
{
	if ((Part != self->IgnorePart) && !Part->Dirty)
	{
		Part->Dirty = true;
		self->DirtyList[self->DirtyCount] = Part;
		self->DirtyCount++;
	}
}

int CWorldParts_Draw(CWorldParts* self, bool BlackBackGround)
{
	self->DrawCount = 0;
	if (self->AllDirty)
	{
		int startx, starty, endx, endy;
		int numitems;
		startx = self->ViewPort->VPMinX;
		starty = self->ViewPort->VPMinY;
		endx = self->ViewPort->VPMaxX + 1;
		endy = self->ViewPort->VPMaxY + 1;
		if (startx < 0)
			startx = 0;
		if (starty < 0)
			starty = 0;
		if (endx > NrOfCols - 1)
			endx = NrOfCols - 1;
		if (endy > NrOfRows - 1)
			endy = NrOfRows - 1;
		numitems = ((endx - startx) * (endy - starty) * (NrOfGroups - 1)) + 1;

		if (self->ItemCount < numitems)
		{
			for (int Teller = 0; Teller < self->ItemCount; Teller++)
			{
				if ((self->Items[Teller]->PlayFieldX >= self->ViewPort->VPMinX) && (self->Items[Teller]->PlayFieldX - 1 <= self->ViewPort->VPMaxX) &&
					(self->Items[Teller]->PlayFieldY >= self->ViewPort->VPMinY) && (self->Items[Teller]->PlayFieldY - 1 <= self->ViewPort->VPMaxY))
				{
					CWorldPart_Draw(self->Items[Teller], false, BlackBackGround, false);
					self->DrawCount++;
				}
				self->Items[Teller]->Dirty = false;
				self->Items[Teller]->PrevDrawPlayFieldX = self->Items[Teller]->PlayFieldX;
				self->Items[Teller]->PrevDrawPlayFieldY = self->Items[Teller]->PlayFieldY;
			}
		}
		else
		{
			for (int i = 0; i < NrOfGroups; i++)
			{
				if (i == GroupPlayer)
				{
					if (self->Player)
					{
						CWorldPart_Draw(self->Player, false, BlackBackGround, false);
						self->DrawCount++;
						self->Player->Dirty = false;
						self->Player->PrevDrawPlayFieldX = self->Player->PlayFieldX;
						self->Player->PrevDrawPlayFieldY = self->Player->PlayFieldY;
					}
					continue;
				}

				for (int y = starty; y <= endy; y++)
				{
					for (int x = startx; x <= endx; x++)
					{
						if (self->PositionalItems[i][y][x] && (self->PositionalItems[i][y][x] != self->IgnorePart))
						{
							CWorldPart_Draw(self->PositionalItems[i][y][x], false, BlackBackGround, false);
							self->DrawCount++;
							self->PositionalItems[i][y][x]->Dirty = false;
							self->PositionalItems[i][y][x]->PrevDrawPlayFieldX = self->PositionalItems[i][y][x]->PlayFieldX;
							self->PositionalItems[i][y][x]->PrevDrawPlayFieldY = self->PositionalItems[i][y][x]->PlayFieldY;
						}
					}
				}
			}
		}
	}
	else
	{
		for (int Teller = 0; Teller < self->DirtyCount; Teller++)
		{
			if ((self->DirtyList[Teller]->PlayFieldX >= self->ViewPort->VPMinX) && (self->DirtyList[Teller]->PlayFieldX - 1 <= self->ViewPort->VPMaxX) &&
				(self->DirtyList[Teller]->PlayFieldY >= self->ViewPort->VPMinY) && (self->DirtyList[Teller]->PlayFieldY - 1 <= self->ViewPort->VPMaxY))
			{
				CWorldPart_Draw(self->DirtyList[Teller], false, BlackBackGround, false);
				self->DrawCount++;
			}
			self->DirtyList[Teller]->PrevDrawPlayFieldX = self->DirtyList[Teller]->PlayFieldX;
			self->DirtyList[Teller]->PrevDrawPlayFieldY = self->DirtyList[Teller]->PlayFieldY;
			self->DirtyList[Teller]->Dirty = false;
		}
	}
	self->AllDirty = false;
	self->DirtyCount = 0;
	return self->DrawCount;
}

CWorldPart* CWorldParts_PartAtPosition(CWorldParts* self, int PlayFieldXin, int PlayFieldYin)
{
	if ((PlayFieldYin < 0) || (PlayFieldYin >= NrOfRows) || (PlayFieldXin < 0) || (PlayFieldXin >= NrOfCols))
		return NULL;

	for (int Teller = 0; Teller < NrOfGroups; Teller++)
	{
		if (self->PositionalItems[Teller][PlayFieldYin][PlayFieldXin])
		{
			if (self->PositionalItems[Teller][PlayFieldYin][PlayFieldXin] != self->IgnorePart)
			{
				return self->PositionalItems[Teller][PlayFieldYin][PlayFieldXin];
			}
		}
	}

	return NULL;
}

int CWorldParts_GroupCount(CWorldParts* self, int GroupIn)
{
	if (GroupIn == GroupNone)
		return 0;

	return (self->PositionalItemsCount[GroupIn]);
}

int CWorldParts_TypeAtPosition(CWorldParts* self, int PlayFieldXin, int PlayFieldYin)
{
	if ((PlayFieldYin < 0) || (PlayFieldYin >= NrOfRows) || (PlayFieldXin < 0) || (PlayFieldXin >= NrOfCols))
		return 0;

	for (int Teller = 0; Teller < NrOfGroups; Teller++)
	{
		if (self->PositionalItems[Teller][PlayFieldYin][PlayFieldXin])
		{
			if (self->PositionalItems[Teller][PlayFieldYin][PlayFieldXin] != self->IgnorePart)
			{
				return self->PositionalItems[Teller][PlayFieldYin][PlayFieldXin]->Type;
			}
		}
	}

	return 0;
}

void CWorldParts_deinit(CWorldParts* self)
{
	if (!self)
		return;
	CWorldParts_RemoveAll(self);
	CViewPort_deinit(self->ViewPort);
	pd->system->realloc(self, 0);
	self = NULL;
}
