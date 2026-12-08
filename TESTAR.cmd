@echo off
cd /d "%~dp0"
python tools\test.py --suite web
set "TEST_RESULT=%ERRORLEVEL%"
echo.
echo Relatorio salvo em test-results. Testes C++ completos: leia docs/TESTES.md
pause
exit /b %TEST_RESULT%
