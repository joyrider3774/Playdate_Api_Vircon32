@echo off
REM mirrors games/bunnymark/Make.bat/games/playing-with-blocks/Make.bat.
if not exist obj mkdir obj
if not exist obj\fonts mkdir obj\fonts
if not exist bin mkdir bin

echo.
echo Compile the C code
echo --------------------------
compile main.c -o obj/worm.asm || goto :failed

echo.
echo Assemble the ASM code
echo --------------------------
assemble obj/worm.asm -o obj/worm.vbin || goto :failed

echo.
echo Convert the PNG textures
echo --------------------------
png2vircon "assets/fonts/SpaceMono-Bold-table-24-29.png" -o obj/fonts/SpaceMono-Bold.vtex || goto :failed

echo.
echo Pack the ROM
echo --------------------------
packrom worm.xml -o bin/worm_playdate.v32 || goto :failed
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
