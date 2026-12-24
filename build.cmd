@echo off
rem One-click build wrapper: runs build.ps1 with execution policy bypassed.
rem Usage: build.cmd            (or double-click in Explorer)
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0build.ps1" %*
exit /b %ERRORLEVEL%
