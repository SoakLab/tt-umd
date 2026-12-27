@echo off
rem Builds the Python module tt_umd in .build\windows-python. Usage: windows\build-python.cmd <python.exe>
call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul || exit /b 1
cd /d %~dp0..
rem Messages of the library name source files. Leave the path of this folder out of them.
set "CL=/d1trimfile:%CD%\ %CL%"
rem Python writes generated files in the code page of the system otherwise, and some have no (c) sign.
set PYTHONUTF8=1
cmake -S . -B .build/windows-python -G Ninja -C windows/cmake/msvc-cache.cmake -DTT_UMD_BUILD_PYTHON=ON -DTT_UMD_BUILD_TESTS=OFF "-DPython_EXECUTABLE=%~1" || exit /b 1
cmake --build .build/windows-python
