@echo off
if defined VSCMD_VER exit /b 0
set "BHOP_VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%BHOP_VSWHERE%" (
 echo MSVC not found. Run from an x64 Native Tools Command Prompt.
 exit /b 1
)
set "BHOP_VS_INSTALL="
for /f "usebackq tokens=*" %%i in (`"%BHOP_VSWHERE%" -all -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "BHOP_VS_INSTALL=%%i"
if not defined BHOP_VS_INSTALL (
 echo Install the Visual Studio C++ x64 build tools.
 exit /b 1
)
call "%BHOP_VS_INSTALL%\Common7\Tools\VsDevCmd.bat" -arch=x64 -host_arch=x64
exit /b %errorlevel%
