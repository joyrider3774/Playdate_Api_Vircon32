@echo off
REM mirrors games/sokoban/Make.bat/games/znax/Make.bat.
if not exist obj mkdir obj
if not exist obj\graphics mkdir obj\graphics
if not exist obj\fonts mkdir obj\fonts
if not exist obj\sound mkdir obj\sound
if not exist obj\music mkdir obj\music
if not exist bin mkdir bin

echo.
echo Compile the C code
echo --------------------------
compile main.c -o obj/blockdude.asm || goto :failed

echo.
echo Assemble the ASM code
echo --------------------------
assemble obj/blockdude.asm -o obj/blockdude.vbin || goto :failed

echo.
echo Convert the PNG textures
echo --------------------------
png2vircon assets/graphics/floor-table-16-16.png -o obj/graphics/floor.vtex || goto :failed
png2vircon assets/graphics/player-table-16-16.png -o obj/graphics/player.vtex || goto :failed
png2vircon assets/graphics/box-table-16-16.png -o obj/graphics/box.vtex || goto :failed
png2vircon assets/graphics/empty-table-16-16.png -o obj/graphics/empty.vtex || goto :failed
png2vircon assets/graphics/door-table-16-16.png -o obj/graphics/door.vtex || goto :failed
png2vircon assets/graphics/floorleft-table-16-16.png -o obj/graphics/floorleft.vtex || goto :failed
png2vircon assets/graphics/floorright-table-16-16.png -o obj/graphics/floorright.vtex || goto :failed
png2vircon assets/graphics/earthgrassright-table-16-16.png -o obj/graphics/earthgrassright.vtex || goto :failed
png2vircon assets/graphics/earthgrassleft-table-16-16.png -o obj/graphics/earthgrassleft.vtex || goto :failed
png2vircon assets/graphics/earthleft-table-16-16.png -o obj/graphics/earthleft.vtex || goto :failed
png2vircon assets/graphics/earthright-table-16-16.png -o obj/graphics/earthright.vtex || goto :failed
png2vircon assets/graphics/earthmiddle-table-16-16.png -o obj/graphics/earthmiddle.vtex || goto :failed
png2vircon assets/graphics/floatingfloor-table-16-16.png -o obj/graphics/floatingfloor.vtex || goto :failed
png2vircon assets/graphics/floatingfloorleft-table-16-16.png -o obj/graphics/floatingfloorleft.vtex || goto :failed
png2vircon assets/graphics/floatingfloorright-table-16-16.png -o obj/graphics/floatingfloorright.vtex || goto :failed
png2vircon assets/graphics/floatingfloormiddle-table-16-16.png -o obj/graphics/floatingfloormiddle.vtex || goto :failed
png2vircon assets/graphics/tower-table-16-16.png -o obj/graphics/tower.vtex || goto :failed
png2vircon assets/graphics/starttower-table-16-16.png -o obj/graphics/starttower.vtex || goto :failed
png2vircon assets/graphics/towershaft-table-16-16.png -o obj/graphics/towershaft.vtex || goto :failed
png2vircon assets/graphics/roof1-table-16-16.png -o obj/graphics/roof1.vtex || goto :failed
png2vircon assets/graphics/roof2-table-16-16.png -o obj/graphics/roof2.vtex || goto :failed
png2vircon assets/graphics/roofcornerleft-table-16-16.png -o obj/graphics/roofcornerleft.vtex || goto :failed
png2vircon assets/graphics/roofcornerright-table-16-16.png -o obj/graphics/roofcornerright.vtex || goto :failed
png2vircon assets/graphics/roofdownright-table-16-16.png -o obj/graphics/roofdownright.vtex || goto :failed
png2vircon assets/graphics/roofdownleft-table-16-16.png -o obj/graphics/roofdownleft.vtex || goto :failed
png2vircon assets/graphics/roofcornerboth-table-16-16.png -o obj/graphics/roofcornerboth.vtex || goto :failed
png2vircon assets/graphics/intro1.png -o obj/graphics/intro1.vtex || goto :failed
png2vircon assets/graphics/intro2.png -o obj/graphics/intro2.vtex || goto :failed
png2vircon assets/graphics/intro3.png -o obj/graphics/intro3.vtex || goto :failed
png2vircon assets/graphics/intro4.png -o obj/graphics/intro4.vtex || goto :failed
png2vircon assets/graphics/titlescreen.png -o obj/graphics/titlescreen.vtex || goto :failed
png2vircon assets/fonts/NanoSans-ascii.png -o obj/fonts/Nano.vtex || goto :failed
png2vircon assets/fonts/MiniSans-ascii.png -o obj/fonts/Mini.vtex || goto :failed
png2vircon assets/fonts/MiniSans2X-ascii.png -o obj/fonts/Mini2X.vtex || goto :failed

echo.
echo Convert the WAV sounds
echo --------------------------
wav2vircon assets/sounds/stageend.wav -o obj/sound/stageend.vsnd || goto :failed
wav2vircon assets/sounds/select.wav -o obj/sound/select.vsnd || goto :failed
wav2vircon assets/sounds/menu.wav -o obj/sound/menu.vsnd || goto :failed
wav2vircon assets/sounds/back.wav -o obj/sound/back.vsnd || goto :failed
wav2vircon assets/sounds/pickup.wav -o obj/sound/pickup.vsnd || goto :failed
wav2vircon assets/sounds/drop.wav -o obj/sound/drop.vsnd || goto :failed
wav2vircon assets/sounds/jump.wav -o obj/sound/jump.vsnd || goto :failed
wav2vircon assets/sounds/walk.wav -o obj/sound/walk.vsnd || goto :failed
wav2vircon assets/sounds/fall.wav -o obj/sound/fall.vsnd || goto :failed
wav2vircon assets/music/title.wav -o obj/music/title.vsnd || goto :failed

echo.
echo Pack the ROM
echo --------------------------
packrom Blockdude.xml -o bin/blockdude_playdate.v32 || goto :failed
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
