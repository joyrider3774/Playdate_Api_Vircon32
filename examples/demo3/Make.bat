@echo off
REM mirrors examples/demo1/Make.bat + the standard png2vircon asset-conversion
REM pattern used throughout games/*
if not exist obj mkdir obj
if not exist bin mkdir bin

echo.
echo Compile the C code
echo --------------------------
compile main.c -o obj\demo3.asm || goto :failedcomp

echo.
echo Assemble the ASM code
echo --------------------------
assemble obj\demo3.asm -o obj\demo3.vbin || goto :failedass

echo.
echo Convert the PNG textures
echo --------------------------
png2vircon assets\icon.png -o obj\icon.vtex || goto :failedbuild
png2vircon assets\frames.png -o obj\frames.vtex || goto :failedbuild
png2vircon assets\minisans.png -o obj\minisans.vtex || goto :failedbuild

echo.
echo Pack the ROM
echo --------------------------
packrom demo3.xml -o bin\demo3.v32 || goto :failedbuild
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
