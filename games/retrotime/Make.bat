@echo off
REM mirrors games/sokoban/Make.bat/games/rubido/Make.bat.
if not exist obj mkdir obj
if not exist obj\graphics mkdir obj\graphics
if not exist obj\fonts mkdir obj\fonts
if not exist obj\sound mkdir obj\sound
if not exist obj\music mkdir obj\music
if not exist bin mkdir bin

echo.
echo Compile the C code
echo --------------------------
compile main.c -o obj/retrotime.asm || goto :failed

echo.
echo Assemble the ASM code
echo --------------------------
assemble obj/retrotime.asm -o obj/retrotime.vbin || goto :failed

echo.
echo Convert the PNG textures
echo --------------------------
png2vircon assets/graphics/main_frame.png -o obj/graphics/main_frame.vtex || goto :failed
png2vircon assets/graphics/main_medal.png -o obj/graphics/main_medal.vtex || goto :failed
png2vircon assets/graphics/fasterdave_background.png -o obj/graphics/fasterdave_background.vtex || goto :failed
png2vircon assets/graphics/fasterdave_floortileset.png -o obj/graphics/fasterdave_floortileset.vtex || goto :failed
png2vircon assets/graphics/fasterdave_ladder.png -o obj/graphics/fasterdave_ladder.vtex || goto :failed
png2vircon assets/graphics/fasterdave_climb.png -o obj/graphics/fasterdave_climb.vtex || goto :failed
png2vircon assets/graphics/fasterdave_run.png -o obj/graphics/fasterdave_run.vtex || goto :failed
png2vircon assets/graphics/fasterdave_idle.png -o obj/graphics/fasterdave_idle.vtex || goto :failed
png2vircon assets/graphics/fasterdave_jump.png -o obj/graphics/fasterdave_jump.vtex || goto :failed
png2vircon assets/graphics/fasterdave_enemy.png -o obj/graphics/fasterdave_enemy.vtex || goto :failed
png2vircon assets/graphics/fasterdave_orbs.png -o obj/graphics/fasterdave_orbs.vtex || goto :failed
png2vircon assets/graphics/fasterdave_key.png -o obj/graphics/fasterdave_key.vtex || goto :failed
png2vircon assets/graphics/blockstacker_background.png -o obj/graphics/blockstacker_background.vtex || goto :failed
png2vircon assets/graphics/breakout_background.png -o obj/graphics/breakout_background.vtex || goto :failed
png2vircon assets/graphics/breakout_paddle.png -o obj/graphics/breakout_paddle.vtex || goto :failed
png2vircon assets/graphics/breakout_ball.png -o obj/graphics/breakout_ball.vtex || goto :failed
png2vircon assets/graphics/breakout_blocks.png -o obj/graphics/breakout_blocks.vtex || goto :failed
png2vircon assets/graphics/frog_background.png -o obj/graphics/frog_background.vtex || goto :failed
png2vircon assets/graphics/frog_player.png -o obj/graphics/frog_player.vtex || goto :failed
png2vircon assets/graphics/frog_watergrass.png -o obj/graphics/frog_watergrass.vtex || goto :failed
png2vircon assets/graphics/frog_carblue.png -o obj/graphics/frog_carblue.vtex || goto :failed
png2vircon assets/graphics/frog_garbagetruck.png -o obj/graphics/frog_garbagetruck.vtex || goto :failed
png2vircon assets/graphics/frog_ambulance.png -o obj/graphics/frog_ambulance.vtex || goto :failed
png2vircon assets/graphics/frog_taxi.png -o obj/graphics/frog_taxi.vtex || goto :failed
png2vircon assets/graphics/frog_police.png -o obj/graphics/frog_police.vtex || goto :failed
png2vircon assets/graphics/frog_waterplant.png -o obj/graphics/frog_waterplant.vtex || goto :failed
png2vircon assets/graphics/frog_apple.png -o obj/graphics/frog_apple.vtex || goto :failed
png2vircon assets/graphics/frog_lemon.png -o obj/graphics/frog_lemon.vtex || goto :failed
png2vircon assets/graphics/frog_cherry.png -o obj/graphics/frog_cherry.vtex || goto :failed
png2vircon assets/graphics/invaders_background.png -o obj/graphics/invaders_background.vtex || goto :failed
png2vircon assets/graphics/invaders_bullet.png -o obj/graphics/invaders_bullet.vtex || goto :failed
png2vircon assets/graphics/invaders_explosion.png -o obj/graphics/invaders_explosion.vtex || goto :failed
png2vircon assets/graphics/invaders_asteroid.png -o obj/graphics/invaders_asteroid.vtex || goto :failed
png2vircon assets/graphics/invaders_enemy1.png -o obj/graphics/invaders_enemy1.vtex || goto :failed
png2vircon assets/graphics/invaders_enemy2.png -o obj/graphics/invaders_enemy2.vtex || goto :failed
png2vircon assets/graphics/invaders_enemy3.png -o obj/graphics/invaders_enemy3.vtex || goto :failed
png2vircon assets/graphics/invaders_player.png -o obj/graphics/invaders_player.vtex || goto :failed
png2vircon assets/graphics/pang_background.png -o obj/graphics/pang_background.vtex || goto :failed
png2vircon assets/graphics/pang_character.png -o obj/graphics/pang_character.vtex || goto :failed
png2vircon assets/graphics/pang_weapon.png -o obj/graphics/pang_weapon.vtex || goto :failed
png2vircon assets/graphics/pang_ball.png -o obj/graphics/pang_ball.vtex || goto :failed
png2vircon "assets/fonts/Roboto-Regular-11-table-12-13.png" -o obj/fonts/Roboto-Regular-11.vtex || goto :failed
png2vircon "assets/fonts/Roboto-Regular-12-table-13-14.png" -o obj/fonts/Roboto-Regular-12.vtex || goto :failed
png2vircon "assets/fonts/Roboto-Regular-13-table-14-15.png" -o obj/fonts/Roboto-Regular-13.vtex || goto :failed
png2vircon "assets/fonts/Roboto-Regular-16-table-19-20.png" -o obj/fonts/Roboto-Regular-16.vtex || goto :failed
png2vircon "assets/fonts/Roboto-Regular-20-table-24-25.png" -o obj/fonts/Roboto-Regular-20.vtex || goto :failed
png2vircon "assets/fonts/Roboto-Regular-23-table-27-28.png" -o obj/fonts/Roboto-Regular-23.vtex || goto :failed
png2vircon "assets/fonts/Roboto-Regular-26-table-31-32.png" -o obj/fonts/Roboto-Regular-26.vtex || goto :failed

