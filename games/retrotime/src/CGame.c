/* *****************************************************************************
*  games/retrotime/src/CGame.c                                                *
*  --------------------------------------------------------------------------- *
*  See CGame.h's own header comment for the two real architectural changes    *
*  (no alpha fade, if/else-if dispatch instead of switch). Save data uses     *
*  this shim's real multi-named-file memcard store (`playdate->file`,         *
*  PD_FILE_MAX_NAMED_FILES=8 - CLAUDE.md point 3) exactly like upstream's own  *
*  `pd->file->open("retrotimesscores", ...)` calls - no changes needed there   *
*  at all, this game only ever needed 2 named save files.                     *
***************************************************************************** */

int TimerTicks;
int Score;
int NextSubState, NextSubStateTimeAdd;
float NextSubStateCounter;

int ActiveGameGameStateId;
CGameSnake* GameSnake;
CGameBlockStacker* GameBlockStacker;
CGameFastEddy* GameFastEddy;
CGameBreakOut* GameBreakOut;
CGameInvaders* GameInvaders;
CGameRamIt* GameRamIt;
CGamePang* GamePang;
CGameFrog* GameFrog;

int GFXFrameID, GFXMedal;
int RetroCarouselHighScore, RetroCarouselScore;
int[Games][Modes] HighScores;
int[Games][Modes] Scores;
int GameState, SubGameState, GameMode, Game;
float SubStateCounter;
int MusMenu;
int SfxConfirm, SfxBack, SfxSelect, SfxScore, SfxOne, SfxTwo, SfxThree, SfxTimeOver, SfxReadyGo, SfxOneMinute;
float Timer;
int SubStateTime;
int CurrentGameMusicID;

void CGame_DestroyActiveGame()
{
	if (ActiveGameGameStateId == GSSnake)
	{
		CGameSnake_deinit( GameSnake );
		Destroy_CGameSnake( GameSnake );
	}
	else if (ActiveGameGameStateId == GSRamIt)
	{
		CGameRamIt_deinit( GameRamIt );
		Destroy_CGameRamIt( GameRamIt );
	}
	else if (ActiveGameGameStateId == GSPang)
	{
		CGamePang_deinit( GamePang );
		Destroy_CGamePang( GamePang );
	}
	else if (ActiveGameGameStateId == GSSpaceInvaders)
	{
		CGameInvaders_deinit( GameInvaders );
		Destroy_CGameInvaders( GameInvaders );
	}
	else if (ActiveGameGameStateId == GSFrog)
	{
		CGameFrog_deinit( GameFrog );
		Destroy_CGameFrog( GameFrog );
	}
	else if (ActiveGameGameStateId == GSEddy)
	{
		CGameFastEddy_deinit( GameFastEddy );
		Destroy_CGameFastEddy( GameFastEddy );
	}
	else if (ActiveGameGameStateId == GSBreakout)
	{
		CGameBreakOut_deinit( GameBreakOut );
		Destroy_CGameBreakOut( GameBreakOut );
	}
	else if (ActiveGameGameStateId == GSTetris)
	{
		CGameBlockStacker_deinit( GameBlockStacker );
		Destroy_CGameBlockStacker( GameBlockStacker );
	}
	ActiveGameGameStateId = -1;
}

void CGame_DeInit()
{
	CGame_DestroyActiveGame();

	CGame_UnLoadMusic();
	CGame_UnLoadGraphics();
	CGame_UnLoadSound();
	CGame_SaveSettings();
	CGame_SaveHighScores();

	CAudio_DeInit();
	CFont_DeInit();
	CImage_DeInit();
	CSprites_DeInit();
}

