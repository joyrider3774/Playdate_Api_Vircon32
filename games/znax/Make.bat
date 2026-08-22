@echo off
REM mirrors games/worm/Make.bat/games/rubido/Make.bat.
if not exist obj mkdir obj
if not exist obj\images mkdir obj\images
if not exist obj\fonts mkdir obj\fonts
if not exist obj\sound mkdir obj\sound
if not exist obj\music mkdir obj\music
if not exist bin mkdir bin

echo.
echo Compile the C code
echo --------------------------
compile main.c -o obj/znax.asm || goto :failed

echo.
echo Assemble the ASM code
echo --------------------------
assemble obj/znax.asm -o obj/znax.vbin || goto :failed

echo.
echo Convert the PNG textures
echo --------------------------
png2vircon assets/images/timeover.png -o obj/images/timeover.vtex || goto :failed
png2vircon assets/images/highscores.png -o obj/images/highscores.vtex || goto :failed
png2vircon assets/images/background.png -o obj/images/background.vtex || goto :failed
png2vircon assets/images/ready.png -o obj/images/ready.vtex || goto :failed
png2vircon assets/images/go.png -o obj/images/go.vtex || goto :failed
png2vircon assets/images/intro1.png -o obj/images/intro1.vtex || goto :failed
png2vircon assets/images/intro2.png -o obj/images/intro2.vtex || goto :failed
png2vircon assets/images/titlescreen.png -o obj/images/titlescreen.vtex || goto :failed
png2vircon assets/images/credits.png -o obj/images/credits.vtex || goto :failed
png2vircon assets/images/cursor.png -o obj/images/cursor.vtex || goto :failed
png2vircon assets/images/play1.png -o obj/images/play1.vtex || goto :failed
png2vircon assets/images/play2.png -o obj/images/play2.vtex || goto :failed
png2vircon assets/images/highscores1.png -o obj/images/highscores1.vtex || goto :failed
png2vircon assets/images/highscores2.png -o obj/images/highscores2.vtex || goto :failed
png2vircon assets/images/credits1.png -o obj/images/credits1.vtex || goto :failed
png2vircon assets/images/credits2.png -o obj/images/credits2.vtex || goto :failed
png2vircon assets/images/selectgame.png -o obj/images/selectgame.vtex || goto :failed
png2vircon assets/images/fixedtimer1.png -o obj/images/fixedtimer1.vtex || goto :failed
png2vircon assets/images/fixedtimer2.png -o obj/images/fixedtimer2.vtex || goto :failed
png2vircon assets/images/relativetimer1.png -o obj/images/relativetimer1.vtex || goto :failed
png2vircon assets/images/relativetimer2.png -o obj/images/relativetimer2.vtex || goto :failed
png2vircon assets/images/blocks-table-23-23.png -o obj/images/blocks.vtex || goto :failed
png2vircon "assets/fonts/Roobert-10-Bold-table-12-14.png" -o obj/fonts/Roobert-10-Bold.vtex || goto :failed

echo.
echo Convert the WAV sounds
echo --------------------------
wav2vircon assets/sounds/blockselect.wav -o obj/sound/blockselect.vsnd || goto :failed
wav2vircon assets/sounds/delete.wav -o obj/sound/delete.vsnd || goto :failed
wav2vircon assets/sounds/error.wav -o obj/sound/error.vsnd || goto :failed
wav2vircon assets/sounds/fiveminute.wav -o obj/sound/fiveminute.vsnd || goto :failed
wav2vircon assets/sounds/menu.wav -o obj/sound/menu.vsnd || goto :failed
wav2vircon assets/sounds/one.wav -o obj/sound/one.vsnd || goto :failed
wav2vircon assets/sounds/oneminute.wav -o obj/sound/oneminute.vsnd || goto :failed
wav2vircon assets/sounds/readygo.wav -o obj/sound/readygo.vsnd || goto :failed
wav2vircon assets/sounds/select.wav -o obj/sound/select.vsnd || goto :failed
wav2vircon assets/sounds/three.wav -o obj/sound/three.vsnd || goto :failed
wav2vircon assets/sounds/timeover.wav -o obj/sound/timeover.vsnd || goto :failed
wav2vircon assets/sounds/two.wav -o obj/sound/two.vsnd || goto :failed
wav2vircon assets/sounds/welcome.wav -o obj/sound/welcome.vsnd || goto :failed
wav2vircon assets/music/title.wav -o obj/music/title.vsnd || goto :failed

echo.
echo Pack the ROM
echo --------------------------
packrom znax.xml -o bin/znax_playdate.v32 || goto :failed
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
