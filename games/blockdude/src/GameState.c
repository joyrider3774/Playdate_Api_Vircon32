/* *****************************************************************************
*  games/blockdude/src/GameState.c                                            *
*  --------------------------------------------------------------------------- *
*  Port of the original gamestate.c. The actual pickup/drop/movement gameplay  *
*  logic is UNCHANGED - only the following were removed/simplified:            *
*   - Every `LevelEditorMode`/`LevelEditorPlayMode` branch (always false now,  *
*     see README's "Scope" section) collapsed to its non-editor path.          *
*   - `if (WorldParts->LevelBitmap) { DrawBitmapSrcRec(...) }` dropped -        *
*     `LevelBitmap` no longer exists at all (see CWorldParts.h's own header    *
*     comment); `CWorldParts_Draw` already draws straight to the screen.       *
*   - The FreeView status-bar composed a `newBitmap`+`pushContext`+`drawText`  *
*     offscreen bar, then `drawScaledBitmap`'d it - draws directly to the      *
*     screen instead (this shim's `pushContext` doesn't support `drawText`,    *
*     same fix as `AskQuestion`/`DoShowDebugInfo` in GameFuncs.c).            *
*   - `pd->system->formatString(...)` -> manual `strcpy`/`strcat`/`appendInt`. *
*   - `#ifdef SDL2API` blocks dropped (dead code on every platform but the      *
*     real SDL2 reference build).                                            *
***************************************************************************** */

bool StageDone(CWorldPart* Player)
{
	CWorldPart* Part = CWorldParts_PartAtPosition(WorldParts, Player->PlayFieldX, Player->PlayFieldY);
	if (Part)
	{
		if (Part->Type == IDExit)
		{
			return true;
		}
	}
	return false;
}

void GameInit(void)
{
	setCrankMoveThreshold(35);
	FreeView = false;
	NeedRedraw = true;
	DestroyMenuItems();
	CreateGameMenuItems();
	CWorldParts_FindPlayer(WorldParts);
	CWorldParts_LimitVPLevel(WorldParts);
	WorldParts->AllDirty = true;
}

