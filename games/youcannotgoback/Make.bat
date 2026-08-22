@echo off
REM mirrors games/deathstarshooter/Make.bat/games/formula1/Make.bat.
if not exist obj mkdir obj
if not exist obj\images mkdir obj\images
if not exist obj\fonts mkdir obj\fonts
if not exist obj\sounds mkdir obj\sounds
if not exist bin mkdir bin

echo.
echo Compile the C code
echo --------------------------
compile main.c -o obj\youcannotgoback.asm || goto :failed

echo.
echo Assemble the ASM code
echo --------------------------
assemble obj\youcannotgoback.asm -o obj\youcannotgoback.vbin || goto :failed

echo.
echo Convert the PNG textures
echo --------------------------
png2vircon assets\images\spritesheet-table-8-8.png -o obj\images\spritesheet.vtex || goto :failed
png2vircon assets\images\floorArrow-table-16-16.png -o obj\images\floorArrow.vtex || goto :failed
png2vircon assets\images\clack-table-19-15.png -o obj\images\clack.vtex || goto :failed
png2vircon assets\images\player-table-16-16.png -o obj\images\player.vtex || goto :failed
png2vircon assets\images\gameover.png -o obj\images\gameover.vtex || goto :failed
png2vircon assets\images\saw_a.png -o obj\images\saw_a.vtex || goto :failed
png2vircon assets\images\saw_b.png -o obj\images\saw_b.vtex || goto :failed
png2vircon assets\images\treasure_banner.png -o obj\images\treasure_banner.vtex || goto :failed
png2vircon assets\images\border_left.png -o obj\images\border_left.vtex || goto :failed
png2vircon assets\images\border_right.png -o obj\images\border_right.vtex || goto :failed
png2vircon assets\images\bomb0.png -o obj\images\bomb0.vtex || goto :failed
png2vircon assets\images\bomb1.png -o obj\images\bomb1.vtex || goto :failed
png2vircon assets\images\bomb2.png -o obj\images\bomb2.vtex || goto :failed
png2vircon assets\images\explosion.png -o obj\images\explosion.vtex || goto :failed
png2vircon assets\images\spear.png -o obj\images\spear.vtex || goto :failed
png2vircon assets\images\rotate.png -o obj\images\rotate.vtex || goto :failed
png2vircon assets\images\hole.png -o obj\images\hole.vtex || goto :failed
png2vircon assets\images\target.png -o obj\images\target.vtex || goto :failed
png2vircon assets\images\ball.png -o obj\images\ball.vtex || goto :failed
png2vircon assets\images\danger.png -o obj\images\danger.vtex || goto :failed
png2vircon assets\images\parchment.png -o obj\images\parchment.vtex || goto :failed
png2vircon assets\images\wheel_frame.png -o obj\images\wheel_frame.vtex || goto :failed
png2vircon assets\images\wheel_inner0.png -o obj\images\wheel_inner0.vtex || goto :failed
png2vircon assets\images\wheel_inner1.png -o obj\images\wheel_inner1.vtex || goto :failed
png2vircon assets\images\wheel_inner2.png -o obj\images\wheel_inner2.vtex || goto :failed
png2vircon assets\images\ycgb.png -o obj\images\ycgb.vtex || goto :failed
png2vircon assets\fonts\font-Bitmore-Medieval-Bold-table-8-11.png -o obj\fonts\font-Bitmore-Medieval-Bold.vtex || goto :failed
png2vircon assets\fonts\Roobert-9-Mono-Condensed-table-8-14.png -o obj\fonts\Roobert-9-Mono-Condensed.vtex || goto :failed
png2vircon assets\fonts\greek-ascii-table-10-12.png -o obj\fonts\greek-ascii.vtex || goto :failed

echo.
echo Convert the WAV sounds
echo --------------------------
wav2vircon assets\sounds\8bitDungeonLevel.wav -o obj\sounds\8bitDungeonLevel.vsnd || goto :failed
wav2vircon assets\sounds\8bitDungeonBoss.wav -o obj\sounds\8bitDungeonBoss.vsnd || goto :failed
wav2vircon assets\sounds\explosion02.wav -o obj\sounds\explosion02.vsnd || goto :failed
wav2vircon assets\sounds\open01.wav -o obj\sounds\open01.vsnd || goto :failed
wav2vircon assets\sounds\jinglelose01.wav -o obj\sounds\jinglelose01.vsnd || goto :failed
wav2vircon assets\sounds\jinglewin01.wav -o obj\sounds\jinglewin01.vsnd || goto :failed
wav2vircon assets\sounds\jump00.wav -o obj\sounds\jump00.vsnd || goto :failed
wav2vircon assets\sounds\jump03.wav -o obj\sounds\jump03.vsnd || goto :failed
wav2vircon assets\sounds\jump01.wav -o obj\sounds\jump01.vsnd || goto :failed
wav2vircon assets\sounds\jump03mod.wav -o obj\sounds\jump03mod.vsnd || goto :failed
wav2vircon assets\sounds\menunavigate00.wav -o obj\sounds\menunavigate00.vsnd || goto :failed
wav2vircon assets\sounds\menunavigate02.wav -o obj\sounds\menunavigate02.vsnd || goto :failed
wav2vircon assets\sounds\herodeath00.wav -o obj\sounds\herodeath00.vsnd || goto :failed
wav2vircon assets\sounds\pickup03.wav -o obj\sounds\pickup03.vsnd || goto :failed
wav2vircon assets\sounds\pickup02.wav -o obj\sounds\pickup02.vsnd || goto :failed
wav2vircon assets\sounds\explosion03.wav -o obj\sounds\explosion03.vsnd || goto :failed
wav2vircon assets\sounds\password.wav -o obj\sounds\password.vsnd || goto :failed
wav2vircon assets\sounds\hit02.wav -o obj\sounds\hit02.vsnd || goto :failed
wav2vircon assets\sounds\fuse.wav -o obj\sounds\fuse.vsnd || goto :failed
wav2vircon assets\sounds\buzzsaw.wav -o obj\sounds\buzzsaw.vsnd || goto :failed
wav2vircon assets\sounds\walkdownstairs.wav -o obj\sounds\walkdownstairs.vsnd || goto :failed
wav2vircon assets\sounds\collectpoint02.wav -o obj\sounds\collectpoint02.vsnd || goto :failed
wav2vircon assets\sounds\menunavigate03.wav -o obj\sounds\menunavigate03.vsnd || goto :failed
wav2vircon assets\sounds\bell.wav -o obj\sounds\bell.vsnd || goto :failed
wav2vircon assets\sounds\no.wav -o obj\sounds\no.vsnd || goto :failed
wav2vircon assets\sounds\footstep1.wav -o obj\sounds\footstep1.vsnd || goto :failed
wav2vircon assets\sounds\footstep2.wav -o obj\sounds\footstep2.vsnd || goto :failed
wav2vircon assets\sounds\footstep3.wav -o obj\sounds\footstep3.vsnd || goto :failed
wav2vircon assets\sounds\footstep4.wav -o obj\sounds\footstep4.vsnd || goto :failed

echo.
echo Pack the ROM
echo --------------------------
packrom youcannotgoback.xml -o bin\youcannotgoback_playdate.v32 || goto :failed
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
