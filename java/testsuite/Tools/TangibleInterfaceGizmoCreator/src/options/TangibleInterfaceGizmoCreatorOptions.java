package options;

import models.GizmoNames;
import vsdk.toolkit.common.commandLineOptions.ChoiceOption;
import vsdk.toolkit.common.commandLineOptions.CommandLineChoice;
import vsdk.toolkit.common.commandLineOptions.CommandLineOptionGroup;
import vsdk.toolkit.common.commandLineOptions.CommandLineParser;
import vsdk.toolkit.common.commandLineOptions.FileOption;
import vsdk.toolkit.common.commandLineOptions.FlagOption;
import vsdk.toolkit.environment.material.RendererConfiguration;

/**
The options of the tangible interface gizmo creator, as those of
Jogl4Examples/PolyhedralBoundedSolidExample. The settings that are not given
keep the values of the model (`is...Given` tells which ones were given). The
window system options (`-geometry`, `-title`...) are a separate group,
`WindowSystemOptions`.
*/
public class TangibleInterfaceGizmoCreatorOptions extends CommandLineOptionGroup
{
    // The names are those of GizmoNames, in lower case words
    private static final CommandLineChoice[] SOLID_MODELS = {
        new CommandLineChoice("cube-part-1", GizmoNames.CUBE_PART_1.ordinal(), ""),
        new CommandLineChoice("cube-part-2", GizmoNames.CUBE_PART_2.ordinal(), ""),
        new CommandLineChoice("cube-part-3", GizmoNames.CUBE_PART_3.ordinal(), ""),
        new CommandLineChoice("cube-part-4", GizmoNames.CUBE_PART_4.ordinal(), ""),
        new CommandLineChoice("cube-part-5", GizmoNames.CUBE_PART_5.ordinal(), ""),
        new CommandLineChoice("cube-part-6", GizmoNames.CUBE_PART_6.ordinal(), ""),
        new CommandLineChoice("cube-stick-base", GizmoNames.CUBE_STICK_BASE.ordinal(), ""),
        new CommandLineChoice("cube-stick-holed", GizmoNames.CUBE_STICK_HOLED.ordinal(), ""),
        new CommandLineChoice("steper-motor-guide", GizmoNames.STEPER_MOTOR_GUIDE.ordinal(), "")
    };

    // The values are RendererConfiguration.SHADING_TYPE_*, the names those of ShadersExample
    private static final CommandLineChoice[] SHADING_TYPES = {
        new CommandLineChoice("constant", RendererConfiguration.SHADING_TYPE_NOLIGHT,
            "No lighting: the plain color"),
        new CommandLineChoice("flat", RendererConfiguration.SHADING_TYPE_FLAT, "One color per face"),
        new CommandLineChoice("gouraud", RendererConfiguration.SHADING_TYPE_GOURAUD,
            "Colors interpolated from the vertices"),
        new CommandLineChoice("phong", RendererConfiguration.SHADING_TYPE_PHONG,
            "Normals interpolated, lit per pixel"),
        new CommandLineChoice("cook-torrance", RendererConfiguration.SHADING_TYPE_COOK_TERRANCE,
            "Cook-Torrance microfacet model")
    };

    private static final String DEFAULT_OUTPUT_FILE = "output.png";

    private final FlagOption offline;
    private final FileOption output;
    private final ChoiceOption solidModel;
    private final FlagOption points;
    private final FlagOption wires;
    private final FlagOption surfaces;
    private final ChoiceOption shading;

    public TangibleInterfaceGizmoCreatorOptions()
    {
        super("gizmo-creator", "Tangible interface gizmo creator options");
        offline = new FlagOption("offline", "Render one image to the --output file, and write the solid to "
            + "output<N>.stl (N: number of the model), without a window, and exit.", false, false);
        output = new FileOption("output", "Image file written by --offline (.png).", DEFAULT_OUTPUT_FILE);
        solidModel = new ChoiceOption("solid-model", "MODEL", "Gizmo built.", SOLID_MODELS,
            GizmoNames.CUBE_PART_1.ordinal());
        points = new FlagOption("points", "Draw the vertices.", false, true);
        wires = new FlagOption("wires", "Draw the edges.", true, true);
        surfaces = new FlagOption("surfaces", "Draw the faces.", true, true);
        shading = new ChoiceOption("shading", "TYPE", "Shading model.", SHADING_TYPES,
            RendererConfiguration.SHADING_TYPE_PHONG);
        addOption(offline);
        addOption(output);
        addOption(solidModel);
        addOption(points);
        addOption(wires);
        addOption(surfaces);
        addOption(shading);
    }

    /**
    Declares the command line of the program on `parser` (not copied: the
    options must outlive it)
    */
    public void configure(CommandLineParser parser)
    {
        parser.setDescription("Builds the solid gizmos of the tangible interfaces, shows them in a window and "
            + "writes the one shown as STL (output<N>.stl); with --offline, renders one image to a file.");
        parser.enablePrintConfiguration();
        parser.addGroup(this);
    }

    public boolean isOffline()
    {
        return offline.getValue();
    }

    public String getOutputFile()
    {
        return output.getValue();
    }

    public boolean isSolidModelGiven()
    {
        return solidModel.isGiven();
    }

    public GizmoNames getSolidModel()
    {
        return GizmoNames.values()[solidModel.getValue()];
    }

    public boolean isPointsGiven()
    {
        return points.isGiven();
    }

    public boolean getPoints()
    {
        return points.getValue();
    }

    public boolean isWiresGiven()
    {
        return wires.isGiven();
    }

    public boolean getWires()
    {
        return wires.getValue();
    }

    public boolean isSurfacesGiven()
    {
        return surfaces.isGiven();
    }

    public boolean getSurfaces()
    {
        return surfaces.getValue();
    }

    public boolean isShadingTypeGiven()
    {
        return shading.isGiven();
    }

    /**
    @return one of the `RendererConfiguration.SHADING_TYPE_*` values
    */
    public int getShadingType()
    {
        return shading.getValue();
    }
}
