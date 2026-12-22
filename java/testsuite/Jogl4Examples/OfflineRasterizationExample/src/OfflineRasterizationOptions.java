import vsdk.toolkit.common.commandLineOptions.ChoiceOption;
import vsdk.toolkit.common.commandLineOptions.CommandLineChoice;
import vsdk.toolkit.common.commandLineOptions.CommandLineOptionGroup;
import vsdk.toolkit.common.commandLineOptions.CommandLineParseResult;
import vsdk.toolkit.common.commandLineOptions.CommandLineParser;
import vsdk.toolkit.common.commandLineOptions.FileOption;
import vsdk.toolkit.common.commandLineOptions.FlagOption;
import vsdk.toolkit.common.commandLineOptions.IntegerOption;

/**
The options of the offline rasterizer; the scene is the operand of the
command line (`[options] [SCENE.ray]`)
*/
final class OfflineRasterizationOptions extends CommandLineOptionGroup
{
    private static final String DEFAULT_SCENE_FILE = "../../../../etc/geometry/mitscenes/balls.ray";
    private static final String DEFAULT_OUTPUT_FILE_NAME = "./output.png";

    // Values are the bits of IndirectIlluminationModelUtil, names those of its name()
    private static final CommandLineChoice[] INDIRECT_ILLUMINATION_MODELS = {
        new CommandLineChoice("constantAmbient", 1, "Ambient coefficient of the material times the ambient lights"),
        new CommandLineChoice("none", 0, "No indirect illumination: only the direct lights")
    };

    private final FileOption output;
    private final FlagOption save;
    private final ChoiceOption indirectIllumination;
    private final FileOption reference;
    private final IntegerOption tolerance;
    private final IntegerOption toleratedPixels;
    private String sceneFile;

    OfflineRasterizationOptions()
    {
        super("rasterization", "Rasterization options");
        output = new FileOption("output", "Image file to write (.png, .ppm or .jpg).", DEFAULT_OUTPUT_FILE_NAME);
        save = new FlagOption("save", "Write the image file (--no-save only renders).", true, true);
        indirectIllumination = new ChoiceOption("indirect-illumination", "SCHEME",
            "Indirect illumination added to the direct lights.", INDIRECT_ILLUMINATION_MODELS, 1);
        reference = new FileOption("reference", "Image to compare the result with, pixel by pixel; the program "
            + "ends with code 2 when they differ.", "");
        tolerance = new IntegerOption("tolerance", "LEVELS", "Largest difference of a color channel (0 to 255) "
            + "that the comparison with --reference accepts.", 0);
        toleratedPixels = new IntegerOption("tolerated-pixels", "COUNT", "Pixels that may differ by more than "
            + "--tolerance and still pass the comparison with --reference.", 0);
        sceneFile = DEFAULT_SCENE_FILE;
        output.setShortName('o');
        tolerance.setRange(0, 255);
        toleratedPixels.setMinimum(0);
        addOption(output);
        addOption(save);
        addOption(indirectIllumination);
        addOption(reference);
        addOption(tolerance);
        addOption(toleratedPixels);
    }

    /**
    Declares the command line of the program on `parser` (not copied: the
    options must outlive it)
    */
    void configure(CommandLineParser parser)
    {
        parser.setDescription("Renders the MIT scene SCENE.ray (by default etc/geometry/mitscenes/balls.ray) "
            + "with the VITRAL OpenGL 4 renderers into an offscreen framebuffer, without showing a window: the "
            + "same shaders and illumination as the interactive programs, without the shadows and reflections "
            + "of the raytracer.");
        parser.setOperandCount(0, 1);
        parser.enablePrintConfiguration();
        parser.addGroup(this);
    }

    /**
    Takes the scene from the operands of a parse that succeeded
    */
    void takeOperands(CommandLineParseResult result)
    {
        if ( result.getOperandCount() > 0 ) {
            sceneFile = result.getOperand(0);
        }
    }

    String getSceneFile()
    {
        return sceneFile;
    }

    String getOutputFile()
    {
        return output.getValue();
    }

    boolean shouldSave()
    {
        return save.getValue();
    }

    /**
    @return the bits of the indirect illumination schemes (see `IndirectIlluminationModelUtil`)
    */
    int getIndirectIlluminationModels()
    {
        return indirectIllumination.getValue();
    }

    /**
    @return the image to compare the result with, or an empty string
    */
    String getReferenceFile()
    {
        return reference.getValue();
    }

    /**
    @return the largest difference of a channel that the comparison accepts
    */
    int getTolerance()
    {
        return tolerance.getValue();
    }

    /**
    @return how many pixels may differ by more than the tolerance in the
    comparison
    */
    int getToleratedPixels()
    {
        return toleratedPixels.getValue();
    }
}
