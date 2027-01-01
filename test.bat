@echo off
rem EH3D-NODE-HMI-GUI test launcher: the tests, shown in a live panel; the version is never changed. GPL-3.0-or-later.
rem PRETTY_RUN_BEGIN
if not defined PRETTY_MODE set "PRETTY_MODE=test"
set "PRETTY_PY=python"
where py >nul 2>&1 && set "PRETTY_PY=py -3"
if not defined PRETTY_RUN if exist "%~dp0tools\pretty_run.py" (
    set "PRETTY_RUN=1"
    set "NOPAUSE=1"
    %PRETTY_PY% "%~dp0tools\pretty_run.py" --wrap --mode %PRETTY_MODE% -- cmd /d /c "%~f0" %*
    rem 9009: python is not there; the script then runs by itself and waits before it closes
    if not errorlevel 9009 exit /b
    set "NOPAUSE="
)
rem PRETTY_RUN_END
cd /d "%~dp0"
rem The same steps as .github/workflows/ci.yml: the repository checks, the tests of the tools, the pictures and the languages, and the host tests of the core.
py -3 tools/ci_validate.py
if errorlevel 1 exit /b 1
py -3 -m unittest discover -s tools -p "test_*.py"
if errorlevel 1 exit /b 1
if exist tools\make_locales.py (
    py -3 tools/make_locales.py --check
    if errorlevel 1 exit /b 1
)
py -3 tools/make_architecture.py --check
if errorlevel 1 exit /b 1
py -3 tools/make_structure.py --check --readmes
if errorlevel 1 exit /b 1
py -3 tools/third_party_notices.py --check
if errorlevel 1 exit /b 1
py -3 tools/changelog_pr_check.py --base origin/main
if errorlevel 1 exit /b 1
rem the copies of the server can only be compared with the server beside this repository
if not exist ..\EH3D-SERVER echo NOT CHECKED: the copies of the server, EH3D-SERVER is not beside this repository
if exist ..\EH3D-SERVER (
    py -3 tools/gen_settings_contract.py --check --against-server
    if errorlevel 1 exit /b 1
    py -3 tools/gen_server_errors.py --check --against-server
    if errorlevel 1 exit /b 1
)
cmake -S tests -B build\host
if errorlevel 1 exit /b 1
cmake --build build\host --config Debug
if errorlevel 1 exit /b 1
ctest --test-dir build\host -C Debug --output-on-failure
set "RESULT=%ERRORLEVEL%"
if not defined NOPAUSE pause
exit /b %RESULT%
