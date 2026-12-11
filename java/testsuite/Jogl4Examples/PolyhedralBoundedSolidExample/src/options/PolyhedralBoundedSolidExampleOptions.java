package options;

import models.AppelDisplayMode;
import models.CsgSampleNames;
import models.SolidModelNames;
import vsdk.toolkit.common.commandLineOptions.ChoiceOption;
import vsdk.toolkit.common.commandLineOptions.CommandLineChoice;
import vsdk.toolkit.common.commandLineOptions.CommandLineOptionGroup;
import vsdk.toolkit.common.commandLineOptions.CommandLineParser;
import vsdk.toolkit.common.commandLineOptions.DoubleOption;
import vsdk.toolkit.common.commandLineOptions.FileOption;
import vsdk.toolkit.common.commandLineOptions.FlagOption;
import vsdk.toolkit.common.commandLineOptions.IntegerOption;
import vsdk.toolkit.environment.geometry.geometricProcessing.polyhedralBoundedSolidOperators.CsgKurlanderBowlFixture;
import vsdk.toolkit.environment.material.RendererConfiguration;

/**
The options of the polyhedral bounded solid example. The settings that are
not given keep the values of the debugger model (`is...Given` tells which
ones were given). The window system options (`-geometry`, `-title`...) are a
separate group, `WindowSystemOptions`.
*/
public class PolyhedralBoundedSolidExampleOptions extends CommandLineOptionGroup
{
    // The names are those of SolidModelNames, in lower case words
    private static final CommandLineChoice[] SOLID_MODELS = {
        new CommandLineChoice("mvfs-smev-sample", SolidModelNames.MVFS_SMEV_SAMPLE.ordinal(), ""),
        new CommandLineChoice("box", SolidModelNames.BOX.ordinal(), ""),
        new CommandLineChoice("holed-box", SolidModelNames.HOLED_BOX.ordinal(), ""),
        new CommandLineChoice("hollow-box", SolidModelNames.HOLLOW_BOX.ordinal(), ""),
        new CommandLineChoice("arc-sample", SolidModelNames.ARC_SAMPLE.ordinal(), ""),
        new CommandLineChoice("circular-lamina", SolidModelNames.CIRCULAR_LAMINA.ordinal(), ""),
        new CommandLineChoice("translational-sweep-extrude-face-planar-arc", SolidModelNames.TRANSLATIONAL_SWEEP_EXTRUDE_FACE_PLANAR_ARC.ordinal(), ""),
        new CommandLineChoice("translational-sweep-extrude-face-planar-circular", SolidModelNames.TRANSLATIONAL_SWEEP_EXTRUDE_FACE_PLANAR_CIRCULAR.ordinal(), ""),
        new CommandLineChoice("sphere", SolidModelNames.SPHERE.ordinal(), ""),
        new CommandLineChoice("cone", SolidModelNames.CONE.ordinal(), ""),
        new CommandLineChoice("cylinder", SolidModelNames.CYLINDER.ordinal(), ""),
        new CommandLineChoice("csg-moon-block", SolidModelNames.CSG_MOON_BLOCK.ordinal(), ""),
        new CommandLineChoice("csg-lamp-shell", SolidModelNames.CSG_LAMP_SHELL.ordinal(), ""),
        new CommandLineChoice("arrow", SolidModelNames.ARROW.ordinal(), ""),
        new CommandLineChoice("lamina-with-two-shells", SolidModelNames.LAMINA_WITH_TWO_SHELLS.ordinal(), ""),
        new CommandLineChoice("lamina-with-hole", SolidModelNames.LAMINA_WITH_HOLE.ordinal(), ""),
        new CommandLineChoice("font-block", SolidModelNames.FONT_BLOCK.ordinal(), ""),
        new CommandLineChoice("glued-cylinders", SolidModelNames.GLUED_CYLINDERS.ordinal(), ""),
        new CommandLineChoice("euler-operators-test", SolidModelNames.EULER_OPERATORS_TEST.ordinal(), ""),
        new CommandLineChoice("rotational-sweep", SolidModelNames.ROTATIONAL_SWEEP.ordinal(), ""),
        new CommandLineChoice("split-test-part-1", SolidModelNames.SPLIT_TEST_PART_1.ordinal(), ""),
        new CommandLineChoice("split-test-part-2", SolidModelNames.SPLIT_TEST_PART_2.ordinal(), ""),
        new CommandLineChoice("split-test-part-3", SolidModelNames.SPLIT_TEST_PART_3.ordinal(), ""),
        new CommandLineChoice("csg-direct", SolidModelNames.CSG_DIRECT.ordinal(), "Result of the CSG operation of --csg-sample"),
        new CommandLineChoice("csg-operand1-partial", SolidModelNames.CSG_OPERAND1_PARTIAL.ordinal(), "First operand of --csg-sample, split"),
        new CommandLineChoice("csg-operand2-partial", SolidModelNames.CSG_OPERAND2_PARTIAL.ordinal(), "Second operand of --csg-sample, split"),
        new CommandLineChoice("featured-object", SolidModelNames.FEATURED_OBJECT.ordinal(), ""),
        new CommandLineChoice("import-or-featured-object", SolidModelNames.IMPORT_OR_FEATURED_OBJECT.ordinal(), ""),
        new CommandLineChoice("step-import", SolidModelNames.STEP_IMPORT.ordinal(), "etc/solids/kurlanderBowl.step")
    };

