@echo off
REM mirrors games/stellarator/Make.bat + games/waternet/Make.bat - see this
REM directory's README.md for what makes this port different from a stock
REM game (no cut_bitmap/pushContext at runtime - extra regions defined
REM directly on the stock source PNGs instead, see src/vircon_assets.c).
if not exist obj mkdir obj
if not exist obj\images mkdir obj\images
if not exist obj\sounds mkdir obj\sounds
if not exist bin mkdir bin

echo.
echo Compile the C code
echo --------------------------
compile main.c -o obj/kaesugaesu.asm || goto :failed

echo.
echo Assemble the ASM code
echo --------------------------
assemble obj/kaesugaesu.asm -o obj/kaesugaesu.vbin || goto :failed

echo.
echo Convert the PNG textures
echo --------------------------
png2vircon assets/images/base.png -o obj/images/base.vtex || goto :failed
png2vircon assets/images/board.png -o obj/images/board.vtex || goto :failed
png2vircon assets/images/select.png -o obj/images/select.vtex || goto :failed
png2vircon assets/images/cursor.png -o obj/images/cursor.vtex || goto :failed
png2vircon assets/images/clear.png -o obj/images/clear.vtex || goto :failed
png2vircon assets/images/logo.png -o obj/images/logo.vtex || goto :failed
png2vircon assets/images/level.png -o obj/images/level.vtex || goto :failed
png2vircon assets/images/back00.png -o obj/images/back00.vtex || goto :failed
png2vircon assets/images/back01.png -o obj/images/back01.vtex || goto :failed
png2vircon assets/images/back02.png -o obj/images/back02.vtex || goto :failed
png2vircon assets/images/back03.png -o obj/images/back03.vtex || goto :failed
png2vircon assets/images/back04.png -o obj/images/back04.vtex || goto :failed
png2vircon assets/images/back05.png -o obj/images/back05.vtex || goto :failed
png2vircon assets/images/back06.png -o obj/images/back06.vtex || goto :failed
png2vircon assets/images/back07.png -o obj/images/back07.vtex || goto :failed
png2vircon assets/images/back08.png -o obj/images/back08.vtex || goto :failed
png2vircon assets/images/back09.png -o obj/images/back09.vtex || goto :failed
png2vircon assets/images/back10.png -o obj/images/back10.vtex || goto :failed
png2vircon assets/images/back11.png -o obj/images/back11.vtex || goto :failed
png2vircon assets/images/back12.png -o obj/images/back12.vtex || goto :failed
png2vircon assets/images/back13.png -o obj/images/back13.vtex || goto :failed
png2vircon assets/images/back14.png -o obj/images/back14.vtex || goto :failed
png2vircon assets/images/back15.png -o obj/images/back15.vtex || goto :failed
png2vircon assets/images/back16.png -o obj/images/back16.vtex || goto :failed
png2vircon assets/images/back17.png -o obj/images/back17.vtex || goto :failed
png2vircon assets/images/back18.png -o obj/images/back18.vtex || goto :failed
png2vircon assets/images/back19.png -o obj/images/back19.vtex || goto :failed
png2vircon assets/images/back20.png -o obj/images/back20.vtex || goto :failed
png2vircon assets/images/back21.png -o obj/images/back21.vtex || goto :failed
png2vircon assets/images/back22.png -o obj/images/back22.vtex || goto :failed
png2vircon assets/images/back23.png -o obj/images/back23.vtex || goto :failed
png2vircon assets/images/back24.png -o obj/images/back24.vtex || goto :failed

echo.
echo Convert the WAV sounds
echo --------------------------
wav2vircon assets/sounds/bgm_menu_adpcm.wav -o obj/sounds/bgm_menu_adpcm.vsnd || goto :failed
wav2vircon assets/sounds/bgm_game_adpcm.wav -o obj/sounds/bgm_game_adpcm.vsnd || goto :failed
wav2vircon assets/sounds/se_click_adpcm.wav -o obj/sounds/se_click_adpcm.vsnd || goto :failed
wav2vircon assets/sounds/se_forward_adpcm.wav -o obj/sounds/se_forward_adpcm.vsnd || goto :failed
wav2vircon assets/sounds/se_back_adpcm.wav -o obj/sounds/se_back_adpcm.vsnd || goto :failed
wav2vircon assets/sounds/se_stop_adpcm.wav -o obj/sounds/se_stop_adpcm.vsnd || goto :failed
wav2vircon assets/sounds/se_clear_adpcm.wav -o obj/sounds/se_clear_adpcm.vsnd || goto :failed

echo.
echo Pack the ROM
echo --------------------------
packrom kaesugaesu.xml -o bin/kaesugaesu_playdate.v32 || goto :failed
goto :succeeded

:failed
echo.
echo BUILD FAILED
exit /b %errorlevel%

:succeeded
echo.
echo BUILD SUCCESSFUL
exit /b

@echo on
