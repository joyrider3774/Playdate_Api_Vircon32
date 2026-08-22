@echo off
REM mirrors examples/demo1/Make.bat + C:\github\sokoban_vircon32\Make.bat
REM (the standard png2vircon/wav2vircon asset-conversion pattern) - see
REM this directory's README.md for what makes this port different from a
REM stock game (asset-registration bridge, texture reflow, etc).
if not exist obj mkdir obj
if not exist obj\images mkdir obj\images
if not exist obj\sounds mkdir obj\sounds
if not exist bin mkdir bin

echo.
echo Compile the C code
echo --------------------------
compile main.c -o obj\waternet.asm || goto :failed

echo.
echo Assemble the ASM code
echo --------------------------
assemble obj\waternet.asm -o obj\waternet.vbin || goto :failed

echo.
echo Convert the PNG textures
echo --------------------------
png2vircon assets\images\blocktiles.png -o obj\images\blocktiles.vtex || goto :failed
png2vircon assets\images\blocktiles2.png -o obj\images\blocktiles2.vtex || goto :failed
png2vircon assets\images\blocktiles3.png -o obj\images\blocktiles3.vtex || goto :failed
png2vircon assets\images\blocktiles4.png -o obj\images\blocktiles4.vtex || goto :failed
png2vircon assets\images\blocktiles5.png -o obj\images\blocktiles5.vtex || goto :failed
png2vircon assets\images\blocktiles6.png -o obj\images\blocktiles6.vtex || goto :failed
png2vircon assets\images\blocktiles7.png -o obj\images\blocktiles7.vtex || goto :failed
png2vircon assets\images\blocktiles8.png -o obj\images\blocktiles8.vtex || goto :failed
png2vircon assets\images\blocktiles9.png -o obj\images\blocktiles9.vtex || goto :failed
png2vircon assets\images\blocktiles10.png -o obj\images\blocktiles10.vtex || goto :failed
png2vircon assets\images\blocktiles11.png -o obj\images\blocktiles11.vtex || goto :failed
png2vircon assets\images\blocktiles12.png -o obj\images\blocktiles12.vtex || goto :failed
png2vircon assets\images\blocktiles13.png -o obj\images\blocktiles13.vtex || goto :failed
png2vircon assets\images\blocktiles14.png -o obj\images\blocktiles14.vtex || goto :failed
png2vircon assets\images\blocktiles15.png -o obj\images\blocktiles15.vtex || goto :failed
png2vircon assets\images\blocktiles16.png -o obj\images\blocktiles16.vtex || goto :failed
png2vircon assets\images\blocktiles17.png -o obj\images\blocktiles17.vtex || goto :failed
png2vircon assets\images\blocktiles18.png -o obj\images\blocktiles18.vtex || goto :failed
png2vircon assets\images\blocktiles19.png -o obj\images\blocktiles19.vtex || goto :failed
png2vircon assets\images\blocktiles20.png -o obj\images\blocktiles20.vtex || goto :failed
png2vircon assets\images\blocktiles21.png -o obj\images\blocktiles21.vtex || goto :failed
png2vircon assets\images\blocktiles22.png -o obj\images\blocktiles22.vtex || goto :failed
png2vircon assets\images\blocktiles23.png -o obj\images\blocktiles23.vtex || goto :failed
png2vircon assets\images\blocktiles24.png -o obj\images\blocktiles24.vtex || goto :failed
png2vircon assets\images\selectortiles.png -o obj\images\selectortiles.vtex || goto :failed
png2vircon assets\images\congratstiles.png -o obj\images\congratstiles.vtex || goto :failed
png2vircon assets\images\titlescreen.png -o obj\images\titlescreen.vtex || goto :failed
png2vircon assets\images\congratsscreen.png -o obj\images\congratsscreen.vtex || goto :failed

echo.
echo Convert the WAV sounds
echo --------------------------
wav2vircon assets\sound\gamemove.wav -o obj\sounds\gamemove.vsnd || goto :failed
wav2vircon assets\sound\error.wav -o obj\sounds\error.vsnd || goto :failed
wav2vircon assets\sound\menuselect.wav -o obj\sounds\menuselect.vsnd || goto :failed
wav2vircon assets\sound\menuback.wav -o obj\sounds\menuback.vsnd || goto :failed
wav2vircon assets\sound\gameaction.wav -o obj\sounds\gameaction.vsnd || goto :failed
wav2vircon assets\sound\menuacknowledge.wav -o obj\sounds\menuacknowledge.vsnd || goto :failed
wav2vircon assets\music\title.wav -o obj\sounds\mus_title.vsnd || goto :failed
wav2vircon assets\music\leveldone.wav -o obj\sounds\mus_leveldone.vsnd || goto :failed
wav2vircon assets\music\levelscleared.wav -o obj\sounds\mus_levelscleared.vsnd || goto :failed
wav2vircon assets\music\game.wav -o obj\sounds\mus_game.vsnd || goto :failed

echo.
echo Pack the ROM
echo --------------------------
packrom waternet.xml -o bin\waternet_playdate.v32 || goto :failed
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
