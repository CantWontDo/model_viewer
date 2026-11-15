@echo off
mkdir "C:/Users/ninja/model_viewer/build"
pushd "C:/Users/ninja/model_viewer/build"
call "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat"
cl c:/Users/ninja/model_viewer/code/model_viewer.cpp -Zi -Od -EHsc -W4 -Wall -WX -wd4296 -wd4189 -wd4100 -wd4201 -wd5246
popd
