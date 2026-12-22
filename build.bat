@echo off
chcp 65001 >nul
setlocal EnableDelayedExpansion
REM 班级考勤管理系统 - Windows 一键构建脚本
REM 无参数：构建控制台版（原行为不变）
REM gui：构建 GUI 版；run-gui：构建并运行 GUI 版；clean：清理全部产物

set "MODE=%~1"
set "C_MODULES=utils.c student.c attendance.c stats.c storage.c auth.c ui.c signin.c main.c"

if /i "%MODE%"=="gui" goto GUI
if /i "%MODE%"=="run-gui" goto RUNGUI
if /i "%MODE%"=="clean" goto CLEAN

echo [BUILD] console: attendance_system.exe
gcc -std=c99 -Wall -Wextra -Wno-unused-parameter -o attendance_system.exe %C_MODULES%
if errorlevel 1 goto FAIL
echo [OK] attendance_system.exe
goto END

:GUI
echo [BUILD] GUI: attendance_gui.exe
set "GUI_OBJS="
for %%F in (%C_MODULES%) do (
  gcc -std=c99 -Wall -Wextra -Wno-unused-parameter -Wno-unused-function -DGUI_BUILD -c %%F -o %%~nF.gui.o
  if errorlevel 1 goto FAIL
  set "GUI_OBJS=!GUI_OBJS! %%~nF.gui.o"
)
g++ -std=c++11 -Wall -Wextra -Ilib/easyx/include -Wno-unknown-pragmas -Wno-unused-function -c gui_app.cpp -o gui_app.gui.o
if errorlevel 1 goto FAIL
g++ -std=c++11 -Wall -Wextra -Ilib/easyx/include -Wno-unknown-pragmas -Wno-unused-function -c gui_page.cpp -o gui_page.gui.o
if errorlevel 1 goto FAIL
g++ -std=c++11 -Wall -Wextra -Ilib/easyx/include -Wno-unknown-pragmas -Wno-unused-function -c gui_widget.cpp -o gui_widget.gui.o
if errorlevel 1 goto FAIL
g++ -mwindows -o attendance_gui.exe !GUI_OBJS! gui_app.gui.o gui_page.gui.o gui_widget.gui.o -Llib/easyx/lib64 -leasyx -lgdi32 -lole32 -lcomdlg32
if errorlevel 1 goto FAIL
echo [OK] attendance_gui.exe
goto END

:RUNGUI
call "%~f0" gui
if errorlevel 1 goto END
attendance_gui.exe
goto END

:CLEAN
del /q utils.o student.o attendance.o stats.o storage.o auth.o ui.o signin.o main.o 2>nul
del /q utils.gui.o student.gui.o attendance.gui.o stats.gui.o storage.gui.o auth.gui.o ui.gui.o signin.gui.o main.gui.o 2>nul
del /q gui_app.gui.o gui_page.gui.o gui_widget.gui.o 2>nul
del /q attendance_system.exe attendance_gui.exe 2>nul
echo [OK] cleaned
goto END

:FAIL
echo [FAIL] build failed, check error messages above.
endlocal
exit /b 1

:END
endlocal
if "%~1"=="" pause
