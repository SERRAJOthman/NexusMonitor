@echo off
echo [1/5] Compiling Icon Generator...
gcc src/make_icon.c -o make_icon.exe
if %errorlevel% neq 0 exit /b %errorlevel%

echo [2/5] Generating Icon...
make_icon.exe
if %errorlevel% neq 0 exit /b %errorlevel%

echo [3/5] Compiling Resources...
windres src/resource.rc -o resource.o
if %errorlevel% neq 0 exit /b %errorlevel%

echo [4/5] Compiling GUI Application (with Icon)...
gcc src/app.c resource.o -o app.exe -mwindows -lgdi32
if %errorlevel% neq 0 exit /b %errorlevel%

echo [5/5] Packaging Installer...
gcc src/bin2c.c -o bin2c.exe
bin2c.exe app.exe src/app_binary.h
gcc src/installer.c resource.o -o installer.exe -mwindows -lgdi32 -lole32 -lshell32
if %errorlevel% neq 0 exit /b %errorlevel%

echo.
echo ========================================
echo        BUILD SUCCESSFUL
echo ========================================
echo Run installer.exe
