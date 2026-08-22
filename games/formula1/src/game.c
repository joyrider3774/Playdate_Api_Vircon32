/* *****************************************************************************
*  games/formula1/src/game.c                                                  *
*  --------------------------------------------------------------------------- *
*  Port of the original game.c. The only functional cut is the QR-code       *
*  online score-submission feature (see README.md's "Scope: QR code / score  *
*  submission" section for the full reasoning) - everything else (the three- *
*  lane dodge mechanic, crank + button lane changes, the hit-flash crash      *
*  sequence, the intro "attract mode" flash, hi-score tracking) is a          *
*  faithful, unmodified port of upstream's own game logic.                    *
*                                                                              *
*  Dialect changes:                                                           *
*   - `#include <time.h>`/`<string.h>` dropped (neither used anything from    *
*     those headers once the QR-submit block - the only `strlen` call in     *
*     this file - is removed; angle-bracket includes don't exist here          *
*     anyway).                                                                *
*   - `#include "scoresubmit/scoresubmit.h"`/`"codekey.h"` dropped along      *
*     with the feature they backed.                                          *
*   - `initGameOver()`: upstream built a QR code here (freeing any previous   *
*     one, XOR-decoding an embedded "codekey" secret via                     *
*     `FORMULA1_PLAYDATE_CODEKEY`, calling `CreateQrCodeSubmit`, then         *
*     `logToConsole`-ing the score/verifier with `%u`/`%s`) - all of that is  *
*     gone; the function is kept (it's still called from the same            *
*     `gsInitGameOver` state-transition site) but is now an intentional      *
*     no-op, matching the task's "make it a safe no-op" instruction.          *
*   - `gameOver()`: the `if (QRCode && (Score == getHiScore()))` block that   *
*     drew the "SUBMIT YOUR HI-SCORE ONLINE" panel + QR bitmap (using         *
*     `getTextWidth`/`drawText`/`formatString`/`getBitmapData`/`realloc`) is  *
*     removed entirely - nothing replaces it, the game-over board just shows *
*     score/hi-score/lives-lost with no submission prompt.                   *
***************************************************************************** */
#include "commonvars.h"
#include "sound.h"
#include "printfuncs.h"
#include "savestate.h"
#include "crank.h"
#include "pd_api.h"

void DrawGame(void)
{
	int X, Y;
	for (X = 0; X < 3; X++)
		for (Y = 0; Y < 3; Y++)
			if (EnemyStates[X][Y])
			{
				pd->graphics->drawBitmap(Enemy, 90 + (X * 54), 48 + (Y * 47), kBitmapUnflipped);
			}

	for (X = 0; X < 3; X++)
	{
		if (PlayerStates[X])
		{
			pd->graphics->drawBitmap(Player, 90 + (X * 54), 180, kBitmapUnflipped);
		}
	}
}

void MoveEnemy(void)
{
	int X, Y;
	for (X = 0; X < 3; X++)
		for (Y = 2; Y >= 1; Y--)
			EnemyStates[X][Y] = EnemyStates[X][Y - 1];
	for (X = 0; X < 3; X++)
		EnemyStates[X][0] = false;
	for (X = 0; X <= 1; X++)
		EnemyStates[rand() % 3][0] = true;
}

void MoveLeft(void)
{
	int X;
	for (X = 0; X < 2; X++)
	{
		if (PlayerStates[X + 1])
		{
			PlayerStates[X] = true;
			PlayerStates[X + 1] = false;
		}
	}
}

void MoveRight(void)
{
	int X;
	for (X = 2; X >= 1; X--)
	{
		if (PlayerStates[X - 1])
		{
			PlayerStates[X] = true;
			PlayerStates[X - 1] = false;
		}
	}
}

bool IsCollided(void)
{
	int X;
	bool Temp;
	Temp = false;
	for (X = 0; X < 3; X++)
		if (PlayerStates[X] && EnemyStates[X][2])
		{
			Temp = true;
			HitPosition = X;
		}
	return Temp;
}

void HitFlash(void)
{
	PlayerStates[HitPosition] = !PlayerStates[HitPosition];
	EnemyStates[HitPosition][2] = !EnemyStates[HitPosition][2];
}

void InitialiseStates(void)
{
	int X, Y;
	for (X = 0; X < 3; X++)
		for (Y = 0; Y < 3; Y++)
			EnemyStates[X][Y] = false;
	for (X = 0; X < 3; X++)
		PlayerStates[X] = false;
	PlayerStates[1] = true;
}

void initGame(void)
{
	srand(pd->system->getCurrentTimeMilliseconds());
	Teller = 25;
	FlashesDelay = 14;
	Flashes = 0;
	CanMove = true;
	Score = 0;
	Delay = 60;
	LivesLost = 0;
	CrashSoundPlayed = false;
	InitialiseStates();
}


