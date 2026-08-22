@echo off
REM mirrors games/znax/Make.bat/games/rubido/Make.bat.
if not exist obj mkdir obj
if not exist obj\graphics mkdir obj\graphics
if not exist obj\fonts mkdir obj\fonts
if not exist obj\sound mkdir obj\sound
if not exist obj\music mkdir obj\music
if not exist bin mkdir bin

echo.
echo Compile the C code
echo --------------------------
compile main.c -o obj/sokoban.asm || goto :failed

echo.
echo Assemble the ASM code
echo --------------------------
assemble obj/sokoban.asm -o obj/sokoban.vbin || goto :failed

echo.
echo Convert the PNG textures
echo --------------------------
png2vircon assets/graphics/floor.png -o obj/graphics/floor.vtex || goto :failed
png2vircon assets/graphics/wall.png -o obj/graphics/wall.vtex || goto :failed
png2vircon assets/graphics/spot.png -o obj/graphics/spot.vtex || goto :failed
png2vircon assets/graphics/empty.png -o obj/graphics/empty.vtex || goto :failed
png2vircon assets/graphics/background.png -o obj/graphics/background.vtex || goto :failed
png2vircon assets/graphics/titlescreen.png -o obj/graphics/titlescreen.vtex || goto :failed
png2vircon assets/graphics/player.png -o obj/graphics/player.vtex || goto :failed
png2vircon assets/graphics/box.png -o obj/graphics/box.vtex || goto :failed
png2vircon "assets/fonts/Roboto-Black-12-table-15-15.png" -o obj/fonts/Roboto-Black-12.vtex || goto :failed
png2vircon "assets/fonts/Roboto-Black-16-table-20-20.png" -o obj/fonts/Roboto-Black-16.vtex || goto :failed
png2vircon "assets/fonts/Roboto-Black-24-table-30-29.png" -o obj/fonts/Roboto-Black-24.vtex || goto :failed

echo.
echo Convert the WAV sounds
echo --------------------------
wav2vircon assets/sounds/stageend.wav -o obj/sound/stageend.vsnd || goto :failed
wav2vircon assets/sounds/error.wav -o obj/sound/error.vsnd || goto :failed
wav2vircon assets/sounds/select.wav -o obj/sound/select.vsnd || goto :failed
wav2vircon assets/sounds/menu.wav -o obj/sound/menu.vsnd || goto :failed
wav2vircon assets/sounds/back.wav -o obj/sound/back.vsnd || goto :failed
wav2vircon assets/sounds/move.wav -o obj/sound/move.vsnd || goto :failed
wav2vircon assets/music/title.wav -o obj/music/title.vsnd || goto :failed
wav2vircon "assets/music/041415calmbgm.wav" -o obj/music/041415calmbgm.vsnd || goto :failed
wav2vircon assets/music/periwinkle.wav -o obj/music/periwinkle.vsnd || goto :failed
wav2vircon "assets/music/Puzzle_Game_3.wav" -o "obj/music/Puzzle_Game_3.vsnd" || goto :failed

echo.
echo Pack the ROM
echo --------------------------
packrom sokoban.xml -o bin/sokoban_playdate.v32 || goto :failed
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
