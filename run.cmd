@echo off
rem Convenience wrapper for Windows: use the local .tools toolchain if it
rem exists, otherwise fall back to tools already on PATH.
setlocal
set "LOCAL_BIN=%~dp0.tools\msys\mingw64\bin"
if exist "%LOCAL_BIN%\make.exe" (
    set "PATH=%LOCAL_BIN%;%PATH%"
    make.exe run
) else (
    make run
)
exit /b %ERRORLEVEL%
