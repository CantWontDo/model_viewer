@echo off
if not exist "%~dp0build" mkdir "%~dp0build"
pushd "%~dp0build"
cl "%~dp0code\model_viewer.cpp" -EHsc -O2 -Oi
popd