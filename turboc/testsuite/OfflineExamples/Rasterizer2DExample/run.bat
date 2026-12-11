@echo off
rem Run Rasterizer2DExample in DOS. The arguments are its options, i.e.
rem --mode polygon --output OUTPUT2.PPM --width 320 --height 240.
if not exist RASTERIZ.EXE goto missing_program

if "%1"=="" goto default
RASTERIZ.EXE %1 %2 %3 %4 %5 %6 %7 %8 %9
goto end

:default
RASTERIZ.EXE --mode line --output OUTPUT1.PPM
goto end

:missing_program
echo RASTERIZ.EXE not found. Run COMPILE.BAT first.

:end
