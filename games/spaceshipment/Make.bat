@echo off
REM mirrors games/waternet/Make.bat (the standard png2vircon/wav2vircon
REM asset-conversion pattern) - see this directory's README.md for what
REM makes this port different from a stock game (embedded level data,
REM planet-texture repacking, .rok background pre-baking, engine-sound
REM synthesis).
if not exist obj mkdir obj
if not exist obj\images mkdir obj\images
if not exist obj\sounds mkdir obj\sounds
if not exist obj\fonts mkdir obj\fonts
if not exist bin mkdir bin

echo.
echo Compile the C code
echo --------------------------
compile main.c -o obj\spaceshipment.asm || goto :failed

echo.
echo Assemble the ASM code
echo --------------------------
assemble obj\spaceshipment.asm -o obj\spaceshipment.vbin || goto :failed

echo.
echo Convert the PNG textures
echo --------------------------
png2vircon assets\images\locked.png -o obj\images\locked.vtex || goto :failed
png2vircon assets\images\locked_selected.png -o obj\images\locked_selected.vtex || goto :failed
png2vircon assets\images\mothership.png -o obj\images\mothership.vtex || goto :failed
png2vircon assets\images\player.png -o obj\images\player.vtex || goto :failed
png2vircon assets\images\speedometer.png -o obj\images\speedometer.vtex || goto :failed
png2vircon assets\images\title.png -o obj\images\title.vtex || goto :failed
png2vircon assets\images\hints\2x_speed_hint.png -o obj\images\2x_speed_hint.vtex || goto :failed
png2vircon assets\images\hints\aim_indicator.png -o obj\images\aim_indicator.vtex || goto :failed
png2vircon assets\images\hints\alert_died.png -o obj\images\alert_died.vtex || goto :failed
png2vircon assets\images\hints\alert_won.png -o obj\images\alert_won.vtex || goto :failed
png2vircon assets\images\hints\hint_restart.png -o obj\images\hint_restart.vtex || goto :failed
png2vircon assets\images\background\star0.png -o obj\images\star0.vtex || goto :failed
png2vircon assets\images\background\star1.png -o obj\images\star1.vtex || goto :failed
png2vircon assets\images\background\star2.png -o obj\images\star2.vtex || goto :failed
png2vircon assets\images\background\star3.png -o obj\images\star3.vtex || goto :failed
png2vircon assets\images\background\flyby_ufo.png -o obj\images\flyby_ufo.vtex || goto :failed
png2vircon assets\images\background\flyby_ufo2.png -o obj\images\flyby_ufo2.vtex || goto :failed
png2vircon assets\images\background\flyby_rocket.png -o obj\images\flyby_rocket.vtex || goto :failed
png2vircon assets\images\background\flyby_rock.png -o obj\images\flyby_rock.vtex || goto :failed
png2vircon assets\images\background\flyby_satellite.png -o obj\images\flyby_satellite.vtex || goto :failed
png2vircon assets\images\background\flyby_package.png -o obj\images\flyby_package.vtex || goto :failed
png2vircon assets\images\hints\aim_mode.png -o obj\images\aim_mode.vtex || goto :failed
png2vircon assets\images\planets\planet_180.png -o obj\images\planet_180.vtex || goto :failed
png2vircon assets\images\planets\planet_300.png -o obj\images\planet_300.vtex || goto :failed
png2vircon assets\images\planets\planet_400.png -o obj\images\planet_400.vtex || goto :failed
png2vircon assets\images\planets\planet_600.png -o obj\images\planet_600.vtex || goto :failed
png2vircon assets\images\planets\planet_900.png -o obj\images\planet_900.vtex || goto :failed
png2vircon assets\images\planets\planet_1200.png -o obj\images\planet_1200.vtex || goto :failed
png2vircon assets\images\planets\planet_1800.png -o obj\images\planet_1800.vtex || goto :failed
png2vircon assets\images\planets\planet_4800.png -o obj\images\planet_4800.vtex || goto :failed
png2vircon assets\images\levelbg\png_24.png -o obj\images\levelbg_png_24.vtex || goto :failed
png2vircon assets\images\levelbg\png_25.png -o obj\images\levelbg_png_25.vtex || goto :failed
png2vircon assets\images\levelbg\png_31.png -o obj\images\levelbg_png_31.vtex || goto :failed
png2vircon assets\images\levelbg\png_48.png -o obj\images\levelbg_png_48.vtex || goto :failed
png2vircon assets\images\levelbg\rok_10.png -o obj\images\levelbg_rok_10.vtex || goto :failed
png2vircon assets\images\levelbg\rok_12.png -o obj\images\levelbg_rok_12.vtex || goto :failed
png2vircon assets\images\levelbg\rok_13.png -o obj\images\levelbg_rok_13.vtex || goto :failed
png2vircon assets\images\levelbg\rok_16.png -o obj\images\levelbg_rok_16.vtex || goto :failed
png2vircon assets\images\levelbg\rok_19.png -o obj\images\levelbg_rok_19.vtex || goto :failed
png2vircon assets\images\levelbg\rok_20.png -o obj\images\levelbg_rok_20.vtex || goto :failed
png2vircon assets\images\levelbg\rok_26.png -o obj\images\levelbg_rok_26.vtex || goto :failed
png2vircon assets\images\levelbg\rok_28.png -o obj\images\levelbg_rok_28.vtex || goto :failed
png2vircon assets\images\levelbg\rok_30.png -o obj\images\levelbg_rok_30.vtex || goto :failed
png2vircon assets\images\levelbg\rok_32.png -o obj\images\levelbg_rok_32.vtex || goto :failed
png2vircon assets\images\levelbg\rok_33.png -o obj\images\levelbg_rok_33.vtex || goto :failed
png2vircon assets\images\levelbg\rok_35.png -o obj\images\levelbg_rok_35.vtex || goto :failed
png2vircon assets\images\levelbg\rok_41.png -o obj\images\levelbg_rok_41.vtex || goto :failed
png2vircon assets\images\levelbg\rok_42.png -o obj\images\levelbg_rok_42.vtex || goto :failed
png2vircon assets\images\levelbg\rok_43.png -o obj\images\levelbg_rok_43.vtex || goto :failed
png2vircon assets\images\levelbg\rok_44.png -o obj\images\levelbg_rok_44.vtex || goto :failed
png2vircon assets\images\levelbg\rok_45.png -o obj\images\levelbg_rok_45.vtex || goto :failed
png2vircon assets\images\levelbg\rok_46.png -o obj\images\levelbg_rok_46.vtex || goto :failed
png2vircon assets\images\levelbg\rok_49.png -o obj\images\levelbg_rok_49.vtex || goto :failed
png2vircon assets\fonts\full-circle.png -o obj\fonts\full-circle.vtex || goto :failed
png2vircon assets\fonts\full-circle-2x.png -o obj\fonts\full-circle-2x.vtex || goto :failed

echo.
echo Convert the WAV sounds
echo --------------------------
wav2vircon assets\sounds\ui_click.wav -o obj\sounds\ui_click.vsnd || goto :failed
wav2vircon assets\sounds\launch.wav -o obj\sounds\launch.vsnd || goto :failed
wav2vircon assets\sounds\level_complete.wav -o obj\sounds\level_complete.vsnd || goto :failed
wav2vircon assets\sounds\explode.wav -o obj\sounds\explode.vsnd || goto :failed
wav2vircon assets\sounds\rocket.wav -o obj\sounds\rocket.vsnd || goto :failed
wav2vircon assets\sounds\blip.wav -o obj\sounds\blip.vsnd || goto :failed

echo.
echo Pack the ROM
echo --------------------------
packrom spaceshipment.xml -o bin\spaceshipment_playdate.v32 || goto :failed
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