void game(void)
{
	int X;
	pd->graphics->clear(kColorBlack);
    if (gameState == gsInitGame)
    {
        initGame();
        gameState -= gsInitDiff;
    }

    switch (crankUpdate())
    {
        case CRANKMOVERIGHT:
			if (CanMove)
				MoveRight();
            break;
        case CRANKMOVELEFT:
			if (CanMove)
				MoveLeft();
            break;
        default:
            break;
    }

    if ((currButtons & kButtonRight) && (!(prevButtons & kButtonRight)))
    {
		if (CanMove)
			MoveRight();
    }

    if ((currButtons & kButtonLeft) && (!(prevButtons & kButtonLeft)))
    {
		if (CanMove)
			MoveLeft();
    }

	pd->graphics->drawBitmap(Background, 0, 0, kBitmapUnflipped);
	printNumber(lcdFont, 24, 4, 8, Score, 6);
	printNumber(lcdFont, 17, 4, 8, getHiScore(), 6);
	if (LivesLost >= 1)
	{
		for (X = 0; X < LivesLost; X++)
			printMessage(lcdFont, 11 + X, 4, 8, "X");
	}
	Teller++;
	if (Teller >= Delay)
	{
		if (!IsCollided() && CanMove)
		{
			Teller = 0;
			for (X = 0; X < 3; X++)
				if (EnemyStates[X][2])
				{
					Score += 10;
					if (Score > getHiScore())
						setHiScore(Score);
					if ((Score % 100 == 0) && (Delay > 16))
						Delay--;
				}
			MoveEnemy();
			playTickSound();
		}
		else
		{
			if (!CrashSoundPlayed)
			{
				playCrashSound();
				CrashSoundPlayed = true;
			}
			CanMove = false;
			FlashesDelay++;
			if (FlashesDelay == 15)
			{
				Flashes++;
				HitFlash();
				FlashesDelay = 0;
				if (Flashes == 6)
				{
					Flashes = 0;
					CanMove = true;
					Teller = 0;
					CrashSoundPlayed = false;
					EnemyStates[HitPosition][2] = false;
					LivesLost++;
					FlashesDelay = 14;
					if (LivesLost == 3)
						gameState = gsInitGameOver;
				}
			}
		}
	}
	DrawGame();
}

void initGameOver(void)
{
	// Upstream built and displayed an online-score-submission QR code here
	// (scoresubmit/scoresubmit.c's CreateQrCodeSubmit, keyed off an XOR-
	// obfuscated "codekey" secret) - deliberately NOT ported, see
	// README.md's "Scope: QR code / score submission" section. There's
	// nothing left to do at game-over init once that feature is gone.
}

void gameOver(void)
{
	int X;
	pd->graphics->clear(kColorBlack);
	if (gameState == gsInitGameOver)
	{
		initGameOver();
		gameState -= gsInitDiff;
	}

	switch (crankUpdate())
	{
		case CRANKMOVERIGHT:
		case CRANKMOVELEFT:
			gameState = gsInitGame;
			break;
		default:
			break;
	}

	if (((currButtons & kButtonRight) && (!(prevButtons & kButtonRight))) ||
		((currButtons & kButtonLeft) && (!(prevButtons & kButtonLeft))) ||
		((currButtons & kButtonA) && (!(prevButtons & kButtonA))) ||
		((currButtons & kButtonB) && (!(prevButtons & kButtonB))))
	{
		gameState = gsInitGame;
	}


	pd->graphics->drawBitmap(Background, 0, 0, kBitmapUnflipped);
	printNumber(lcdFont, 24, 4, 8, Score, 6);
	printNumber(lcdFont, 17, 4, 8, getHiScore(), 6);
	if (LivesLost >= 1)
	{
		for (X = 0; X < LivesLost; X++)
			printMessage(lcdFont, 11 + X, 4, 8, "X");
		DrawGame();
	}

	// Upstream drew a "SUBMIT YOUR HI-SCORE ONLINE" panel + QR bitmap here
	// when the just-finished run tied/beat the hi-score - removed along
	// with the rest of scoresubmit/ (see README.md). The game-over board
	// simply shows score/hi-score/lives-lost with no submission prompt.
}

void FlashIntro(void)
{
	int X, Y;
	for (X = 0; X < 3; X++)
		for (Y = 0; Y < 3; Y++)
			EnemyStates[X][Y] = !EnemyStates[X][Y];
	for (X = 0; X < 3; X++)
		PlayerStates[X] = !PlayerStates[X];
}


void gameIntroInit(void)
{
	LivesLost = 0;
	FlashesDelay = 0;
	Score = 0;
}

void gameIntro(void)
{
	int X;
	pd->graphics->clear(kColorBlack);
	if (gameState == gsInitGameIntro)
	{
		gameIntroInit();
		gameState -= gsInitDiff;
	}

	switch (crankUpdate())
	{
		case CRANKMOVERIGHT:
		case CRANKMOVELEFT:
			gameState = gsInitGame;
			break;
		default:
			break;
	}

	if (((currButtons & kButtonRight) && (!(prevButtons & kButtonRight))) ||
		((currButtons & kButtonLeft) && (!(prevButtons & kButtonLeft))) ||
		((currButtons & kButtonA) && (!(prevButtons & kButtonA))) ||
		((currButtons & kButtonB) && (!(prevButtons & kButtonB))))
	{
		gameState = gsInitGame;
	}

	pd->graphics->drawBitmap(Background, 0, 0, kBitmapUnflipped);
	FlashesDelay++;
	if (FlashesDelay == 25)
	{
		FlashesDelay = 0;
		FlashIntro();
		if (PlayerStates[0])
		{
			LivesLost = 3;
			Score = 888888;
		}
		else
		{
			LivesLost = 0;
			Score = 0;
		}
	}
	if (Score > 0)
	{
		printNumber(lcdFont, 24, 4, 8, Score, 6);
		printNumber(lcdFont, 17, 4, 8, Score, 6);
	}
	if (LivesLost >= 1)
	{
		for (X = 0; X < LivesLost; X++)
			printMessage(lcdFont, 11 + X, 4, 8, "X");
	}
	DrawGame();
}
