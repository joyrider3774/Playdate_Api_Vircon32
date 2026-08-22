@echo off
REM mirrors games/kaesugaesu/Make.bat/games/stellarator/Make.bat - see this
REM directory's README.md for what makes this port different from a stock
REM game.
if not exist obj mkdir obj
if not exist obj\images mkdir obj\images
if not exist obj\fonts mkdir obj\fonts
if not exist obj\sounds mkdir obj\sounds
if not exist bin mkdir bin

echo.
echo Compile the C code
echo --------------------------
compile main.c -o obj/playing-with-blocks.asm || goto :failed

echo.
echo Assemble the ASM code
echo --------------------------
assemble obj/playing-with-blocks.asm -o obj/playing-with-blocks.vbin || goto :failed

echo.
echo Convert the PNG textures
echo --------------------------
png2vircon assets/images/title.png -o obj/images/title.vtex || goto :failed
png2vircon assets/images/background.png -o obj/images/background.vtex || goto :failed
png2vircon assets/images/column.png -o obj/images/column.vtex || goto :failed
png2vircon assets/images/blocks/chessboard.png -o obj/images/blocks_chessboard.vtex || goto :failed
png2vircon assets/images/blocks/eye.png -o obj/images/blocks_eye.vtex || goto :failed
png2vircon assets/images/blocks/box.png -o obj/images/blocks_box.vtex || goto :failed
png2vircon assets/images/blocks/target-closed.png -o obj/images/blocks_target-closed.vtex || goto :failed
png2vircon assets/images/blocks/target-open.png -o obj/images/blocks_target-open.vtex || goto :failed
png2vircon assets/images/blocks/tracks.png -o obj/images/blocks_tracks.vtex || goto :failed
png2vircon assets/images/blocks/tracks-reversed.png -o obj/images/blocks_tracks-reversed.vtex || goto :failed
png2vircon assets/images/game-over/1.png -o obj/images/game-over_1.vtex || goto :failed
png2vircon assets/images/game-over/2.png -o obj/images/game-over_2.vtex || goto :failed
png2vircon assets/images/game-over/3.png -o obj/images/game-over_3.vtex || goto :failed
png2vircon assets/images/game-over/4.png -o obj/images/game-over_4.vtex || goto :failed
png2vircon assets/fonts/PublicPixel-8pt-table-8-8.png -o obj/fonts/PublicPixel-8pt.vtex || goto :failed
png2vircon assets/fonts/PublicPixel-9pt-table-9-9.png -o obj/fonts/PublicPixel-9pt.vtex || goto :failed
png2vircon assets/fonts/PublicPixel-10pt-table-10-10.png -o obj/fonts/PublicPixel-10pt.vtex || goto :failed
png2vircon assets/fonts/PublicPixel-11pt-table-11-11.png -o obj/fonts/PublicPixel-11pt.vtex || goto :failed
png2vircon assets/fonts/PublicPixel-12pt-table-12-12.png -o obj/fonts/PublicPixel-12pt.vtex || goto :failed
png2vircon assets/fonts/PublicPixel-14pt-table-14-14.png -o obj/fonts/PublicPixel-14pt.vtex || goto :failed
png2vircon assets/fonts/PublicPixel-16pt-table-16-16.png -o obj/fonts/PublicPixel-16pt.vtex || goto :failed
png2vircon assets/fonts/PublicPixel-18pt-table-18-18.png -o obj/fonts/PublicPixel-18pt.vtex || goto :failed

echo.
echo Convert the WAV sounds
echo --------------------------
wav2vircon assets/sounds/8-bit_kick14.wav -o obj/sounds/8-bit_kick14.vsnd || goto :failed
wav2vircon assets/sounds/8-bit_perc.wav -o obj/sounds/8-bit_perc.vsnd || goto :failed
wav2vircon assets/sounds/8-bit_whoop.wav -o obj/sounds/8-bit_whoop.vsnd || goto :failed
wav2vircon assets/sounds/its-raining-pixels.wav -o obj/sounds/its-raining-pixels.vsnd || goto :failed

echo.
echo Pack the ROM
echo --------------------------
packrom playing-with-blocks.xml -o bin/playing-with-blocks_playdate.v32 || goto :failed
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