void CGame_Init()
{
	srand( pd->system->getCurrentTimeMilliseconds() );
	CAudio_Init( debugInfoStats );
	CFont_Init( debugInfoStats );
	CImage_Init( debugInfoStats );
	CSprites_Init();
	CSprites_SetForceShowCollisionShape( debugShowCollisionShapes );

	CGame_LoadSettings();
	CGame_LoadHighScores();
	CGame_LoadGraphics();
	CGame_LoadMusic();
	CGame_LoadSound();

	pd->graphics->setBackgroundColor( kColorBlack );

	ResetGlobalsTitleScreen();

	CurrentGameMusicID = -1;
	GameState = GSIntroInit;
	Game = 0;
	GameMode = GMGame;
	SubStateTime = 0;
	Timer = 0.0;
	SubStateCounter = 0;
	TimerTicks = 0;
	SubGameState = SGNone;
	NextSubState = 0;
	NextSubStateCounter = 0;
	NextSubStateTimeAdd = 0;
	ActiveGameGameStateId = -1;

	CGame_ResetScores();
}

void CGame_ResetHighScores()
{
	for (int x = 0; x < Games; x++)
		for (int y = 0; y < Modes; y++)
			HighScores[x][y] = 0;
	RetroCarouselHighScore = 0;
}

void CGame_ResetScores()
{
	for (int x = 0; x < Games; x++)
		for (int y = 0; y < Modes; y++)
			Scores[x][y] = 0;
	RetroCarouselScore = 0;
}

void CGame_LoadMusic()
{
	MusMenu = CAudio_LoadMusic( "main/music" );
}

void CGame_UnLoadMusic()
{
	CAudio_UnloadMusics();
}

void CGame_UnLoadGraphics()
{
	CImage_UnloadImages();
}

void CGame_DrawTitleBackground()
{
	pd->graphics->clear( kColorBlack );
}

void CGame_AddToScore( int Value )
{
	int AScore = Value;
	if (AScore < 0)
		if (GameMode == GMGame)
			AScore = 0;

	Scores[Game][GameMode] += AScore;
	if (Scores[Game][GameMode] < 0)
		Scores[Game][GameMode] = 0;
}

void CGame_LoadSound()
{
	SfxTimeOver = CAudio_LoadSound( "common/timeover" );
	SfxReadyGo = CAudio_LoadSound( "common/readygo" );
	SfxOne = CAudio_LoadSound( "common/one" );
	SfxTwo = CAudio_LoadSound( "common/two" );
	SfxThree = CAudio_LoadSound( "common/three" );
	SfxOneMinute = CAudio_LoadSound( "common/oneminute" );
	SfxConfirm = CAudio_LoadSound( "main/confirm" );
	SfxBack = CAudio_LoadSound( "main/back" );
	SfxSelect = CAudio_LoadSound( "main/select" );
	SfxScore = CAudio_LoadSound( "main/score" );
}

void CGame_UnLoadSound()
{
	CAudio_UnloadSounds();
}

void CGame_LoadGraphics()
{
	GFXFrameID = CImage_LoadImage( "main/frame.png" );
	GFXMedal = CImage_LoadImage( "main/medal.png" );
}

void CGame_LoadHighScores()
{
	CGame_ResetHighScores();
	SDFile* ScoreFile = pd->file->open( "retrotimesscores", kFileReadData );
	if (ScoreFile)
	{
		pd->file->read( ScoreFile, &RetroCarouselHighScore, sizeof( int ) );
		for (int i = 0; i < Games; i++)
			for (int j = 0; j < Modes; j++)
				pd->file->read( ScoreFile, &HighScores[i][j], sizeof( int ) );
		pd->file->close( ScoreFile );
	}
}

void CGame_SaveHighScores()
{
	SDFile* ScoreFile = pd->file->open( "retrotimesscores", kFileWrite );
	if (ScoreFile)
	{
		pd->file->write( ScoreFile, &RetroCarouselHighScore, sizeof( int ) );
		for (int i = 0; i < Games; i++)
			for (int j = 0; j < Modes; j++)
				pd->file->write( ScoreFile, &Scores[i][j], sizeof( int ) );
		pd->file->close( ScoreFile );
	}
}

