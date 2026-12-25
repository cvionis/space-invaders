@echo off

set loc="build"
if not exist %loc% mkdir %loc%

set SDL=C:\Libraries\SDL2-2.28.5

:: @Todo: Include necessary SDL files in project instead of expecting it to be in a certain directory.

set compiler_flags=/nologo /DEBUG /W3 /wd4996 /Zi /FC /Feinvaders.exe
set includes=/I %SDL%\include
set libs=%SDL%\lib\x64\SDL2.lib

pushd %loc%
rc /nologo /fo invaders.res ..\src\invaders.rc
cl %compiler_flags% ..\src\i8080.c ..\src\invaders.c invaders.res %includes% %libs% 
popd


