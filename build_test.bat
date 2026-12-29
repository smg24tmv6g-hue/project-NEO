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
echo ==== Mahony host tests ====
%GCC% -std=c11 -Wall -Wextra ^
      -I Component\Algorithm\Mahony ^
      -o TEST\mahony_test.exe TEST\test_mahony.c Component\Algorithm\Mahony\mahony.c -lm
if errorlevel 1 ( echo MAHONY BUILD FAILED & set FAILED=1) else ( TEST\mahony_test.exe & if errorlevel 1 ( echo MAHONY TESTS FAILED & set FAILED=1) )

echo.
echo ==== GM6020 host tests ====
%GCC% -std=c11 -Wall -Wextra ^
      -I Component\MOTOR\Divers\GM6020 ^
      -o TEST\gm6020_test.exe TEST\test_gm6020.c Component\MOTOR\Divers\GM6020\register_gm6020.c -lm
if errorlevel 1 ( echo GM6020 BUILD FAILED & set FAILED=1) else ( TEST\gm6020_test.exe & if errorlevel 1 ( echo GM6020 TESTS FAILED & set FAILED=1) )

echo.
echo ==== Motor host tests ====
%GCC% -std=c11 -Wall -Wextra ^
      -I Component\MOTOR\Motor ^
      -I Component\MOTOR\Divers\GM6020 ^
      -o TEST\motor_test.exe TEST\test_motor.c Component\MOTOR\Motor\motor.c Component\MOTOR\Divers\GM6020\motor_gm6020.c Component\MOTOR\Divers\GM6020\register_gm6020.c -lm
if errorlevel 1 ( echo MOTOR BUILD FAILED & set FAILED=1) else ( TEST\motor_test.exe & if errorlevel 1 ( echo MOTOR TESTS FAILED & set FAILED=1) )

echo.
echo ==== Remote (DBUS) host tests ====
%GCC% -std=c11 -Wall -Wextra ^
      -I Component\REMOTE ^
      -o TEST\remote_test.exe TEST\test_remote.c Component\REMOTE\remote.c -lm
if errorlevel 1 ( echo REMOTE BUILD FAILED & set FAILED=1) else ( TEST\remote_test.exe & if errorlevel 1 ( echo REMOTE TESTS FAILED & set FAILED=1) )

echo.
echo ==== WS2812 encode host tests ====
%GCC% -std=c11 -Wall -Wextra ^
      -I Component\ENCODE_WS2812 ^
      -o TEST\ws2812_test.exe TEST\test_ws2812.c Component\ENCODE_WS2812\ws2812_encode.c -lm
if errorlevel 1 ( echo WS2812 BUILD FAILED & set FAILED=1) else ( TEST\ws2812_test.exe & if errorlevel 1 ( echo WS2812 TESTS FAILED & set FAILED=1) )

echo.
echo ==== App safety host tests ====
%GCC% -std=c11 -Wall -Wextra ^
      -I Application\app_safety ^
      -o TEST\app_safety_test.exe TEST\test_app_safety.c Application\app_safety\app_safety.c -lm
if errorlevel 1 ( echo APP_SAFETY BUILD FAILED & set FAILED=1) else ( TEST\app_safety_test.exe & if errorlevel 1 ( echo APP_SAFETY TESTS FAILED & set FAILED=1) )

echo.
echo ==== App cmd (remote to app_cmd) host tests ====
%GCC% -std=c11 -Wall -Wextra ^
      -I Application\app_cmd ^
      -I Application ^
      -I Application\app_safety ^
      -I Component\REMOTE ^
      -o TEST\app_cmd_test.exe TEST\test_app_cmd.c Application\app_cmd\app_cmd.c Component\REMOTE\remote.c -lm
if errorlevel 1 ( echo APP_CMD BUILD FAILED & set FAILED=1) else ( TEST\app_cmd_test.exe & if errorlevel 1 ( echo APP_CMD TESTS FAILED & set FAILED=1) )

echo.
if "%FAILED%"=="1" ( echo ==== SOME TESTS FAILED ==== & exit /b 1 )
echo ==== ALL HOST TESTS PASSED ====
exit /b 0

