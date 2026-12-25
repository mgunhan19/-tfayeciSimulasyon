@echo off
setlocal
cd /d "%~dp0"
set "PROJE=%~dp0Simulasyon_game.uproject"
set "BUILD=C:\Program Files\Epic Games\UE_5.8\Engine\Build\BatchFiles\Build.bat"
set "KAYIT=%~dp0Saved\Logs\paket_kod_kontrol.log"

tasklist /FI "IMAGENAME eq UnrealEditor.exe" | find /I "UnrealEditor.exe" >nul
if not errorlevel 1 (
  echo Unreal Editor acik. Once Unreal'i kapat, sonra bu dosyayi tekrar calistir.
  pause
  exit /b 1
)

echo Oyunun .exe kodu deneniyor. Paket olusturulmaz, yalnizca kod kontrol edilir...
call "%BUILD%" Simulasyon_game Win64 Development -Project="%PROJE%" -WaitMutex > "%KAYIT%" 2>&1
if errorlevel 1 (
  echo.
  echo KOD KONTROLU BASARISIZ. Hatalar:
  findstr /I /C:"error" "%KAYIT%"
) else (
  echo KOD KONTROLU TAMAM.
)

echo.
echo Editor derleniyor...
call "%~dp0DERLE_VE_AC.bat"