    // The names are those of CsgSampleNames, in lower case words
    private static final CommandLineChoice[] CSG_SAMPLES = {
        new CommandLineChoice("mant1986-2", CsgSampleNames.MANT1986_2.ordinal(), ""),
        new CommandLineChoice("stacked-blocks", CsgSampleNames.STACKED_BLOCKS.ordinal(), ""),
        new CommandLineChoice("moon-block", CsgSampleNames.MOON_BLOCK.ordinal(), ""),
        new CommandLineChoice("cross-pair", CsgSampleNames.CROSS_PAIR.ordinal(), ""),
        new CommandLineChoice("hollow-brick", CsgSampleNames.HOLLOW_BRICK.ordinal(), ""),
        new CommandLineChoice("mant1988-6-13", CsgSampleNames.MANT1988_6_13.ordinal(), ""),
        new CommandLineChoice("mant1988-15-1", CsgSampleNames.MANT1988_15_1.ordinal(), ""),
        new CommandLineChoice("mant1988-3", CsgSampleNames.MANT1988_3.ordinal(), ""),
        new CommandLineChoice("mant1988-15-2-holed", CsgSampleNames.MANT1988_15_2_HOLED.ordinal(), ""),
        new CommandLineChoice("mant1988-15-2-limit-difference", CsgSampleNames.MANT1988_15_2_LIMIT_DIFFERENCE.ordinal(), ""),
        new CommandLineChoice("mant1988-15-2-open-difference", CsgSampleNames.MANT1988_15_2_OPEN_DIFFERENCE.ordinal(), ""),
        new CommandLineChoice("kurlander-bowl-single-motif", CsgSampleNames.KURLANDER_BOWL_SINGLE_MOTIF.ordinal(), "One motif of the Kurlander bowl (--motif-index)")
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

    private static final CommandLineChoice[] APPEL_DISPLAY_MODES = {
        new CommandLineChoice("off", AppelDisplayMode.OFF.ordinal(), "No hidden line drawing"),
        new CommandLineChoice("edges-visible-hidden", AppelDisplayMode.EDGES_VISIBLE_HIDDEN.ordinal(),
            "Contour, visible and hidden lines"),
        new CommandLineChoice("edges-visible", AppelDisplayMode.EDGES_VISIBLE.ordinal(),
            "Contour and visible lines"),
        new CommandLineChoice("edges-only", AppelDisplayMode.EDGES_ONLY.ordinal(), "Contour lines only")
    };

    private static final String DEFAULT_OUTPUT_FILE = "output.png";
    private static final double DEFAULT_NORMAL_THRESHOLD_DEGREES = 15.0;
    private static final int NO_FACE_ID = -1;
    private static final int DEFAULT_EDGE_INDEX = -2;
    private static final int DEFAULT_MOTIF_INDEX = 38;

    private final FlagOption offline;
    private final FlagOption motifSweep;
    private final FileOption output;
    private final ChoiceOption solidModel;
    private final ChoiceOption csgSample;
    private final IntegerOption motifIndex;
    private final FlagOption points;
    private final FlagOption wires;
    private final FlagOption surfaces;
    private final ChoiceOption shading;
    private final DoubleOption normalThresholdDegrees;
    private final IntegerOption faceId;
    private final IntegerOption edgeIndex;
    private final FileOption appelDump;
    private final ChoiceOption appelDisplayMode;

    public PolyhedralBoundedSolidExampleOptions()
    {
        super("polyhedral-bounded-solid", "Polyhedral bounded solid example options");
        offline = new FlagOption("offline", "Render one image to the --output file, without a window, and exit.",
            false, false);
        motifSweep = new FlagOption("motif-sweep", "Render every motif of the Kurlander bowl (csg-direct), each to "
            + "a file named after --output with the motif appended, report the result of each one, and exit "
            + "(implies --offline).", false, false);
        output = new FileOption("output", "Image file written by --offline (.png).", DEFAULT_OUTPUT_FILE);
        solidModel = new ChoiceOption("solid-model", "MODEL", "Solid shown.", SOLID_MODELS,
            SolidModelNames.STEP_IMPORT.ordinal());
        csgSample = new ChoiceOption("csg-sample", "SAMPLE", "Operands of the CSG models (csg-direct, "
            + "csg-operand1-partial, csg-operand2-partial).", CSG_SAMPLES,
            CsgSampleNames.KURLANDER_BOWL_SINGLE_MOTIF.ordinal());
        motifIndex = new IntegerOption("motif-index", "N", "Motif of the kurlander-bowl-single-motif sample.",
            DEFAULT_MOTIF_INDEX);
        points = new FlagOption("points", "Draw the vertices.", false, true);
        wires = new FlagOption("wires", "Draw the edges.", true, true);
        surfaces = new FlagOption("surfaces", "Draw the faces.", true, true);
        shading = new ChoiceOption("shading", "TYPE", "Shading model.", SHADING_TYPES,
            RendererConfiguration.SHADING_TYPE_PHONG);
        normalThresholdDegrees = new DoubleOption("normal-threshold-degrees", "DEGREES", "Largest angle between "
            + "the faces at an edge that is smoothed by the vertex normals.", DEFAULT_NORMAL_THRESHOLD_DEGREES);
        faceId = new IntegerOption("face-id", "ID",
            "With --offline, the face selected and focused by the camera (-1: none).", NO_FACE_ID);
        edgeIndex = new IntegerOption("edge-index", "N", "Edge selected for debugging; -3 selects the Appel "
            + "hidden line algorithm, whose data --appel-dump writes.", DEFAULT_EDGE_INDEX);
        appelDump = new FileOption("appel-dump", "With --offline and --edge-index -3, JSON file where the data of "
            + "the Appel hidden line algorithm is written.", null);
        appelDisplayMode = new ChoiceOption("appel-display-mode", "MODE", "With --offline, the display of the "
            + "Appel hidden line algorithm (the state that key 8 cycles in the window).", APPEL_DISPLAY_MODES,
            AppelDisplayMode.OFF.ordinal());
        motifIndex.setRange(0, CsgKurlanderBowlFixture.getSingleMotifCount() - 1);
        faceId.setMinimum(NO_FACE_ID);
        addOption(offline);
        addOption(motifSweep);
        addOption(output);
        addOption(solidModel);
        addOption(csgSample);
        addOption(motifIndex);
        addOption(points);
        addOption(wires);
        addOption(surfaces);
        addOption(shading);
        addOption(normalThresholdDegrees);
        addOption(faceId);
        addOption(edgeIndex);
        addOption(appelDump);
        addOption(appelDisplayMode);
    }

    /**
    Declares the command line of the program on `parser` (not copied: the
    options must outlive it)
    */
    public void configure(CommandLineParser parser)
    {
        parser.setDescription("Interactive debugger of the polyhedral bounded solids (boundary representation) of "
            + "VITRAL and of their CSG operations; with --offline, renders one image to a file.");
        parser.enablePrintConfiguration();
        parser.addGroup(this);
    }

    public boolean isOffline()
    {
        return offline.getValue() || motifSweep.getValue();
    }

    public boolean isMotifSweep()
    {
        return motifSweep.getValue();
    }

    public String getOutputFile()
    {
        return output.getValue();
    }

    public boolean isSolidModelGiven()
    {
        return solidModel.isGiven();
    }

    public SolidModelNames getSolidModel()
    {
        return SolidModelNames.values()[solidModel.getValue()];
    }

    public boolean isCsgSampleGiven()
    {
        return csgSample.isGiven();
    }

    public CsgSampleNames getCsgSample()
    {
        return CsgSampleNames.values()[csgSample.getValue()];
    }

    public boolean isMotifIndexGiven()
    {
        return motifIndex.isGiven();
    }

    public int getMotifIndex()
    {
        return motifIndex.getValue();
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

    public boolean isNormalThresholdGiven()
    {
        return normalThresholdDegrees.isGiven();
    }

    public double getNormalThresholdDegrees()
    {
        return normalThresholdDegrees.getValue();
    }

    /**
    @return true when `--face-id` names a face (not -1)
    */
    public boolean isFaceIdGiven()
    {
        return faceId.isGiven() && faceId.getValue() != NO_FACE_ID;
    }

    public int getFaceId()
    {
        return faceId.getValue();
    }

    public boolean isEdgeIndexGiven()
    {
        return edgeIndex.isGiven();
    }

    public int getEdgeIndex()
    {
        return edgeIndex.getValue();
    }

    public boolean isAppelDumpGiven()
    {
        return appelDump.isGiven();
    }

    public String getAppelDumpFile()
    {
        return appelDump.getValue();
    }

    public boolean isAppelDisplayModeGiven()
    {
        return appelDisplayMode.isGiven();
    }

    public AppelDisplayMode getAppelDisplayMode()
    {
        return AppelDisplayMode.values()[appelDisplayMode.getValue()];
    }
}
