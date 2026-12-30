@echo off
setlocal
cd /d "%~dp0"
where py.exe >nul 2>nul
if errorlevel 1 goto python
py -3 run_web.py
goto done
:python
python run_web.py
:done
if errorlevel 1 pause
