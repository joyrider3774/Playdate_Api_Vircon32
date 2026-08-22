@echo off
REM mirrors games/playing-with-blocks/Make.bat/games/kaesugaesu/Make.bat - see
REM this directory's README.md for what makes this port different from a
REM stock game.
if not exist obj mkdir obj
if not exist obj\images mkdir obj\images
if not exist obj\fonts mkdir obj\fonts
if not exist bin mkdir bin

echo.
echo Compile the C code
echo --------------------------
compile main.c -o obj/bunnymark.asm || goto :failed

echo.
echo Assemble the ASM code
echo --------------------------
assemble obj/bunnymark.asm -o obj/bunnymark.vbin || goto :failed

echo.
echo Convert the PNG textures
echo --------------------------
png2vircon assets/images/wabbit_alpha.png -o obj/images/wabbit_alpha.vtex || goto :failed
png2vircon "assets/fonts/Asheville-Sans-14-Light-table-20-20.png" -o obj/fonts/Asheville-Sans-14-Light.vtex || goto :failed

echo.
echo Pack the ROM
echo --------------------------
packrom bunnymark.xml -o bin/bunnymark_playdate.v32 || goto :failed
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
