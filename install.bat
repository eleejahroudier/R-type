@echo off
setlocal enabledelayedexpansion

rem =======================================
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat"

rem =======================================
rem Default Configuration
set CONFIG=Release
set BUILD_DIR=build
set GENERATOR=
set TARGET=
set INSTALL_PREFIX=
set JOBS=%NUMBER_OF_PROCESSORS%

rem =======================================
:parse_args
if "%~1"=="" goto args_done
if "%~1"=="-c" ( set CONFIG=%~2 & shift & shift & goto parse_args )
if "%~1"=="--config" ( set CONFIG=%~2 & shift & shift & goto parse_args )
if "%~1"=="-B" ( set BUILD_DIR=%~2 & shift & shift & goto parse_args )
if "%~1"=="--build-dir" ( set BUILD_DIR=%~2 & shift & shift & goto parse_args )
if "%~1"=="-g" ( set GENERATOR=%~2 & shift & shift & goto parse_args )
if "%~1"=="--generator" ( set GENERATOR=%~2 & shift & shift & goto parse_args )
if "%~1"=="-t" ( set TARGET=%~2 & shift & shift & goto parse_args )
if "%~1"=="--target" ( set TARGET=%~2 & shift & shift & goto parse_args )
if "%~1"=="-j" ( set JOBS=%~2 & shift & shift & goto parse_args )
if "%~1"=="--jobs" ( set JOBS=%~2 & shift & shift & goto parse_args )
if "%~1"=="--install" ( set INSTALL_PREFIX=%~2 & shift & shift & goto parse_args )
if "%~1"=="-h" goto help
if "%~1"=="--help" goto help
echo [ERROR] Unknown option: %~1
goto help

:args_done

rem =======================================
rem Generator
if not "%GENERATOR%"=="" goto gen_done

where ninja >nul 2>nul
if %ERRORLEVEL%==0 (
    set GENERATOR=Ninja
) else (
    set GENERATOR=Visual Studio 17 2022
)

:gen_done

rem =======================================
echo [INFO] Configure: %CONFIG%
echo + cmake -S . -B "%BUILD_DIR%" -DCMAKE_BUILD_TYPE=%CONFIG% -G "%GENERATOR%" -DCMAKE_POLICY_VERSION_MINIMUM="3.5"
cmake -S . -B "%BUILD_DIR%" -DCMAKE_BUILD_TYPE=%CONFIG% -G "%GENERATOR%" -DCMAKE_POLICY_VERSION_MINIMUM="3.5"
if errorlevel 1 (
    echo [ERROR] CMake configure failed!
    goto end
)

rem =======================================
set BUILD_CMD=cmake --build "%BUILD_DIR%" -j %JOBS%
if not "%TARGET%"=="" set BUILD_CMD=!BUILD_CMD! --target %TARGET%

echo [INFO] Build (jobs=%JOBS%)
echo + %BUILD_CMD%
%BUILD_CMD%
if errorlevel 1 (
    echo [ERROR] Build failed!
    goto end
)

rem =======================================
if not "%INSTALL_PREFIX%"=="" (
    echo [INFO] Install to: %INSTALL_PREFIX%
    echo + cmake --install "%BUILD_DIR%" --prefix "%INSTALL_PREFIX%"
    cmake --install "%BUILD_DIR%" --prefix "%INSTALL_PREFIX%"
    if errorlevel 1 (
        echo [ERROR] Install failed!
        goto end
    )
)

echo [INFO] Done. Build directory: %BUILD_DIR%
goto end

rem =======================================
:help
echo install.bat - configure and build the project
echo.
echo Options:
echo    -c, --config ^<type^>     Build type (Release/Debug/RelWithDebInfo). Default: Release
echo    -B, --build-dir ^<dir^>   Build directory. Default: build
echo    -g, --generator ^<name^>  CMake generator (Ninja or Visual Studio)
echo    -t, --target ^<name^>     Specific target to build
echo    -j, --jobs ^<n^>          Parallel build jobs. Default: %%NUMBER_OF_PROCESSORS%%
echo        --install ^<prefix^>  Also run cmake --install
echo    -h, --help                Show this help
goto end

rem =======================================
:end
echo.
echo [INFO] Press any key to exit...
pause >nul
endlocal
exit /b
