@echo off
setlocal
set "PCDP_ROOT=%~1"
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
for /f "delims=" %%i in ('call "%VSWHERE%" -latest -version "[15.0,16.0)" -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath') do set "VS_INSTALL=%%i"
if not defined VS_INSTALL (
    echo Visual Studio 2017 MSVC x86 build tools were not found. 1>&2
    exit /b 1
)
call "%VS_INSTALL%\VC\Auxiliary\Build\vcvarsall.bat" x86
if errorlevel 1 exit /b 1
cl /nologo /EHsc /Od /Zi /MTd /W3 /wd4819 /source-charset:.936 ^
    /I"%PCDP_ROOT%\API" /I"%PCDP_ROOT%\LIB" ^
    /Fobuild/ /Fd"build\08_oracle_compile.pdb" /Fe"build\08_oracle.exe" ^
    "demos\08_oracle\track_material.cpp" "demos\08_oracle\oracle_demo.cpp" "demos\08_oracle\AutoSQL.lib" ^
    /link /DEBUG /MACHINE:X86 /PDB:"build\08_oracle.pdb" ^
    /LIBPATH:"%PCDP_ROOT%\API" /LIBPATH:"%PCDP_ROOT%\LIB"
exit /b %errorlevel%