void CGame_LoadSettings()
{
	SDFile* SettingsFile = pd->file->open( "retrotimesettings", kFileReadData );
	if (SettingsFile)
	{
		int VolumeMusic = 128, VolumeSound = 128;
		if (pd->file->read( SettingsFile, &VolumeMusic, sizeof( int ) ) > 0)
			CAudio_SetVolumeMusic( VolumeMusic );
		else
			CAudio_SetVolumeMusic( 128 );

		if (pd->file->read( SettingsFile, &VolumeSound, sizeof( int ) ) > 0)
			CAudio_SetVolumeSound( VolumeSound );
		else
			CAudio_SetVolumeSound( 128 );
		pd->file->close( SettingsFile );
	}
	else
	{
		CAudio_SetVolumeMusic( 128 );
		CAudio_SetVolumeSound( 128 );
	}
}

void CGame_SaveSettings()
{
	SDFile* SettingsFile = pd->file->open( "retrotimesettings", kFileWrite );
	if (SettingsFile)
	{
		int VolumeMusic = CAudio_GetVolumeMusic();
		int VolumeSound = CAudio_GetVolumeSound();
		pd->file->write( SettingsFile, &VolumeMusic, sizeof( int ) );
		pd->file->write( SettingsFile, &VolumeSound, sizeof( int ) );
		pd->file->close( SettingsFile );
	}
}

// no dithered alpha cross-fade on this port - see this file's own header
// comment. Kept as real functions (not stripped from call sites) so every
// game's own pause-menu/state-transition code compiles completely unchanged.
void CGame_StartFade()
{
}

void CGame_StartCrossFade( int SetGameState, int SetNextSubState, float SetNextSubStateCounter, int SetNextSubStateTimeAdd )
{
	GameState = SetGameState;
	SubGameState = SetNextSubState;
	SubStateCounter = SetNextSubStateCounter;
	SubStateTime = pd->system->getCurrentTimeMilliseconds() + SetNextSubStateTimeAdd;
}

void CGame_ResetTimer()
{
	Timer = 120;
	if (GameMode == GMRetroCarousel)
		Timer = 2 * 60;
	if (GameMode == GMTimeAttack)
		Timer = 5 * 60;
	TimerTicks = pd->system->getCurrentTimeMilliseconds();
}

void CGame_UpdateTimer()
{
	if (TimerTicks + 250 < pd->system->getCurrentTimeMilliseconds())
	{
		TimerTicks = pd->system->getCurrentTimeMilliseconds();
		if (SubGameState == SGGame)
		{
			if (GameMode == GMGame)
				Timer += 0.25;
			else
			{
				Timer -= 0.25;

				if (Timer == 60)
					CAudio_PlaySound( SfxOneMinute, 0 );
				if (Timer == 3)
					CAudio_PlaySound( SfxThree, 0 );
				if (Timer == 2)
					CAudio_PlaySound( SfxTwo, 0 );
				if (Timer == 1)
					CAudio_PlaySound( SfxOne, 0 );

				if (Timer <= 0)
				{
					CAudio_PlaySound( SfxTimeOver, 0 );
					SubGameState = SGTimeUp;
					SubStateTime = pd->system->getCurrentTimeMilliseconds() + 750;
					SubStateCounter = 0;
				}
			}
		}
	}
}

void CGame_CreateActiveGame()
{
	CGame_DestroyActiveGame();

	if (GameState == GSSnakeInit)
	{
		GameSnake = Create_CGameSnake();
		ActiveGameGameStateId = GSSnake;
	}
	else if (GameState == GSTetrisInit)
	{
		GameBlockStacker = Create_CGameBlockStacker();
		ActiveGameGameStateId = GSTetris;
	}
	else if (GameState == GSRamItInit)
	{
		GameRamIt = Create_CGameRamIt();
		ActiveGameGameStateId = GSRamIt;
	}
	else if (GameState == GSEddyInit)
	{
		GameFastEddy = Create_CGameFastEddy();
		ActiveGameGameStateId = GSEddy;
	}
	else if (GameState == GSFrogInit)
	{
		GameFrog = Create_CGameFrog();
		ActiveGameGameStateId = GSFrog;
	}
	else if (GameState == GSBreakoutInit)
	{
		GameBreakOut = Create_CGameBreakOut();
		ActiveGameGameStateId = GSBreakout;
	}
	else if (GameState == GSPangInit)
	{
		GamePang = Create_CGamePang();
		ActiveGameGameStateId = GSPang;
	}
	else if (GameState == GSSpaceInvadersInit)
	{
		GameInvaders = Create_CGameInvaders();
		ActiveGameGameStateId = GSSpaceInvaders;
	}
	else
		ActiveGameGameStateId = -1;
}

