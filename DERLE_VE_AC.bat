@echo off
setlocal
cd /d "%~dp0"
set "PROJE=%~dp0Simulasyon_game.uproject"
set "BUILD=C:\Program Files\Epic Games\UE_5.8\Engine\Build\BatchFiles\Build.bat"
set "KAYIT=%~dp0Saved\Logs\derleme.log"

if not exist "%BUILD%" (
  echo HATA: Unreal Engine 5.8 bulunamadi: "%BUILD%"
  pause
  exit /b 1
)

tasklist /FI "IMAGENAME eq UnrealEditor.exe" | find /I "UnrealEditor.exe" >nul
if not errorlevel 1 (
  echo Unreal Editor acik. Once Unreal'i kapat, sonra bu dosyayi tekrar calistir.
  pause
  exit /b 1
)

echo Derleniyor. Bu birkac dakika surebilir, pencereyi kapatma...
call "%BUILD%" Simulasyon_gameEditor Win64 Development -Project="%PROJE%" -WaitMutex > "%KAYIT%" 2>&1
if errorlevel 1 (
  echo.
  echo DERLEME BASARISIZ. Hatalar:
  findstr /I /C:"error" "%KAYIT%"
  echo.
  echo Tam kayit: "%KAYIT%"
  pause
  exit /b 1
)

echo Derleme basarili. Unreal aciliyor...
start "" "%PROJE%"
exit /b 0
