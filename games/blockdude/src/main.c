/* *****************************************************************************
*  games/blockdude/src/main.c                                                 *
*  --------------------------------------------------------------------------- *
*  Port of the original main.c. Dropped the `#ifdef _WINDLL __declspec(...)`   *
*  block (dead code on this platform). `arg` is `int`, not `uint32_t`.         *
*  `setUpdateCallback` takes `&mainLoop` (mandatory `&function`). `logToConsole` *
*  is dropped (this shim's version is fixed-arity/no-format, and the original   *
*  call was just a UUID string with nothing depending on it).                 *
***************************************************************************** */

int eventHandler(PlaydateAPI* playdate, PDSystemEvent event, int arg)
{
	if (event == kEventInit)
	{
		setPDPtr(playdate);
		playdate->display->setRefreshRate(FRAMERATE);
		playdate->system->setUpdateCallback(&mainLoop, NULL);
		setupGame();
	}

	if (event == kEventTerminate)
	{
		terminateGame();
	}

	return 0;
}