int CGame_MainLoop( void* ud )
{
	CGame_UpdateTimer();
	CInput_Update();

	if ((GameState == GSIntroInit) || (GameState == GSIntro))
	{
		Intro();
	}
	else if ((GameState == GSSubScoreInit) || (GameState == GSSubScore))
	{
		if (SubScoreScreen())
			CGame_DestroyActiveGame();
	}
	else if ((GameState == GSTitleScreenInit) || (GameState == GSTitleScreen))
	{
		CGame_DestroyActiveGame();
		TitleScreen();
	}
	else if ((GameState == GSSnakeInit) || (GameState == GSRamItInit) || (GameState == GSPangInit) ||
			 (GameState == GSSpaceInvadersInit) || (GameState == GSFrogInit) || (GameState == GSEddyInit) ||
			 (GameState == GSBreakoutInit) || (GameState == GSTetrisInit))
	{
		CGame_CreateActiveGame();
		if (ActiveGameGameStateId == GSSnake)
			CGameSnake_init( GameSnake );
		else if (ActiveGameGameStateId == GSRamIt)
			CGameRamIt_init( GameRamIt );
		else if (ActiveGameGameStateId == GSPang)
			CGamePang_init( GamePang );
		else if (ActiveGameGameStateId == GSSpaceInvaders)
			CGameInvaders_init( GameInvaders );
		else if (ActiveGameGameStateId == GSFrog)
			CGameFrog_init( GameFrog );
		else if (ActiveGameGameStateId == GSEddy)
			CGameFastEddy_init( GameFastEddy );
		else if (ActiveGameGameStateId == GSBreakout)
			CGameBreakOut_init( GameBreakOut );
		else if (ActiveGameGameStateId == GSTetris)
			CGameBlockStacker_init( GameBlockStacker );

		CGame_ResetTimer();
		CGame_StartCrossFade( ActiveGameGameStateId, SGReadyGo, 3, 500 );
	}
	else if ((GameState == GSSnake) || (GameState == GSRamIt) || (GameState == GSPang) ||
			 (GameState == GSSpaceInvaders) || (GameState == GSFrog) || (GameState == GSEddy) ||
			 (GameState == GSBreakout) || (GameState == GSTetris))
	{
		if (ActiveGameGameStateId == GSSnake)
		{
			CGameSnake_UpdateLogic( GameSnake );
			CGameSnake_Draw( GameSnake );
		}
		else if (ActiveGameGameStateId == GSRamIt)
		{
			CGameRamIt_UpdateLogic( GameRamIt );
			CGameRamIt_Draw( GameRamIt );
		}
		else if (ActiveGameGameStateId == GSPang)
		{
			CGamePang_UpdateLogic( GamePang );
			CGamePang_Draw( GamePang );
		}
		else if (ActiveGameGameStateId == GSSpaceInvaders)
		{
			CGameInvaders_UpdateLogic( GameInvaders );
			CGameInvaders_Draw( GameInvaders );
		}
		else if (ActiveGameGameStateId == GSFrog)
		{
			CGameFrog_UpdateLogic( GameFrog );
			CGameFrog_Draw( GameFrog );
		}
		else if (ActiveGameGameStateId == GSEddy)
		{
			CGameFastEddy_UpdateLogic( GameFastEddy );
			CGameFastEddy_Draw( GameFastEddy );
		}
		else if (ActiveGameGameStateId == GSBreakout)
		{
			CGameBreakOut_UpdateLogic( GameBreakOut );
			CGameBreakOut_Draw( GameBreakOut );
		}
		else if (ActiveGameGameStateId == GSTetris)
		{
			CGameBlockStacker_UpdateLogic( GameBlockStacker );
			CGameBlockStacker_Draw( GameBlockStacker );
		}
	}
	return 1;
}
