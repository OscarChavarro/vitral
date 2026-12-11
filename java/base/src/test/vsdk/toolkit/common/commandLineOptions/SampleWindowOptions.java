package vsdk.toolkit.common.commandLineOptions;

/**
Window system options in the X Toolkit spelling
*/
class SampleWindowOptions extends CommandLineOptionGroup
{
    final StringOption display;
    final FlagOption iconic;

    SampleWindowOptions(boolean passToToolkit)
    {
        super("window", "Window system options");
        display = new StringOption("display", "NAME", "X display to connect to.", null);
        iconic = new FlagOption("iconic", "Start minimized.", false, false);
        display.setToolkitNative(passToToolkit);
        iconic.setToolkitNative(passToToolkit);
        addOption(display);
        addOption(iconic);
    }
}
