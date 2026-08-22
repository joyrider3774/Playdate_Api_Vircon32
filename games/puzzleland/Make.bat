@echo off
REM mirrors games/rubido/Make.bat/games/sokoban/Make.bat.
if not exist obj mkdir obj
if not exist obj\graphics mkdir obj\graphics
if not exist obj\fonts mkdir obj\fonts
if not exist obj\sounds mkdir obj\sounds
if not exist obj\music mkdir obj\music
if not exist bin mkdir bin

echo.
echo Compile the C code
echo --------------------------
compile main.c -o obj/puzzleland.asm || goto :failed

echo.
echo Assemble the ASM code
echo --------------------------
assemble obj/puzzleland.asm -o obj/puzzleland.vbin || goto :failed

echo.
echo Convert the PNG textures
echo --------------------------
png2vircon assets/graphics/betweenstage.png -o obj/graphics/betweenstage.vtex || goto :failed
png2vircon assets/graphics/betweenstagelevel1.png -o obj/graphics/betweenstagelevel1.vtex || goto :failed
png2vircon assets/graphics/blockactiveimage.png -o obj/graphics/blockactiveimage.vtex || goto :failed
png2vircon assets/graphics/blockimage.png -o obj/graphics/blockimage.vtex || goto :failed
png2vircon assets/graphics/border1.png -o obj/graphics/border1.vtex || goto :failed
png2vircon assets/graphics/border2.png -o obj/graphics/border2.vtex || goto :failed
png2vircon assets/graphics/border3.png -o obj/graphics/border3.vtex || goto :failed
png2vircon assets/graphics/border4.png -o obj/graphics/border4.vtex || goto :failed
png2vircon assets/graphics/border5.png -o obj/graphics/border5.vtex || goto :failed
png2vircon assets/graphics/border6.png -o obj/graphics/border6.vtex || goto :failed
png2vircon assets/graphics/border7.png -o obj/graphics/border7.vtex || goto :failed
png2vircon assets/graphics/bridge.png -o obj/graphics/bridge.vtex || goto :failed
png2vircon assets/graphics/bridge-frames.png -o obj/graphics/bridge-frames.vtex || goto :failed
png2vircon assets/graphics/hand.png -o obj/graphics/hand.vtex || goto :failed
png2vircon assets/graphics/intro.png -o obj/graphics/intro.vtex || goto :failed
png2vircon assets/graphics/oldman.png -o obj/graphics/oldman.vtex || goto :failed
png2vircon assets/graphics/optionsselect.png -o obj/graphics/optionsselect.vtex || goto :failed
png2vircon assets/graphics/paper.png -o obj/graphics/paper.vtex || goto :failed
png2vircon assets/graphics/roombackground.png -o obj/graphics/roombackground.vtex || goto :failed
png2vircon assets/graphics/ryf-cloud.png -o obj/graphics/ryf-cloud.vtex || goto :failed
png2vircon assets/graphics/ryf-fairy.png -o obj/graphics/ryf-fairy.vtex || goto :failed
png2vircon assets/graphics/ryf-player.png -o obj/graphics/ryf-player.vtex || goto :failed
png2vircon assets/graphics/ryf-shadow.png -o obj/graphics/ryf-shadow.vtex || goto :failed
png2vircon assets/graphics/ryf-smallcloud.png -o obj/graphics/ryf-smallcloud.vtex || goto :failed
png2vircon assets/graphics/select.png -o obj/graphics/select.vtex || goto :failed
png2vircon assets/graphics/spaceship.png -o obj/graphics/spaceship.vtex || goto :failed
png2vircon assets/graphics/stageblock1.png -o obj/graphics/stageblock1.vtex || goto :failed
png2vircon assets/graphics/stageblock2.png -o obj/graphics/stageblock2.vtex || goto :failed
png2vircon assets/graphics/stageblock3.png -o obj/graphics/stageblock3.vtex || goto :failed
png2vircon assets/graphics/stageblock4.png -o obj/graphics/stageblock4.vtex || goto :failed
png2vircon assets/graphics/stageblock5.png -o obj/graphics/stageblock5.vtex || goto :failed
png2vircon assets/graphics/stageblock6.png -o obj/graphics/stageblock6.vtex || goto :failed
png2vircon assets/graphics/stageblock7.png -o obj/graphics/stageblock7.vtex || goto :failed
png2vircon assets/graphics/stageblock8.png -o obj/graphics/stageblock8.vtex || goto :failed
png2vircon assets/graphics/stageblock9.png -o obj/graphics/stageblock9.vtex || goto :failed
png2vircon assets/graphics/stageblock10.png -o obj/graphics/stageblock10.vtex || goto :failed
png2vircon assets/graphics/stageclearkader.png -o obj/graphics/stageclearkader.vtex || goto :failed
png2vircon assets/graphics/title.png -o obj/graphics/title.vtex || goto :failed
png2vircon assets/graphics/titleselector.png -o obj/graphics/titleselector.vtex || goto :failed

png2vircon assets/fonts/Asheville-Sans-14-Bold-table-20-20.png -o obj/fonts/Asheville-Sans-14-Bold.vtex || goto :failed
png2vircon assets/fonts/MiniSans-table.png -o obj/fonts/MiniSans-table.vtex || goto :failed
png2vircon assets/fonts/MiniSans2X-table.png -o obj/fonts/MiniSans2X-table.vtex || goto :failed

echo.
echo Convert the WAV sounds
echo --------------------------
wav2vircon assets/sounds/bridge.wav -o obj/sounds/bridge.vsnd || goto :failed
wav2vircon assets/sounds/drop.wav -o obj/sounds/drop.vsnd || goto :failed
wav2vircon assets/sounds/elf.wav -o obj/sounds/elf.vsnd || goto :failed
wav2vircon assets/sounds/error.wav -o obj/sounds/error.vsnd || goto :failed
wav2vircon assets/sounds/menu.wav -o obj/sounds/menu.vsnd || goto :failed
wav2vircon assets/sounds/pickup.wav -o obj/sounds/pickup.vsnd || goto :failed
wav2vircon assets/sounds/rotate.wav -o obj/sounds/rotate.vsnd || goto :failed
wav2vircon assets/sounds/select.wav -o obj/sounds/select.vsnd || goto :failed
wav2vircon assets/sounds/stageend.wav -o obj/sounds/stageend.vsnd || goto :failed
wav2vircon assets/sounds/text.wav -o obj/sounds/text.vsnd || goto :failed
wav2vircon assets/music/game1.wav -o obj/music/game1.vsnd || goto :failed
wav2vircon assets/music/game2.wav -o obj/music/game2.vsnd || goto :failed
wav2vircon assets/music/oldman.wav -o obj/music/oldman.vsnd || goto :failed
wav2vircon assets/music/stage.wav -o obj/music/stage.vsnd || goto :failed
wav2vircon assets/music/title.wav -o obj/music/title.vsnd || goto :failed

echo.
echo Pack the ROM
echo --------------------------
packrom puzzleland.xml -o bin/puzzleland_playdate.v32 || goto :failed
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
