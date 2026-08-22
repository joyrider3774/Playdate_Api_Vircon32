@echo off
REM mirrors games/formula1/Make.bat/games/bunnymark/Make.bat - see this
REM directory's README.md for what makes this port different from a stock
REM game. No sound assets at all - this game has none (see README.md).
if not exist obj mkdir obj
if not exist obj\images mkdir obj\images
if not exist obj\fonts mkdir obj\fonts
if not exist bin mkdir bin

echo.
echo Compile the C code
echo --------------------------
compile main.c -o obj\deathstarshooter.asm || goto :failed

echo.
echo Assemble the ASM code
echo --------------------------
assemble obj\deathstarshooter.asm -o obj\deathstarshooter.vbin || goto :failed

echo.
echo Convert the PNG textures
echo --------------------------
png2vircon assets\images\welcome.png -o obj\images\welcome.vtex || goto :failed
png2vircon assets\images\useTheCrank.png -o obj\images\useTheCrank.vtex || goto :failed
png2vircon assets\images\deathStar.png -o obj\images\deathStar.vtex || goto :failed
png2vircon assets\images\ships-table-12-12.png -o obj\images\ships.vtex || goto :failed
png2vircon assets\fonts\Asheville-Sans-14-Bold-white.png -o obj\fonts\Asheville-Sans-14-Bold.vtex || goto :failed
png2vircon assets\fonts\Nontendo-Bold-2x-ascii-white.png -o obj\fonts\Nontendo-Bold-2x.vtex || goto :failed

echo.
echo Pack the ROM
echo --------------------------
packrom deathstarshooter.xml -o bin\deathstarshooter_playdate.v32 || goto :failed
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
