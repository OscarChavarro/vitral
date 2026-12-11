package options;

import model.ShaderOperationMode;
import model.ShadersGeometry;
import vsdk.toolkit.common.commandLineOptions.ChoiceListOption;
import vsdk.toolkit.common.commandLineOptions.ChoiceOption;
import vsdk.toolkit.common.commandLineOptions.CommandLineChoice;
import vsdk.toolkit.common.commandLineOptions.CommandLineOptionGroup;
import vsdk.toolkit.common.commandLineOptions.CommandLineParseResult;
import vsdk.toolkit.common.commandLineOptions.CommandLineParser;
import vsdk.toolkit.common.commandLineOptions.DoubleOption;
import vsdk.toolkit.common.commandLineOptions.FileOption;
import vsdk.toolkit.common.commandLineOptions.FlagOption;
import vsdk.toolkit.common.commandLineOptions.IntegerOption;
import vsdk.toolkit.environment.material.RendererConfiguration;

/**
The options of the shaders example. Settings that are not given keep the
values of the program (`is...Given` tells which ones were given). The window
system options (`-geometry`, `-title`...) are a separate group,
`WindowSystemOptions`.
*/
public class ShadersExampleOptions extends CommandLineOptionGroup
{
    public enum TextureFilterOption {
        LINEAR,
        NEAREST
    }

    /**
    The features that `--with` and `--without` switch on and off
    */
    public enum Feature {
        TEXTURE,
        BUMP_MAP
    }

    private static final CommandLineChoice[] METHODS = {
        new CommandLineChoice("opengl", ShaderOperationMode.OPENGL_4_1.ordinal(), "OpenGL 4.1 shaders"),
        new CommandLineChoice("software", ShaderOperationMode.SOFTWARE.ordinal(), "Software raycaster (CPU)")
    };

    // The values are RendererConfiguration.SHADING_TYPE_*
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

    private static final CommandLineChoice[] TEXTURE_FILTERS = {
        new CommandLineChoice("linear", TextureFilterOption.LINEAR.ordinal(), "Bilinear filtering"),
        new CommandLineChoice("nearest", TextureFilterOption.NEAREST.ordinal(), "Nearest texel")
    };

    private static final CommandLineChoice[] FEATURES = {
        new CommandLineChoice("texture", Feature.TEXTURE.ordinal(), "Texture map of the sphere"),
        new CommandLineChoice("bump-map", Feature.BUMP_MAP.ordinal(), "Bump map of the sphere")
    };

    // The names are those of ShadersGeometryFixture.nameOf
    private static final CommandLineChoice[] SHAPES = {
        new CommandLineChoice("sphere", ShadersGeometry.SPHERE.ordinal(), "Textured, bump mapped sphere"),
        new CommandLineChoice("quartic", ShadersGeometry.QUARTIC.ordinal(), "Quartic surface"),
        new CommandLineChoice("blob", ShadersGeometry.BLOB.ordinal(), "Blob (metaballs)"),
        new CommandLineChoice("heightfield", ShadersGeometry.HEIGHT_FIELD.ordinal(), "Height field"),
        new CommandLineChoice("csg", ShadersGeometry.CSG.ordinal(), "Constructive solid geometry"),
        new CommandLineChoice("patch", ShadersGeometry.PATCH.ordinal(), "Parametric patch")
    };

    private static final int DEFAULT_MERIDIANS = 100;
    private static final int MINIMUM_MERIDIANS = 3;
    private static final int DEFAULT_PARALLELS = 50;
    private static final int MINIMUM_PARALLELS = 2;
    private static final int DEFAULT_WIDTH = 1100;
    private static final int DEFAULT_HEIGHT = 900;
    private static final double DEFAULT_CPU_TEXTURE_OFFSET_TEXELS = -0.5;

    private final FlagOption offline;
    private final FileOption output;
    private final ChoiceOption method;
    private final ChoiceOption shape;
    private final DoubleOption rotation;
    private final DoubleOption lightRotation;
    private final ChoiceListOption with;
    private final ChoiceListOption without;
    private final ChoiceOption shading;
    private final ChoiceOption textureFilter;
    private final IntegerOption meridians;
    private final IntegerOption parallels;
    private final DoubleOption cpuTextureOffsetU;
    private final DoubleOption cpuTextureOffsetV;
    private final FlagOption hud;
    private final IntegerOption width;
    private final IntegerOption height;

