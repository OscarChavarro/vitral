import { ColorRgb } from "vsdk/toolkit/common/color/ColorRgb.js";
import { ChoiceListOption } from "vsdk/toolkit/common/commandLineOptions/ChoiceListOption.js";
import { ChoiceOption } from "vsdk/toolkit/common/commandLineOptions/ChoiceOption.js";
import { ColorRgbOption } from "vsdk/toolkit/common/commandLineOptions/ColorRgbOption.js";
import { CommandLineChoice } from "vsdk/toolkit/common/commandLineOptions/CommandLineChoice.js";
import { CommandLineOptionGroup } from "vsdk/toolkit/common/commandLineOptions/CommandLineOptionGroup.js";
import { CommandLineParser } from "vsdk/toolkit/common/commandLineOptions/CommandLineParser.js";
import { DoubleOption } from "vsdk/toolkit/common/commandLineOptions/DoubleOption.js";
import { FileListOption } from "vsdk/toolkit/common/commandLineOptions/FileListOption.js";
import { FileOption } from "vsdk/toolkit/common/commandLineOptions/FileOption.js";
import { FlagOption } from "vsdk/toolkit/common/commandLineOptions/FlagOption.js";
import { IntegerOption } from "vsdk/toolkit/common/commandLineOptions/IntegerOption.js";
import { LongOption } from "vsdk/toolkit/common/commandLineOptions/LongOption.js";
import { StringOption } from "vsdk/toolkit/common/commandLineOptions/StringOption.js";
import { Vector2DdOption } from "vsdk/toolkit/common/commandLineOptions/Vector2DdOption.js";
import { Vector3DdOption } from "vsdk/toolkit/common/commandLineOptions/Vector3DdOption.js";
import { Vector2Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector2Dd.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";

/**
The options of a sample renderer, one of each kind, for the tests of the
command line framework and its golden texts (etc/commandLineOptions)
*/
export class SampleGeneralOptions extends CommandLineOptionGroup {
    private static readonly METHODS: readonly CommandLineChoice[] = [
        new CommandLineChoice("ray-casting", 0, "One ray per pixel, no shadows"),
        new CommandLineChoice("path-tracing", 1, "Monte Carlo path tracing"),
        new CommandLineChoice("gauss-seidel", 2, "Radiosity solved by Gauss-Seidel iterations"),
    ];
    private static readonly FEATURES: readonly CommandLineChoice[] = [
        new CommandLineChoice("lights", 0, "Light sources"),
        new CommandLineChoice("shadows", 1, "Shadows"),
        new CommandLineChoice("textures", 2, "Textures"),
    ];

    private readonly method = new ChoiceOption(
        "method",
        "METHOD",
        "Rendering method.",
        SampleGeneralOptions.METHODS,
        0,
    );
    private readonly width = new IntegerOption("width", "N", "Width of the output image, in pixels.", 640);
    private readonly seed = new LongOption("seed", "N", "Seed of the random numbers.", 12345n);
    private readonly gamma = new DoubleOption("gamma", "GAMMA", "Gamma of the display.", 1.7);
    private readonly output = new FileOption("output", "Image file to write.", null);
    private readonly titleText = new StringOption(
        "title-text",
        "TEXT",
        "Text written in the image corner.",
        "rendered with VITRAL",
    );
    private readonly verbose = new FlagOption("verbose", "Write more messages on standard error.", false, false);
    private readonly culling = new FlagOption(
        "backface-culling",
        "Skip the faces that look away from the camera.",
        true,
        true,
    );
    private readonly features = new ChoiceListOption(
        "with",
        "FEATURE,...",
        "Features to turn on, separated by commas.",
        SampleGeneralOptions.FEATURES,
    );
    private readonly overlays = new FileListOption("overlay", "Image to draw over the result.");
    private readonly cameraPosition = new Vector3DdOption(
        "camera-position",
        "X Y Z",
        "Position of the camera.",
        new Vector3Dd(10.0, 0.0, 0.0),
    );
    private readonly whitePoint = new Vector2DdOption(
        "white-point",
        "X Y",
        "CIE xy chromaticity of the white.",
        new Vector2Dd(0.3333, 0.3333),
    );
    private readonly background = new ColorRgbOption(
        "background-color",
        "R G B",
        "Color of the background.",
        new ColorRgb(0.0, 0.0, 0.0),
    );

    public constructor() {
        super("general", "General options");
        this.width.setRange(1, 65536);
        this.gamma.setRange(0.1, 10.0);
        this.background.setRange(0.0, 1.0);
        this.output.setShortName("o");
        this.addOption(this.method);
        this.addOption(this.width);
        this.addOption(this.seed);
        this.addOption(this.gamma);
        this.addOption(this.output);
        this.addOption(this.titleText);
        this.addOption(this.verbose);
        this.addOption(this.culling);
        this.addOption(this.features);
        this.addOption(this.overlays);
        this.addOption(this.cameraPosition);
        this.addOption(this.whitePoint);
        this.addOption(this.background);
    }

    public getMethod(): ChoiceOption {
        return this.method;
    }
    public getWidth(): IntegerOption {
        return this.width;
    }
    public getSeed(): LongOption {
        return this.seed;
    }
    public getGamma(): DoubleOption {
        return this.gamma;
    }
    public getOutput(): FileOption {
        return this.output;
    }
    public getVerbose(): FlagOption {
        return this.verbose;
    }
    public getCulling(): FlagOption {
        return this.culling;
    }
    public getFeatures(): ChoiceListOption {
        return this.features;
    }
    public getOverlays(): FileListOption {
        return this.overlays;
    }
    public getCameraPosition(): Vector3DdOption {
        return this.cameraPosition;
    }
    public getWhitePoint(): Vector2DdOption {
        return this.whitePoint;
    }
}

/**
Options that apply only with `--method path-tracing`
*/
export class SamplePathTracingOptions extends CommandLineOptionGroup {
    private readonly samplesPerPixel = new IntegerOption(
        "path-tracing-samples-per-pixel",
        "N",
        "Paths traced through each pixel.",
        16,
    );
    private readonly russianRoulette = new FlagOption(
        "path-tracing-russian-roulette",
        "End paths at random, unbiased.",
        false,
        true,
    );

    public constructor(method: ChoiceOption) {
        super("path-tracing", "Path tracing options");
        this.samplesPerPixel.setRange(1, 1000000);
        this.addOption(this.samplesPerPixel);
        this.addOption(this.russianRoulette);
        this.setRequirement(method, 1);
    }

    public getSamplesPerPixel(): IntegerOption {
        return this.samplesPerPixel;
    }
}

/**
Window system options in the X Toolkit spelling
*/
export class SampleWindowOptions extends CommandLineOptionGroup {
    private readonly display = new StringOption("display", "NAME", "X display to connect to.", null);
    private readonly iconic = new FlagOption("iconic", "Start minimized.", false, false);

    public constructor(passToToolkit: boolean) {
        super("window", "Window system options");
        this.display.setToolkitNative(passToToolkit);
        this.iconic.setToolkitNative(passToToolkit);
        this.addOption(this.display);
        this.addOption(this.iconic);
    }

    public getDisplay(): StringOption {
        return this.display;
    }
    public getIconic(): FlagOption {
        return this.iconic;
    }
}

/**
The sample program: its parser and its groups
*/
export class SampleProgram {
    private readonly general = new SampleGeneralOptions();
    private readonly pathTracing: SamplePathTracingOptions;
    private readonly window: SampleWindowOptions;
    private readonly parser = new CommandLineParser("sample", "[options] SCENE");

    public constructor(passWindowOptionsToToolkit: boolean) {
        this.pathTracing = new SamplePathTracingOptions(this.general.getMethod());
        this.window = new SampleWindowOptions(passWindowOptionsToToolkit);
        this.parser.setDescription(
            "Renders SCENE with the selected method. A sample of every kind of option, " +
                "for the tests of the command line framework.",
        );
        this.parser.setOperandCount(1, 1);
        this.parser.enablePrintConfiguration();
        this.parser.addGroup(this.general);
        this.parser.addGroup(this.pathTracing);
        this.parser.addGroup(this.window);
    }

    public getGeneral(): SampleGeneralOptions {
        return this.general;
    }
    public getPathTracing(): SamplePathTracingOptions {
        return this.pathTracing;
    }
    public getWindow(): SampleWindowOptions {
        return this.window;
    }
    public getParser(): CommandLineParser {
        return this.parser;
    }
}
