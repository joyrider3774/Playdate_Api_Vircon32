@echo off
REM mirrors C:\github\Asteroids_Vircon32\Make.bat
if not exist obj mkdir obj
if not exist bin mkdir bin

echo.
echo Compile the C code
echo --------------------------
compile main.c -o obj\demo1.asm || goto :failedcomp

echo.
echo Assemble the ASM code
echo --------------------------
assemble obj\demo1.asm -o obj\demo1.vbin || goto :failedass

echo.
echo Pack the ROM
echo --------------------------
packrom demo1.xml -o bin\demo1.v32 || goto :failedbuild
goto :succeeded

:failedcomp
echo.
echo COMPILATION FAILED
exit /b %errorlevel%

:failedass
echo.
echo ASSEMBLY FAILED
exit /b %errorlevel%

:failedbuild
echo.
echo BUILD FAILED
exit /b %errorlevel%

:succeeded
echo.
echo BUILD SUCCESSFUL
exit /b

@echo on
