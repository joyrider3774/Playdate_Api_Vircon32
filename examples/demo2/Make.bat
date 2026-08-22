@echo off
REM mirrors examples/demo1/Make.bat
if not exist obj mkdir obj
if not exist bin mkdir bin

echo.
echo Compile the C code
echo --------------------------
compile main.c -o obj\demo2.asm || goto :failedcomp

echo.
echo Assemble the ASM code
echo --------------------------
assemble obj\demo2.asm -o obj\demo2.vbin || goto :failedass

echo.
echo Pack the ROM
echo --------------------------
packrom demo2.xml -o bin\demo2.v32 || goto :failedbuild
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
