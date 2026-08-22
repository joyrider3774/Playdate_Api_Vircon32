@echo off
REM mirrors games/rubido/Make.bat/games/bunnymark/Make.bat.
if not exist obj mkdir obj
if not exist obj\graphics mkdir obj\graphics
if not exist obj\sounds mkdir obj\sounds
if not exist obj\music mkdir obj\music
if not exist bin mkdir bin

echo.
echo Compile the C code
echo --------------------------
compile main.c -o obj/playpong.asm || goto :failed

echo.
echo Assemble the ASM code
echo --------------------------
assemble obj/playpong.asm -o obj/playpong.vbin || goto :failed

echo.
echo Convert the PNG textures
echo --------------------------
png2vircon assets/graphics/ngine.png -o obj/graphics/ngine.vtex || goto :failed
png2vircon assets/graphics/nightfoxandco.png -o obj/graphics/nightfoxandco.vtex || goto :failed
png2vircon assets/graphics/title_bg.png -o obj/graphics/title_bg.vtex || goto :failed
png2vircon assets/graphics/title_players.png -o obj/graphics/title_players.vtex || goto :failed
png2vircon assets/graphics/title_points.png -o obj/graphics/title_points.vtex || goto :failed
png2vircon assets/graphics/title_credits.png -o obj/graphics/title_credits.vtex || goto :failed
png2vircon assets/graphics/background.png -o obj/graphics/background.vtex || goto :failed
png2vircon assets/graphics/msg_left_wins.png -o obj/graphics/msg_left_wins.vtex || goto :failed
png2vircon assets/graphics/msg_right_wins.png -o obj/graphics/msg_right_wins.vtex || goto :failed
png2vircon assets/graphics/cursor.png -o obj/graphics/cursor.vtex || goto :failed
png2vircon assets/graphics/paddle.png -o obj/graphics/paddle.vtex || goto :failed
png2vircon assets/graphics/ball.png -o obj/graphics/ball.vtex || goto :failed
png2vircon assets/graphics/n0.png -o obj/graphics/n0.vtex || goto :failed
png2vircon assets/graphics/n1.png -o obj/graphics/n1.vtex || goto :failed
png2vircon assets/graphics/n2.png -o obj/graphics/n2.vtex || goto :failed
png2vircon assets/graphics/n3.png -o obj/graphics/n3.vtex || goto :failed
png2vircon assets/graphics/n4.png -o obj/graphics/n4.vtex || goto :failed
png2vircon assets/graphics/n5.png -o obj/graphics/n5.vtex || goto :failed
png2vircon assets/graphics/n6.png -o obj/graphics/n6.vtex || goto :failed
png2vircon assets/graphics/n7.png -o obj/graphics/n7.vtex || goto :failed
png2vircon assets/graphics/n8.png -o obj/graphics/n8.vtex || goto :failed
png2vircon assets/graphics/n9.png -o obj/graphics/n9.vtex || goto :failed

echo.
echo Convert the WAV sounds
echo --------------------------
wav2vircon assets/sounds/ngine_voice.wav -o obj/sounds/ngine_voice.vsnd || goto :failed
wav2vircon assets/sounds/menu_select.wav -o obj/sounds/menu_select.vsnd || goto :failed
wav2vircon assets/sounds/menu_ok.wav -o obj/sounds/menu_ok.vsnd || goto :failed
wav2vircon assets/sounds/play_pong_voice.wav -o obj/sounds/play_pong_voice.vsnd || goto :failed
wav2vircon assets/sounds/paddle_hit.wav -o obj/sounds/paddle_hit.vsnd || goto :failed
wav2vircon assets/sounds/ball_hit.wav -o obj/sounds/ball_hit.vsnd || goto :failed
wav2vircon assets/sounds/game_point.wav -o obj/sounds/game_point.vsnd || goto :failed
wav2vircon assets/sounds/player_left_wins.wav -o obj/sounds/player_left_wins.vsnd || goto :failed
wav2vircon assets/sounds/player_right_wins.wav -o obj/sounds/player_right_wins.vsnd || goto :failed
wav2vircon assets/music/menu.wav -o obj/music/menu.vsnd || goto :failed
wav2vircon assets/music/game.wav -o obj/music/game.vsnd || goto :failed

echo.
echo Pack the ROM
echo --------------------------
packrom playpong.xml -o bin/playpong_playdate.v32 || goto :failed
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
