@echo off
setlocal
cd /d "%~dp0"
call "%~dp0msvc-env.cmd"
if errorlevel 1 exit /b 1
if not exist build mkdir build
cl /nologo /EHsc /std:c++20 /W4 /Iproject tests\main.cpp tests\landing_tests.cpp tests\command_tests.cpp project\utilities\proto\proto.cpp /Fobuild\ /Febuild\checks.exe
if errorlevel 1 exit /b 1
build\checks.exe
exit /b %errorlevel%
