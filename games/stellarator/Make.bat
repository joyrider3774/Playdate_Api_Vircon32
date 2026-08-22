@echo off
REM mirrors games/waternet/Make.bat + games/bullethell/Make.bat - see this
REM directory's README.md for what makes this port different from a stock
REM game (procedural audio baked at build time via tools/gen_sounds.py,
REM registered custom font, no by-value Vec2f/SAnimatedSprite).
if not exist obj mkdir obj
if not exist obj\images mkdir obj\images
if not exist obj\fonts mkdir obj\fonts
if not exist obj\sounds mkdir obj\sounds
if not exist bin mkdir bin

echo.
echo Compile the C code
echo --------------------------
compile main.c -o obj\stellarator.asm || goto :failed

echo.
echo Assemble the ASM code
echo --------------------------
assemble obj\stellarator.asm -o obj\stellarator.vbin || goto :failed

echo.
echo Convert the PNG textures
echo --------------------------
png2vircon assets\images\Arrow.png -o obj\images\Arrow.vtex || goto :failed
png2vircon assets\images\AtomHLa.png -o obj\images\AtomHLa.vtex || goto :failed
png2vircon assets\images\AtomHLb.png -o obj\images\AtomHLb.vtex || goto :failed
png2vircon assets\images\AtomHLc.png -o obj\images\AtomHLc.vtex || goto :failed
png2vircon assets\images\Ball16.png -o obj\images\Ball16.vtex || goto :failed
png2vircon assets\images\Ball2.png -o obj\images\Ball2.vtex || goto :failed
png2vircon assets\images\Ball32.png -o obj\images\Ball32.vtex || goto :failed
png2vircon assets\images\Ball4.png -o obj\images\Ball4.vtex || goto :failed
png2vircon assets\images\Ball64.png -o obj\images\Ball64.vtex || goto :failed
png2vircon assets\images\Ball8.png -o obj\images\Ball8.vtex || goto :failed
png2vircon assets\images\Ball_Selected0.png -o obj\images\Ball_Selected0.vtex || goto :failed
png2vircon assets\images\Ball_Selected1.png -o obj\images\Ball_Selected1.vtex || goto :failed
png2vircon assets\images\Ball_Selected2.png -o obj\images\Ball_Selected2.vtex || goto :failed
png2vircon assets\images\Explosion1.png -o obj\images\Explosion1.vtex || goto :failed
png2vircon assets\images\Explosion2.png -o obj\images\Explosion2.vtex || goto :failed
png2vircon assets\images\Explosion3.png -o obj\images\Explosion3.vtex || goto :failed
png2vircon assets\images\Explosion4.png -o obj\images\Explosion4.vtex || goto :failed
png2vircon assets\images\Explosion5.png -o obj\images\Explosion5.vtex || goto :failed
png2vircon assets\images\MarkerMenu.png -o obj\images\MarkerMenu.vtex || goto :failed
png2vircon assets\images\MenuBG.png -o obj\images\MenuBG.vtex || goto :failed
png2vircon assets\images\MenuFrame.png -o obj\images\MenuFrame.vtex || goto :failed
png2vircon assets\images\RadLogo.png -o obj\images\RadLogo.vtex || goto :failed
png2vircon assets\images\Socket.png -o obj\images\Socket.vtex || goto :failed
png2vircon assets\images\StageBG.png -o obj\images\StageBG.vtex || goto :failed
png2vircon assets\images\StageOveraly_Damage0.png -o obj\images\StageOveraly_Damage0.vtex || goto :failed
png2vircon assets\images\StageOveraly_Damage1.png -o obj\images\StageOveraly_Damage1.vtex || goto :failed
png2vircon assets\images\StageOveraly_Damage2.png -o obj\images\StageOveraly_Damage2.vtex || goto :failed
png2vircon assets\images\StageOveraly_Damage3.png -o obj\images\StageOveraly_Damage3.vtex || goto :failed
png2vircon assets\images\Title.png -o obj\images\Title.vtex || goto :failed
png2vircon assets\fonts\font-full-circle-table-12-15.png -o obj\fonts\font-full-circle.vtex || goto :failed

echo.
echo Convert the WAV sounds
echo --------------------------
wav2vircon assets\sounds\menuselect.wav -o obj\sounds\menuselect.vsnd || goto :failed
wav2vircon assets\sounds\menuclick.wav -o obj\sounds\menuclick.vsnd || goto :failed
wav2vircon assets\sounds\grabempty.wav -o obj\sounds\grabempty.vsnd || goto :failed
wav2vircon assets\sounds\grabfull.wav -o obj\sounds\grabfull.vsnd || goto :failed
wav2vircon assets\sounds\shoot.wav -o obj\sounds\shoot.vsnd || goto :failed
wav2vircon assets\sounds\mergefail.wav -o obj\sounds\mergefail.vsnd || goto :failed
wav2vircon assets\sounds\mergedone.wav -o obj\sounds\mergedone.vsnd || goto :failed
wav2vircon assets\sounds\gameover.wav -o obj\sounds\gameover.vsnd || goto :failed
wav2vircon assets\sounds\countdown3.wav -o obj\sounds\countdown3.vsnd || goto :failed
wav2vircon assets\sounds\countdown2.wav -o obj\sounds\countdown2.vsnd || goto :failed
wav2vircon assets\sounds\countdown1.wav -o obj\sounds\countdown1.vsnd || goto :failed

echo.
echo Pack the ROM
echo --------------------------
packrom stellarator.xml -o bin\stellarator_playdate.v32 || goto :failed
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
