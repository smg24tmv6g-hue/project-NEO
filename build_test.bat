@echo off
setlocal
set GCC=D:\MSYS2\ucrt64\bin\gcc.exe
set FAILED=0

echo ==== PID host tests ====
%GCC% -std=c11 -Wall -Wextra ^
      -I Component\Algorithm\PID ^
      -o TEST\pid_test.exe TEST\test_pid.c Component\Algorithm\PID\pid.c -lm
if errorlevel 1 ( echo PID BUILD FAILED & set FAILED=1) else ( TEST\pid_test.exe & if errorlevel 1 ( echo PID TESTS FAILED & set FAILED=1) )

echo.
echo ==== Attitude host tests ====
%GCC% -std=c11 -Wall -Wextra ^
      -I Component\Algorithm\ATTITUDE ^
      -o TEST\attitude_test.exe TEST\test_attitude.c Component\Algorithm\ATTITUDE\attitude.c -lm
if errorlevel 1 ( echo ATTITUDE BUILD FAILED & set FAILED=1) else ( TEST\attitude_test.exe & if errorlevel 1 ( echo ATTITUDE TESTS FAILED & set FAILED=1) )

echo.
echo ==== GM6020 host tests ====
%GCC% -std=c11 -Wall -Wextra ^
      -I Component\GM6020 ^
      -o TEST\gm6020_test.exe TEST\test_gm6020.c Component\GM6020\gm6020.c -lm
if errorlevel 1 ( echo GM6020 BUILD FAILED & set FAILED=1) else ( TEST\gm6020_test.exe & if errorlevel 1 ( echo GM6020 TESTS FAILED & set FAILED=1) )

echo.
echo ==== Remote (DBUS) host tests ====
%GCC% -std=c11 -Wall -Wextra ^
      -I Component\REMOTE ^
      -o TEST\remote_test.exe TEST\test_remote.c Component\REMOTE\remote.c -lm
if errorlevel 1 ( echo REMOTE BUILD FAILED & set FAILED=1) else ( TEST\remote_test.exe & if errorlevel 1 ( echo REMOTE TESTS FAILED & set FAILED=1) )

echo.
echo ==== App control host tests ====
%GCC% -std=c11 -Wall -Wextra ^
      -I Application\app_control ^
      -o TEST\app_control_test.exe TEST\test_app_control.c Application\app_control\app_control.c -lm
if errorlevel 1 ( echo APP_CONTROL BUILD FAILED & set FAILED=1) else ( TEST\app_control_test.exe & if errorlevel 1 ( echo APP_CONTROL TESTS FAILED & set FAILED=1) )

echo.
if "%FAILED%"=="1" ( echo ==== SOME TESTS FAILED ==== & exit /b 1 )
echo ==== ALL HOST TESTS PASSED ====
exit /b 0