void Game(void)
{
	if (GameState == GSGameInit)
	{
		GameInit();
		GameState -= GSDiff;
	}

	if (!FreeView && !AskingQuestion && ((currButtons & kButtonB) && (!(prevButtons & kButtonB))))
	{
		DestroyMenuItems();
		playMenuBackSound();
		int[400] Text;
		strcpy(Text, "Do you want to quit playing the\ncurrent level and return to the level\nselector?\n\nPress (A) to quit, (B) to keep playing");
		AskQuestion(qsQuitPlaying, Text);
	}

	if (FreeView)
	{
		if (((currButtons & kButtonB) && (!(prevButtons & kButtonB))) ||
			((currButtons & kButtonA) && (!(prevButtons & kButtonA))))
		{
			FreeView = false;
			CWorldParts_CenterVPOnPlayer(WorldParts);
			NeedRedraw = true;
		}
	}
	else
	{
		if (WorldParts->Player)
		{
			if (!AskingQuestion && !WorldParts->Player->IsMoving && !WorldParts->AttchedBoxQuedOrMoving)
			{
				if (((currButtons & kButtonA) && (!(prevButtons & kButtonA))) || ((currButtons & kButtonUp) && (!(prevButtons & kButtonUp))))
				{
					if (WorldParts->NumBoxesAttachedToPlayer > 0)
					{
						CWorldPart* Part = CWorldParts_PartAtPosition(WorldParts, WorldParts->Player->PlayFieldX, WorldParts->Player->PlayFieldY - 1);
						if (Part)
						{
							if (Part->Group == GroupBox)
							{
								if (WorldParts->Player->AnimBase == AnimBaseLeft)
								{
									if ((CWorldPart_CanMoveTo(Part, Part->PlayFieldX - 1, Part->PlayFieldY)))
									{
										CWorldPart_AddToMoveQue(Part, Part->PlayFieldX - 1, Part->PlayFieldY);
										CWorldPart_AddToMoveQue(Part, Part->PlayFieldX - 1, Part->PlayFieldY + 1);
										playDropSound();
									}
								}
								else
								{
									if (WorldParts->Player->AnimBase == AnimBaseRight)
									{
										if ((CWorldPart_CanMoveTo(Part, Part->PlayFieldX + 1, Part->PlayFieldY)))
										{
											CWorldPart_AddToMoveQue(Part, Part->PlayFieldX + 1, Part->PlayFieldY);
											CWorldPart_AddToMoveQue(Part, Part->PlayFieldX + 1, Part->PlayFieldY + 1);
											playDropSound();
										}
									}
								}
							}
						}
					}
					else
					{
						if (WorldParts->NumBoxesAttachedToPlayer == 0)
						{
							bool FloorFound = false;
							if (WorldParts->Player->AnimBase == AnimBaseLeft)
							{
								CWorldPart* Part = CWorldParts_PartAtPosition(WorldParts, WorldParts->Player->PlayFieldX - 1, WorldParts->Player->PlayFieldY);
								if (Part)
								{
									if (Part->Group == GroupBox)
									{
										CWorldPart* Part2 = CWorldParts_PartAtPosition(WorldParts, WorldParts->Player->PlayFieldX - 1, WorldParts->Player->PlayFieldY + 1);
										if (Part2)
										{
											if ((Part2->Group == GroupFloor) || (Part2->Group == GroupBox) || (Part2->Group == GroupExit))
											{
												FloorFound = true;
											}
										}

										if (Part->PlayFieldY == NrOfRows - 1)
										{
											FloorFound = true;
										}

										if (FloorFound)
										{
											if ((CWorldPart_CanMoveTo(Part, Part->PlayFieldX, Part->PlayFieldY - 1)) &&
												(CWorldPart_CanMoveTo(Part, Part->PlayFieldX + 1, Part->PlayFieldY - 1)))
											{
												CWorldPart_AttachToPlayer(Part, WorldParts->Player);
												CWorldPart_AddToMoveQue(Part, Part->PlayFieldX, Part->PlayFieldY - 1);
												CWorldPart_AddToMoveQue(Part, Part->PlayFieldX + 1, Part->PlayFieldY - 1);
												playPickupSound();
											}
										}
									}
								}
							}
							else
							{
								if (WorldParts->Player->AnimBase == AnimBaseRight)
								{
									CWorldPart* Part = CWorldParts_PartAtPosition(WorldParts, WorldParts->Player->PlayFieldX + 1, WorldParts->Player->PlayFieldY);
									if (Part)
									{
										if (Part->Group == GroupBox)
										{
											CWorldPart* Part2 = CWorldParts_PartAtPosition(WorldParts, WorldParts->Player->PlayFieldX + 1, WorldParts->Player->PlayFieldY + 1);
											if (Part2)
											{
												if ((Part2->Group == GroupFloor) || (Part2->Group == GroupBox) || (Part2->Group == GroupExit))
												{
													FloorFound = true;
												}
											}

											if (Part->PlayFieldY == NrOfRows - 1)
											{
												FloorFound = true;
											}

											if (FloorFound)
											{
												if (CWorldPart_CanMoveTo(Part, Part->PlayFieldX, Part->PlayFieldY - 1) &&
													CWorldPart_CanMoveTo(Part, Part->PlayFieldX - 1, Part->PlayFieldY - 1))
												{
													CWorldPart_AttachToPlayer(Part, WorldParts->Player);
													CWorldPart_AddToMoveQue(Part, Part->PlayFieldX, Part->PlayFieldY - 1);
													CWorldPart_AddToMoveQue(Part, Part->PlayFieldX - 1, Part->PlayFieldY - 1);
													playPickupSound();
												}
											}
										}
									}
								}
							}
						}
					}
				}
			}
		}
	}

	if (FreeView)
	{
		if (currButtons & kButtonLeft)
		{
			if (CViewPort_Move(WorldParts->ViewPort, -ViewportMove, 0))
			{
				WorldParts->AllDirty = true;
				NeedRedraw = true;
			}
		}
		if (currButtons & kButtonRight)
		{
			if (CViewPort_Move(WorldParts->ViewPort, ViewportMove, 0))
			{
				WorldParts->AllDirty = true;
				NeedRedraw = true;
			}
		}
		if (currButtons & kButtonUp)
		{
			if (CViewPort_Move(WorldParts->ViewPort, 0, -ViewportMove))
			{
				WorldParts->AllDirty = true;
				NeedRedraw = true;
			}
		}
		if (currButtons & kButtonDown)
		{
			if (CViewPort_Move(WorldParts->ViewPort, 0, ViewportMove))
			{
				WorldParts->AllDirty = true;
				NeedRedraw = true;
			}
		}
	}
	else
	{
		framecounter++;
		if (framecounter >= FrameDelayInput)
		{
			framecounter = 0;
			if (WorldParts->Player)
			{
				if (!AskingQuestion && !WorldParts->Player->IsMoving && !WorldParts->AttchedBoxQuedOrMoving)
				{
					int crankResult = crankUpdate();
					if ((currButtons & kButtonLeft) || (crankResult == CRANKMOVELEFT))
					{
						if (CWorldPart_MoveTo(WorldParts->Player, WorldParts->Player->PlayFieldX - 1, WorldParts->Player->PlayFieldY))
						{
							NeedRedraw = true;
						}
						else
						{
							NeedRedraw |= CWorldPart_MoveTo(WorldParts->Player, WorldParts->Player->PlayFieldX, WorldParts->Player->PlayFieldY - 1);
						}
					}

					if ((currButtons & kButtonRight) || (crankResult == CRANKMOVERIGHT))
					{
						if (CWorldPart_MoveTo(WorldParts->Player, WorldParts->Player->PlayFieldX + 1, WorldParts->Player->PlayFieldY))
						{
							NeedRedraw = true;
						}
						else
						{
							NeedRedraw |= CWorldPart_MoveTo(WorldParts->Player, WorldParts->Player->PlayFieldX, WorldParts->Player->PlayFieldY - 1);
						}
					}
				}
			}
		}
	}

	if (!AskingQuestion)
	{
		NeedRedraw |= CWorldParts_Move(WorldParts);
		if (NeedRedraw)
		{
			NeedRedraw = false;
			CWorldParts_ClearDirty(WorldParts, false);
			CWorldParts_Draw(WorldParts, false);
			if (FreeView)
			{
				pd->graphics->fillRect(0, 0, WINDOW_WIDTH, 16, kColorWhite);
				pd->graphics->drawRect(0, 15, WINDOW_WIDTH, 1, kColorBlack);
				pd->graphics->setFont(Mini);
				pd->graphics->drawText("Freeview Mode - dpad: Move A/B: exit", strlen("Freeview Mode - dpad: Move A/B: exit"), kASCIIEncoding, 4, 4);
			}
		}
	}

	if (WorldParts->Player)
	{
		if (!AskingQuestion && !WorldParts->Player->IsMoving && StageDone(WorldParts->Player))
		{
			CWorldParts_Move(WorldParts);
			CWorldParts_ClearDirty(WorldParts, false);
			CWorldParts_Draw(WorldParts, false);

			playLevelDoneSound();

			if (SelectedLevel == lastUnlockedLevel())
			{
				if (lastUnlockedLevel() < InstalledLevels)
				{
					int[400] Text;
					strcpy(Text, "Congratulations !\n\nYou Succesfully Solved Level ");
					appendInt(Text, SelectedLevel);
					strcat(Text, "/");
					appendInt(Text, InstalledLevels);
					strcat(Text, "\nThe next level has now been unlocked!\n\nPress (A) to continue");
					AskQuestion(qsSolvedNotLastLevel, Text);
					DestroyMenuItems();
				}
				else
				{
					int[400] Text;
					strcpy(Text, "Congratulations !\n\nYou Succesfully Solved Level ");
					appendInt(Text, SelectedLevel);
					strcat(Text, "/");
					appendInt(Text, InstalledLevels);
					strcat(Text, "\nAll levels are now finished!\n\nPress (A) to continue");
					AskQuestion(qsSolvedLastLevel, Text);
					DestroyMenuItems();
				}
			}
			else
			{
				int[400] Text;
				strcpy(Text, "Congratulations !\n\nYou Succesfully Solved Level ");
				appendInt(Text, SelectedLevel);
				strcat(Text, "/");
				appendInt(Text, InstalledLevels);
				strcat(Text, "\n\nPress (A) to continue");
				AskQuestion(qsSolvedLevel, Text);
				DestroyMenuItems();
			}
		}
	}

	int id;
	bool answer;
	if ((AskingQuestionID == qsSolvedNotLastLevel) || (AskingQuestionID == qsSolvedLastLevel) || (AskingQuestionID == qsSolvedLevel))
	{
		if (AskQuestionUpdate(&id, &answer, true))
		{
			if ((id == qsSolvedNotLastLevel) && answer)
			{
				SelectedLevel++;
				unlockLevel(SelectedLevel);
				GameState = GSStageSelectInit;
			}

			if ((id == qsSolvedLastLevel) && answer)
			{
				GameState = GSTitleScreenInit;
			}

			if ((id == qsSolvedLevel) && answer)
			{
				GameState = GSStageSelectInit;
			}
		}
	}

	if (AskingQuestionID == qsQuitPlaying)
	{
		if (AskQuestionUpdate(&id, &answer, false))
		{
			if (id == qsQuitPlaying)
			{
				if (answer)
				{
					GameState = GSStageSelectInit;
				}
				else
				{
					CreateGameMenuItems();
					WorldParts->AllDirty = true;
				}
			}
		}
	}
}
