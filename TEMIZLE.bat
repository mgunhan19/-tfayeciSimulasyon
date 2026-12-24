@echo off
setlocal
cd /d "%~dp0"
title Temizlik
if not exist "Simulasyon_game.uproject" ( echo Proje klasoru bulunamadi. & pause & exit /b 1 )
:kontrol
tasklist /FI "IMAGENAME eq UnrealEditor.exe" 2>nul | find /I "UnrealEditor.exe" >nul && ( echo Unreal acik. Once Unreal'i kapat, sonra bir tusa bas. & pause & goto kontrol )
echo Silinen dosyalar Geri Donusum Kutusu'na gitmez. Fab paketleri gerekirse yeniden indirilir.
echo.
echo === 1/2: Hicbir harita ve kodun kullanmadigi paket dosyalari (yaklasik 7,4 GB) ===
echo Liste: Tools\temizlik\silinecekler.txt
choice /C EH /M "Silinsin mi"
if errorlevel 2 goto video
powershell -NoProfile -ExecutionPolicy Bypass -File "Tools\temizlik\sil.ps1"
:video
echo.
echo === 2/2: YouTube_Export klasorundeki ham kayit ve kisa klipler (yaklasik 110 MB) ===
echo Bitmis 3 video silinmez.
choice /C EH /M "Silinsin mi"
if errorlevel 2 goto son
del /q "YouTube_Export\raw_audio.wav" "YouTube_Export\raw_full_walkthrough.mp4" "YouTube_Export\_pipe_encode.cmd" 2>nul
rd /s /q "YouTube_Export\Showcase_Clips" 2>nul
:son
del /q "Saved\baglar*.json" "Saved\h_*.json" "Saved\apartman.json" "Saved\dosyalar.csv" "Saved\boyut.txt" 2>nul
echo.
echo Temizlik bitti. Simdi oyun derlenip acilacak.
pause
call "%~dp0DERLE_VE_AC.bat"
