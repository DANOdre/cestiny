@echo off
call "C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul
cd /d %~dp0
cl /nologo /O2 /MT /EHsc /utf-8 /LD /W4 /std:c++20 /DUNICODE /D_UNICODE cestina-upozorneni.cpp /Fe:cestina-upozorneni.dll /link /NOLOGO || exit /b 1
cl /nologo /O2 /MT /EHsc /utf-8 /LD /W4 /std:c++20 /DUNICODE /D_UNICODE /DCESTINA_TEST cestina-upozorneni.cpp /Fo:test.obj /Fe:test-upozorneni.dll /link /NOLOGO || exit /b 1
