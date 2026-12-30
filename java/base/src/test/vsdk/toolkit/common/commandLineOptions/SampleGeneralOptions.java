package vsdk.toolkit.common.commandLineOptions;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

/**
The options of a sample renderer, one of each kind, for the tests of the
command line framework and its golden texts (etc/commandLineOptions)
*/
class SampleGeneralOptions extends CommandLineOptionGroup
{
    private static final CommandLineChoice[] METHODS = {
        new CommandLineChoice("ray-casting", 0, "One ray per pixel, no shadows"),
        new CommandLineChoice("path-tracing", 1, "Monte Carlo path tracing"),
        new CommandLineChoice("gauss-seidel", 2, "Radiosity solved by Gauss-Seidel iterations")
    };
    private static final CommandLineChoice[] FEATURES = {
        new CommandLineChoice("lights", 0, "Light sources"),
        new CommandLineChoice("shadows", 1, "Shadows"),
        new CommandLineChoice("textures", 2, "Textures")
    };

    final ChoiceOption method;
    final IntegerOption width;
    final LongOption seed;
    final DoubleOption gamma;
    final FileOption output;
    final StringOption title;
    final FlagOption verbose;
    final FlagOption culling;
    final ChoiceListOption with;
    final FileListOption overlays;
    final Vector3DdOption cameraPosition;
    final Vector2DdOption whitePoint;
    final ColorRgbOption background;

    SampleGeneralOptions()
    {
        super("general", "General options");
        method = new ChoiceOption("method", "METHOD", "Rendering method.", METHODS, 0);
        width = new IntegerOption("width", "N", "Width of the output image, in pixels.", 640);
        seed = new LongOption("seed", "N", "Seed of the random numbers.", 12345L);
        gamma = new DoubleOption("gamma", "GAMMA", "Gamma of the display.", 1.7);
        output = new FileOption("output", "Image file to write.", null);
        title = new StringOption("title-text", "TEXT", "Text written in the image corner.", "rendered with VITRAL");
        verbose = new FlagOption("verbose", "Write more messages on standard error.", false, false);
        culling = new FlagOption("backface-culling", "Skip the faces that look away from the camera.", true, true);
        with = new ChoiceListOption("with", "FEATURE,...", "Features to turn on, separated by commas.", FEATURES);
        overlays = new FileListOption("overlay", "Image to draw over the result.");
        cameraPosition = new Vector3DdOption("camera-position", "X Y Z", "Position of the camera.",
            new Vector3Dd(10.0, 0.0, 0.0));
        whitePoint = new Vector2DdOption("white-point", "X Y", "CIE xy chromaticity of the white.",
            new Vector2Dd(0.3333, 0.3333));
        background = new ColorRgbOption("background-color", "R G B", "Color of the background.",
            new ColorRgb(0.0, 0.0, 0.0));
        width.setRange(1, 65536);
        gamma.setRange(0.1, 10.0);
        background.setRange(0.0, 1.0);
        output.setShortName('o');
        addOption(method);
        addOption(width);
        addOption(seed);
        addOption(gamma);
        addOption(output);
        addOption(title);
        addOption(verbose);
        addOption(culling);
        addOption(with);
        addOption(overlays);
        addOption(cameraPosition);
        addOption(whitePoint);
        addOption(background);
    }
}
