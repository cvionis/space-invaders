@echo off

set loc="build"
if not exist %loc% mkdir %loc%

set SDL=C:\lib\SDL2-2.28.3

:: @Todo: Include necessary SDL files in project instead of expecting it to be in a certain directory.

set includes=/I C:\lib\SDL2-2.28.3\include
set compiler_flags=/nologo /DEBUG /W3 /wd4996 /Zi /FC /Feinvaders.exe
set libs=/link %SDL%\lib\x64\SDL2.lib opengl32.lib

pushd %loc%
cl %compiler_flags% ..\src\gl40.c ..\src\i8080.c ..\src\invaders.c %includes% %libs% 
popd


