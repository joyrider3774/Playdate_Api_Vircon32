@echo off
REM mirrors games/puzzleland/Make.bat/games/retrotime/Make.bat - the standard
REM png2vircon/wav2vircon asset-conversion pattern. See this directory's
REM README.md for what makes this port different from a stock game (the
REM rewritten Aseprite JSON sprite-atlas bridge, tools/gen_sprites.py).
if not exist obj mkdir obj
if not exist obj\images mkdir obj\images
if not exist obj\fonts mkdir obj\fonts
if not exist obj\sounds mkdir obj\sounds
if not exist bin mkdir bin

echo.
echo Compile the C code
echo --------------------------
compile main.c -o obj\witches.asm || goto :failed

echo.
echo Assemble the ASM code
echo --------------------------
assemble obj\witches.asm -o obj\witches.vbin || goto :failed

echo.
echo Convert the PNG textures
echo --------------------------
png2vircon assets\images\aim.png -o obj\images\aim.vtex || goto :failed
png2vircon assets\images\back.png -o obj\images\back.vtex || goto :failed
png2vircon assets\images\cat.png -o obj\images\cat.vtex || goto :failed
png2vircon assets\images\crystal.png -o obj\images\crystal.vtex || goto :failed
png2vircon assets\images\fade.png -o obj\images\fade.vtex || goto :failed
png2vircon assets\images\logo.png -o obj\images\logo.vtex || goto :failed
png2vircon assets\images\magic.png -o obj\images\magic.vtex || goto :failed
png2vircon assets\images\notice.png -o obj\images\notice.vtex || goto :failed
png2vircon assets\images\rival.png -o obj\images\rival.vtex || goto :failed
png2vircon assets\images\status.png -o obj\images\status.vtex || goto :failed
png2vircon assets\images\you.png -o obj\images\you.vtex || goto :failed
png2vircon assets\fonts\font-0-table-16-16.png -o obj\fonts\font-0.vtex || goto :failed
png2vircon assets\fonts\font-game-table-16-16.png -o obj\fonts\font-game.vtex || goto :failed

echo.
echo Convert the WAV sounds
echo --------------------------
wav2vircon assets\sounds\bgm.wav -o obj\sounds\bgm.vsnd || goto :failed
wav2vircon assets\sounds\cat.wav -o obj\sounds\cat.vsnd || goto :failed
wav2vircon assets\sounds\hit.wav -o obj\sounds\hit.vsnd || goto :failed
wav2vircon assets\sounds\jump.wav -o obj\sounds\jump.vsnd || goto :failed
wav2vircon assets\sounds\lose.wav -o obj\sounds\lose.vsnd || goto :failed
wav2vircon assets\sounds\null.wav -o obj\sounds\null.vsnd || goto :failed
wav2vircon assets\sounds\pi.wav -o obj\sounds\pi.vsnd || goto :failed
wav2vircon assets\sounds\pipo.wav -o obj\sounds\pipo.vsnd || goto :failed
wav2vircon assets\sounds\po.wav -o obj\sounds\po.vsnd || goto :failed
wav2vircon assets\sounds\win.wav -o obj\sounds\win.vsnd || goto :failed

echo.
echo Pack the ROM
echo --------------------------
packrom witches.xml -o bin\witches_playdate.v32 || goto :failed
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
