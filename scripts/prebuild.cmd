@echo off
python "%~dp0prebuild.py" "%~1"
exit /b %errorlevel%
