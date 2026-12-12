@echo off
rem Copies Doom into the router's memory, starts it, and opens the game.
rem (A router restart wipes it, so run this each time you want to play.)
title Play Doom
cd /d "%~dp0to-router"
echo Sending Doom to the router...
tar --format=ustar -cf - doom | ssh router "tar xf - -C /tmp && sh /tmp/doom/start.sh"
if errorlevel 1 (
  echo.
  echo That didn't work. Is this PC connected to the router?
  pause
  exit /b 1
)
echo Starting it up...
timeout /t 12 /nobreak >nul
start "" http://192.168.2.1:8666/
echo.
echo Doom is running! On your phone, go to:
echo.
echo     http://192.168.2.1:8666
echo.
echo It quits by itself after 5 minutes with nobody playing.
timeout /t 60
