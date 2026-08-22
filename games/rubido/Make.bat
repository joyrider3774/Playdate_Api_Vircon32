@echo off
REM mirrors games/worm/Make.bat/games/playing-with-blocks/Make.bat.
if not exist obj mkdir obj
if not exist obj\graphics mkdir obj\graphics
if not exist obj\fonts mkdir obj\fonts
if not exist obj\sounds mkdir obj\sounds
if not exist obj\music mkdir obj\music
if not exist bin mkdir bin

echo.
echo Compile the C code
echo --------------------------
compile main.c -o obj/rubido.asm || goto :failed

echo.
echo Assemble the ASM code
echo --------------------------
assemble obj/rubido.asm -o obj/rubido.vbin || goto :failed

echo.
echo Convert the PNG textures
echo --------------------------
png2vircon assets/graphics/background.png -o obj/graphics/background.vtex || goto :failed
png2vircon assets/graphics/peg.png -o obj/graphics/peg.vtex || goto :failed
png2vircon assets/graphics/infoveryeasy.png -o obj/graphics/infoveryeasy.vtex || goto :failed
png2vircon assets/graphics/infoeasy.png -o obj/graphics/infoeasy.vtex || goto :failed
png2vircon assets/graphics/infohard.png -o obj/graphics/infohard.vtex || goto :failed
png2vircon assets/graphics/infoveryhard.png -o obj/graphics/infoveryhard.vtex || goto :failed
png2vircon assets/graphics/veryeasy1.png -o obj/graphics/veryeasy1.vtex || goto :failed
png2vircon assets/graphics/easy1.png -o obj/graphics/easy1.vtex || goto :failed
png2vircon assets/graphics/hard1.png -o obj/graphics/hard1.vtex || goto :failed
png2vircon assets/graphics/veryhard1.png -o obj/graphics/veryhard1.vtex || goto :failed
png2vircon assets/graphics/credits.png -o obj/graphics/credits.vtex || goto :failed
png2vircon assets/graphics/titlescreen.png -o obj/graphics/titlescreen.vtex || goto :failed
png2vircon assets/graphics/newgame1.png -o obj/graphics/newgame1.vtex || goto :failed
png2vircon assets/graphics/newgame2.png -o obj/graphics/newgame2.vtex || goto :failed
png2vircon assets/graphics/credits1.png -o obj/graphics/credits1.vtex || goto :failed
png2vircon assets/graphics/credits2.png -o obj/graphics/credits2.vtex || goto :failed
png2vircon "assets/fonts/Asheville-Sans-14-Bold-table-20-20.png" -o obj/fonts/Asheville-Sans-14-Bold.vtex || goto :failed

echo.
echo Convert the WAV sounds
echo --------------------------
wav2vircon assets/sounds/select.wav -o obj/sounds/select.vsnd || goto :failed
wav2vircon assets/sounds/good.wav -o obj/sounds/good.vsnd || goto :failed
wav2vircon assets/sounds/wrong.wav -o obj/sounds/wrong.vsnd || goto :failed
wav2vircon assets/sounds/start.wav -o obj/sounds/start.vsnd || goto :failed
wav2vircon assets/sounds/winner.wav -o obj/sounds/winner.vsnd || goto :failed
wav2vircon assets/sounds/loser.wav -o obj/sounds/loser.vsnd || goto :failed
wav2vircon assets/music/rubido.wav -o obj/music/rubido.vsnd || goto :failed

echo.
echo Pack the ROM
echo --------------------------
packrom rubido.xml -o bin/rubido_playdate.v32 || goto :failed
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
