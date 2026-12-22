import vsdk.toolkit.common.commandLineOptions.ChoiceOption;
import vsdk.toolkit.common.commandLineOptions.CommandLineChoice;
import vsdk.toolkit.common.commandLineOptions.CommandLineOptionGroup;
import vsdk.toolkit.common.commandLineOptions.CommandLineParseResult;
import vsdk.toolkit.common.commandLineOptions.CommandLineParser;
import vsdk.toolkit.common.commandLineOptions.FileOption;
import vsdk.toolkit.common.commandLineOptions.FlagOption;
import vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.TriangleMeshAccelerationMethod;
import vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.TriangleMeshAccelerationMethodUtil;

/**
The options of the offline raytracer; the scene is the operand of the
command line (`[options] [SCENE.ray]`)
*/
final class RaytracingOfflineOptions extends CommandLineOptionGroup
{
    private static final String DEFAULT_SCENE_FILE = "../../../../etc/geometry/mitscenes/balls.ray";
    private static final String DEFAULT_OUTPUT_FILE_NAME = "./output.png";

    // Values are the codes of TriangleMeshAccelerationMethodUtil.fromCode, names those of its name()
    private static final CommandLineChoice[] MESH_ACCELERATION_METHODS = {
        new CommandLineChoice("bruteforce", 0, "No acceleration structure: every triangle is tested"),
        new CommandLineChoice("wald2007", 1, "Binned SAH bounding volume hierarchy"),
        new CommandLineChoice("voxel", 2, "Uniform grid (RenderPark's voxel grid)")
    };

    // Values are the bits of IndirectIlluminationModelUtil, names those of its name()
    private static final CommandLineChoice[] INDIRECT_ILLUMINATION_MODELS = {
        new CommandLineChoice("constantAmbient", 1, "Ambient coefficient of the material times the ambient lights"),
        new CommandLineChoice("none", 0, "No indirect illumination: only the direct lights")
    };

    private final FileOption output;
    private final FlagOption save;
    private final FlagOption parallel;
    private final ChoiceOption meshAcceleration;
    private final FlagOption statistics;
    private final ChoiceOption indirectIllumination;
    private final FileOption reference;
    private String sceneFile;

    RaytracingOfflineOptions()
    {
        super("raytracing", "Raytracing options");
        output = new FileOption("output", "Image file to write (.png, .ppm or .jpg); a .png name is written as "
            + ".ppm when PNG export is not available.", DEFAULT_OUTPUT_FILE_NAME);
        save = new FlagOption("save", "Write the image file (--no-save only renders).", true, true);
        parallel = new FlagOption("parallel", "Render the tiles in parallel.", false, false);
        meshAcceleration = new ChoiceOption("mesh-acceleration", "METHOD",
            "Ray acceleration of the triangle meshes.", MESH_ACCELERATION_METHODS, 1);
        statistics = new FlagOption("statistics",
            "Count the rays and the work of the acceleration structures, and print a summary.", false, false);
        indirectIllumination = new ChoiceOption("indirect-illumination", "SCHEME",
            "Indirect illumination added to the direct lights.", INDIRECT_ILLUMINATION_MODELS, 1);
        reference = new FileOption("reference", "Image to compare the result with, pixel by pixel; the program "
            + "ends with code 2 when they differ.", "");
        sceneFile = DEFAULT_SCENE_FILE;
        output.setShortName('o');
        addOption(output);
        addOption(save);
        addOption(parallel);
        addOption(meshAcceleration);
        addOption(statistics);
        addOption(indirectIllumination);
        addOption(reference);
    }

    /**
    Declares the command line of the program on `parser` (not copied: the
    options must outlive it)
    */
    void configure(CommandLineParser parser)
    {
        parser.setDescription("Renders the MIT scene SCENE.ray (by default etc/geometry/mitscenes/balls.ray) "
            + "with the VITRAL raytracer, without a window.");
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

    boolean shouldUseParallelExecutor()
    {
        return parallel.getValue();
    }

    boolean shouldPrintStatistics()
    {
        return statistics.getValue();
    }

    TriangleMeshAccelerationMethod getMeshAccelerationMethod()
    {
        return TriangleMeshAccelerationMethodUtil.fromCode(meshAcceleration.getValue());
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
}