    public ShadersExampleOptions()
    {
        super("shaders", "Shaders example options");
        offline = new FlagOption("offline", "Render one image to the --output file, without a window, and exit.",
            false, false);
        output = new FileOption("output", "Image file written by --offline (.png).", null);
        method = new ChoiceOption("method", "METHOD", "Rendering method.", METHODS,
            ShaderOperationMode.OPENGL_4_1.ordinal());
        shape = new ChoiceOption("shape", "SHAPE", "Geometry shown.", SHAPES, ShadersGeometry.SPHERE.ordinal());
        rotation = new DoubleOption("rotation", "DEGREES", "Rotation of the geometry about the z axis.", 0.0);
        lightRotation = new DoubleOption("light-rotation", "DEGREES", "Rotation of the light about the view axis.",
            0.0);
        with = new ChoiceListOption("with", "FEATURES", "Features to switch on (comma separated).", FEATURES);
        without = new ChoiceListOption("without", "FEATURES", "Features to switch off (comma separated).",
            FEATURES);
        shading = new ChoiceOption("shading", "TYPE", "Shading model.", SHADING_TYPES,
            RendererConfiguration.SHADING_TYPE_PHONG);
        textureFilter = new ChoiceOption("texture-filter", "FILTER", "Filter of the OpenGL textures.",
            TEXTURE_FILTERS, TextureFilterOption.LINEAR.ordinal());
        meridians = new IntegerOption("meridians", "N", "Meridians of the sphere mesh.", DEFAULT_MERIDIANS);
        parallels = new IntegerOption("parallels", "N", "Parallels of the sphere mesh.", DEFAULT_PARALLELS);
        cpuTextureOffsetU = new DoubleOption("cpu-texture-offset-u", "TEXELS",
            "Offset of the texture lookups of the software path along u.", DEFAULT_CPU_TEXTURE_OFFSET_TEXELS);
        cpuTextureOffsetV = new DoubleOption("cpu-texture-offset-v", "TEXELS",
            "Offset of the texture lookups of the software path along v.", DEFAULT_CPU_TEXTURE_OFFSET_TEXELS);
        hud = new FlagOption("hud", "Show the heads-up display in the window (key h toggles it).", true, true);
        width = new IntegerOption("width", "N", "Width of the --offline image, in pixels.", DEFAULT_WIDTH);
        height = new IntegerOption("height", "N", "Height of the --offline image, in pixels.", DEFAULT_HEIGHT);
        meridians.setMinimum(MINIMUM_MERIDIANS);
        parallels.setMinimum(MINIMUM_PARALLELS);
        width.setMinimum(1);
        height.setMinimum(1);
        addOption(offline);
        addOption(output);
        addOption(method);
        addOption(shape);
        addOption(rotation);
        addOption(lightRotation);
        addOption(with);
        addOption(without);
        addOption(shading);
        addOption(textureFilter);
        addOption(meridians);
        addOption(parallels);
        addOption(cpuTextureOffsetU);
        addOption(cpuTextureOffsetV);
        addOption(hud);
        addOption(width);
        addOption(height);
    }

    /**
    Declares the command line of the program on `parser` (not copied: the
    options must outlive it)
    */
    public void configure(CommandLineParser parser)
    {
        parser.setDescription("Shows a textured, bump mapped sphere and other geometries with the OpenGL 4.1 "
            + "shaders of VITRAL or its software raycaster; with --offline, renders one image to a file.");
        parser.enablePrintConfiguration();
        parser.addGroup(this);
    }

    /**
    Adds to a parse that succeeded the errors of combinations of options
    (`--offline` without `--output`, a feature both in `--with` and in
    `--without`)
    */
    public void checkCombinations(CommandLineParseResult result)
    {
        if ( result.getStatus() != CommandLineParseResult.ParseStatus.OK ) {
            return;
        }
        boolean wrong = false;
        if ( offline.getValue() && !output.isGiven() ) {
            result.getDiagnostics().addError("option '--offline' needs option '--output FILE'");
            wrong = true;
        }
        for ( int i = 0; i < FEATURES.length; i++ ) {
            if ( with.containsValue(FEATURES[i].getValue()) && without.containsValue(FEATURES[i].getValue()) ) {
                result.getDiagnostics().addError("feature '" + FEATURES[i].getName()
                    + "' given both in '--with' and in '--without'");
                wrong = true;
            }
        }
        if ( wrong ) {
            result.setStatus(CommandLineParseResult.ParseStatus.ERROR_FOUND);
        }
    }

    public boolean isOffline()
    {
        return offline.getValue();
    }

    public String getOutputFile()
    {
        return output.getValue();
    }

    public boolean isMethodGiven()
    {
        return method.isGiven();
    }

    public ShaderOperationMode getMethod()
    {
        return ShaderOperationMode.values()[method.getValue()];
    }

    public boolean isShapeGiven()
    {
        return shape.isGiven();
    }

    public ShadersGeometry getShape()
    {
        return ShadersGeometry.values()[shape.getValue()];
    }

    public boolean isRotationGiven()
    {
        return rotation.isGiven();
    }

    public double getRotationDegrees()
    {
        return rotation.getValue();
    }

    public boolean isLightRotationGiven()
    {
        return lightRotation.isGiven();
    }

    public double getLightRotationDegrees()
    {
        return lightRotation.getValue();
    }

    /**
    @return true when `--with` or `--without` names the feature
    */
    public boolean isFeatureGiven(Feature feature)
    {
        return with.containsValue(feature.ordinal()) || without.containsValue(feature.ordinal());
    }

    /**
    @return true when `--with` names the feature
    */
    public boolean isFeatureEnabled(Feature feature)
    {
        return with.containsValue(feature.ordinal());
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

    public boolean isTextureFilterGiven()
    {
        return textureFilter.isGiven();
    }

    public TextureFilterOption getTextureFilter()
    {
        return TextureFilterOption.values()[textureFilter.getValue()];
    }

    public boolean isMeridiansGiven()
    {
        return meridians.isGiven();
    }

    public int getMeridians()
    {
        return meridians.getValue();
    }

    public boolean isParallelsGiven()
    {
        return parallels.isGiven();
    }

    public int getParallels()
    {
        return parallels.getValue();
    }

    public boolean isCpuTextureOffsetGiven()
    {
        return cpuTextureOffsetU.isGiven() || cpuTextureOffsetV.isGiven();
    }

    public double getCpuTextureOffsetUTexels()
    {
        return cpuTextureOffsetU.getValue();
    }

    public double getCpuTextureOffsetVTexels()
    {
        return cpuTextureOffsetV.getValue();
    }

    public boolean isHudShown()
    {
        return hud.getValue();
    }

    public int getWidth()
    {
        return width.getValue();
    }

    public int getHeight()
    {
        return height.getValue();
    }
}
