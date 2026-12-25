@echo off
rem Sets up the Sleepy app for this PC and starts it. Run it again after an update.
cd /d "%~dp0"
set PY=python
where py >nul 2>nul && set PY=py -3
%PY% -c "import sys; sys.exit(sys.version_info < (3, 10))" 2>nul
if errorlevel 1 (
  echo Python 3.10 or newer is needed: https://www.python.org/downloads/
  echo Tick "Add python.exe to PATH" when you install it, then run this again.
  pause
  exit /b 1
)
if not exist .venv\Scripts\pythonw.exe %PY% -m venv .venv
echo Getting the libraries, this takes a minute the first time...
.venv\Scripts\python -m pip install --disable-pip-version-check -q --upgrade -r requirements.txt
if errorlevel 1 (
  echo Something went wrong. Is this PC online?
  pause
  exit /b 1
)
.venv\Scripts\python -c "import sleepy_pc; sleepy_pc.autostart(True)"
start "" .venv\Scripts\pythonw.exe sleepy_pc.py
echo Done. Sleepy is in the tray, next to the clock. It asks for the PIN the first time, and starts with Windows from now on.
timeout /t 6 >nul
