@echo off
rem Run the BGI SceneEditorApplication. The arguments are its options: --gui-language english, spanish or a GUI
rem file, and --video-mode with a graphics mode (SCENEDIT --help lists them). The BGI drivers are read from
rem C:\TURBOC\BGI, or from the BGIPATH variable.
if not exist SCENEDIT.EXE goto missing_program
SCENEDIT.EXE %1 %2 %3 %4 %5 %6 %7 %8 %9
goto end

:missing_program
echo SCENEDIT.EXE not found. Run COMPILE.BAT first.

:end
