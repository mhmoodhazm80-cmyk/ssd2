@echo off
echo Compiling Genius SSD & Battery Lab v2.0 (Admin Manifest + Win32 C)...
windres assets/genius.rc -O coff -o genius_res.o
gcc -O2 -Wall -march=x86-64 -mtune=generic -municode -DUNICODE -D_UNICODE -D_WIN32_WINNT=0x0601 ^
  core/genius_core.c gui/windows_gui.c genius_res.o ^
  -o GeniusSSDLab-v2-Windows-x64.exe ^
  -lgdi32 -lcomctl32 -lole32 -lrpcrt4 -mwindows
if %errorlevel% neq 0 (
  echo Build failed. Make sure MinGW-w64 gcc & windres are on PATH.
  pause
  exit /b 1
)
echo SUCCESS: GeniusSSDLab-v2-Windows-x64.exe
pause