echo.
echo Convert the WAV sounds
echo --------------------------
wav2vircon assets/sounds/blockstacker_drop.wav -o obj/sound/blockstacker_drop.vsnd || goto :failed
wav2vircon assets/sounds/blockstacker_lineclear.wav -o obj/sound/blockstacker_lineclear.vsnd || goto :failed
wav2vircon assets/sounds/blockstacker_rotate.wav -o obj/sound/blockstacker_rotate.vsnd || goto :failed
wav2vircon assets/sounds/breakout_bat.wav -o obj/sound/breakout_bat.vsnd || goto :failed
wav2vircon assets/sounds/breakout_brick.wav -o obj/sound/breakout_brick.vsnd || goto :failed
wav2vircon assets/sounds/common_coin.wav -o obj/sound/common_coin.vsnd || goto :failed
wav2vircon assets/sounds/common_die.wav -o obj/sound/common_die.vsnd || goto :failed
wav2vircon assets/sounds/common_one.wav -o obj/sound/common_one.vsnd || goto :failed
wav2vircon assets/sounds/common_oneminute.wav -o obj/sound/common_oneminute.vsnd || goto :failed
wav2vircon assets/sounds/common_readygo.wav -o obj/sound/common_readygo.vsnd || goto :failed
wav2vircon assets/sounds/common_succes.wav -o obj/sound/common_succes.vsnd || goto :failed
wav2vircon assets/sounds/common_three.wav -o obj/sound/common_three.vsnd || goto :failed
wav2vircon assets/sounds/common_timeover.wav -o obj/sound/common_timeover.vsnd || goto :failed
wav2vircon assets/sounds/common_two.wav -o obj/sound/common_two.vsnd || goto :failed
wav2vircon assets/sounds/frog_move.wav -o obj/sound/frog_move.vsnd || goto :failed
wav2vircon assets/sounds/invaders_enemydeath.wav -o obj/sound/invaders_enemydeath.vsnd || goto :failed
wav2vircon assets/sounds/invaders_enemyshoot.wav -o obj/sound/invaders_enemyshoot.vsnd || goto :failed
wav2vircon assets/sounds/invaders_playerdeath.wav -o obj/sound/invaders_playerdeath.vsnd || goto :failed
wav2vircon assets/sounds/invaders_playershoot.wav -o obj/sound/invaders_playershoot.vsnd || goto :failed
wav2vircon assets/sounds/main_back.wav -o obj/sound/main_back.vsnd || goto :failed
wav2vircon assets/sounds/main_confirm.wav -o obj/sound/main_confirm.vsnd || goto :failed
wav2vircon assets/sounds/main_score.wav -o obj/sound/main_score.vsnd || goto :failed
wav2vircon assets/sounds/main_select.wav -o obj/sound/main_select.vsnd || goto :failed
wav2vircon assets/sounds/pang_pop.wav -o obj/sound/pang_pop.vsnd || goto :failed
wav2vircon assets/sounds/pang_shoot.wav -o obj/sound/pang_shoot.vsnd || goto :failed
wav2vircon assets/sounds/ramit_hit.wav -o obj/sound/ramit_hit.vsnd || goto :failed
wav2vircon assets/sounds/ramit_shoot.wav -o obj/sound/ramit_shoot.vsnd || goto :failed
wav2vircon assets/sounds/snakey_food.wav -o obj/sound/snakey_food.vsnd || goto :failed
wav2vircon assets/music/blockstacker_music.wav -o obj/music/blockstacker_music.vsnd || goto :failed
wav2vircon assets/music/breakout_music.wav -o obj/music/breakout_music.vsnd || goto :failed
wav2vircon assets/music/fasterdave_music.wav -o obj/music/fasterdave_music.vsnd || goto :failed
wav2vircon assets/music/frog_music.wav -o obj/music/frog_music.vsnd || goto :failed
wav2vircon assets/music/invaders_music.wav -o obj/music/invaders_music.vsnd || goto :failed
wav2vircon assets/music/main_music.wav -o obj/music/main_music.vsnd || goto :failed
wav2vircon assets/music/pang_music.wav -o obj/music/pang_music.vsnd || goto :failed
wav2vircon assets/music/ramit_music.wav -o obj/music/ramit_music.vsnd || goto :failed
wav2vircon assets/music/snakey_music.wav -o obj/music/snakey_music.vsnd || goto :failed

echo.
echo Pack the ROM
echo --------------------------
packrom retrotime.xml -o bin/retrotime_playdate.v32 || goto :failed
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
