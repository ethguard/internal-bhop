@echo off
setlocal
cd /d "%~dp0"
call "%~dp0msvc-env.cmd"
if errorlevel 1 exit /b 1
if not exist build mkdir build
cl /nologo /c /O2 /MD /W4 /EHsc /std:c++20 /DNOMINMAX /DWIN32_LEAN_AND_MEAN /Iproject project\dllmain.cpp /Fobuild\project_dllmain.obj
if errorlevel 1 exit /b 1
cl /nologo /c /O2 /MD /W4 /EHsc /std:c++20 /DNOMINMAX /DWIN32_LEAN_AND_MEAN /Iproject project\bhop\runtime.cpp /Fobuild\project_bhop_runtime.obj
if errorlevel 1 exit /b 1
cl /nologo /c /O2 /MD /W4 /EHsc /std:c++20 /DNOMINMAX /DWIN32_LEAN_AND_MEAN /Iproject project\bhop\command.cpp /Fobuild\project_bhop_command.obj
if errorlevel 1 exit /b 1
cl /nologo /c /O2 /MD /W4 /EHsc /std:c++20 /DNOMINMAX /DWIN32_LEAN_AND_MEAN /Iproject project\platform\log.cpp /Fobuild\project_platform_log.obj
if errorlevel 1 exit /b 1
cl /nologo /c /O2 /MD /W4 /EHsc /std:c++20 /DNOMINMAX /DWIN32_LEAN_AND_MEAN /Iproject project\game\access.cpp /Fobuild\project_game_access.obj
if errorlevel 1 exit /b 1
cl /nologo /c /O2 /MD /W4 /EHsc /std:c++20 /DNOMINMAX /DWIN32_LEAN_AND_MEAN /Iproject project\game\identity.cpp /Fobuild\project_game_identity.obj
if errorlevel 1 exit /b 1
cl /nologo /c /O2 /MD /W4 /EHsc /std:c++20 /DNOMINMAX /DWIN32_LEAN_AND_MEAN /Iproject project\game\prediction.cpp /Fobuild\project_game_prediction.obj
if errorlevel 1 exit /b 1
cl /nologo /c /O2 /MD /W4 /EHsc /std:c++20 /DNOMINMAX /DWIN32_LEAN_AND_MEAN /Iproject project\game\serialization.cpp /Fobuild\project_game_serialization.obj
if errorlevel 1 exit /b 1
cl /nologo /c /O2 /MD /W4 /EHsc /std:c++20 /DNOMINMAX /DWIN32_LEAN_AND_MEAN /Iproject project\utilities\proto\proto.cpp /Fobuild\project_utilities_proto_proto.obj
if errorlevel 1 exit /b 1
cl /nologo /c /O2 /MD /W4 /EHsc /std:c++20 /DNOMINMAX /DWIN32_LEAN_AND_MEAN /Iproject project\utilities\hooking\impl\jmp.cpp /Fobuild\project_utilities_hooking_impl_jmp.obj
if errorlevel 1 exit /b 1
cl /nologo /c /O2 /MD /W4 /EHsc /std:c++20 /DNOMINMAX /DWIN32_LEAN_AND_MEAN /Iproject project\utilities\hooking\impl\allocator.cpp /Fobuild\project_utilities_hooking_impl_allocator.obj
if errorlevel 1 exit /b 1
cl /nologo /c /O2 /MD /TC /Iproject project\external\zydis\zydis.c /Fobuild\zydis.obj
if errorlevel 1 exit /b 1
link /nologo /DLL /MACHINE:X64 /DYNAMICBASE /NXCOMPAT /OPT:REF /MAP:build\Inject-Bhop-Internal.map /OUT:build\Inject-Bhop-Internal.dll build\project_dllmain.obj build\project_bhop_runtime.obj build\project_bhop_command.obj build\project_platform_log.obj build\project_game_access.obj build\project_game_identity.obj build\project_game_prediction.obj build\project_game_serialization.obj build\project_utilities_proto_proto.obj build\project_utilities_hooking_impl_jmp.obj build\project_utilities_hooking_impl_allocator.obj build\zydis.obj user32.lib bcrypt.lib
exit /b %errorlevel%
