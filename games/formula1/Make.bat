@echo off
REM mirrors games/rubido/Make.bat/games/stellarator/Make.bat.
if not exist obj mkdir obj
if not exist obj\graphics mkdir obj\graphics
if not exist obj\sounds mkdir obj\sounds
if not exist bin mkdir bin

echo.
echo Compile the C code
echo --------------------------
compile main.c -o obj\formula1.asm || goto :failed

echo.
echo Assemble the ASM code
echo --------------------------
assemble obj\formula1.asm -o obj\formula1.vbin || goto :failed

echo.
echo Convert the PNG textures
echo --------------------------
png2vircon assets\graphics\background.png -o obj\graphics\background.vtex || goto :failed
png2vircon assets\graphics\bigfont-table-24-24.png -o obj\graphics\bigfont.vtex || goto :failed
png2vircon assets\graphics\lcdfont-table-8-8.png -o obj\graphics\lcdfont.vtex || goto :failed
png2vircon assets\graphics\enemy.png -o obj\graphics\enemy.vtex || goto :failed
png2vircon assets\graphics\player.png -o obj\graphics\player.vtex || goto :failed

echo.
echo Convert the WAV sounds
echo --------------------------
wav2vircon assets\sounds\tick.wav -o obj\sounds\tick.vsnd || goto :failed
wav2vircon assets\sounds\crash.wav -o obj\sounds\crash.vsnd || goto :failed

echo.
echo Pack the ROM
echo --------------------------
packrom formula1.xml -o bin\formula1_playdate.v32 || goto :failed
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
