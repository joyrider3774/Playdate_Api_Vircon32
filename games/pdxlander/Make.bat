@echo off
REM mirrors games/bullethell/Make.bat - see this directory's README.md for
REM what makes this port different from a stock game (no printf/snprintf,
REM real simulated crank via L/R, registered Playdate system font, real
REM LCDPattern support added to the shim for this game's checkerboard
REM control-panel backdrop).
if not exist obj mkdir obj
if not exist obj\fonts mkdir obj\fonts
if not exist bin mkdir bin

echo.
echo Compile the C code
echo --------------------------
compile main.c -o obj\pdxlander.asm || goto :failed

echo.
echo Assemble the ASM code
echo --------------------------
assemble obj\pdxlander.asm -o obj\pdxlander.vbin || goto :failed

echo.
echo Convert the font texture
echo --------------------------
png2vircon assets\fonts\Roobert-10-Bold-table-12-14.png -o obj\fonts\roobert.vtex || goto :failed

echo.
echo Pack the ROM
echo --------------------------
packrom pdxlander.xml -o bin\pdxlander_playdate.v32 || goto :failed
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
