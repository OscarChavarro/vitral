// VSDK classes
import { JavaMath, RefinedTriangulator } from "@vitral/base";
import { ChoiceOption } from "@vitral/base/vsdk/toolkit/common/commandLineOptions/ChoiceOption";
import { CommandLineOptionGroup } from "@vitral/base/vsdk/toolkit/common/commandLineOptions/CommandLineOptionGroup";
import type { CommandLineParseResult } from "@vitral/base/vsdk/toolkit/common/commandLineOptions/CommandLineParseResult";
import type { CommandLineParser } from "@vitral/base/vsdk/toolkit/common/commandLineOptions/CommandLineParser";
import { DoubleOption } from "@vitral/base/vsdk/toolkit/common/commandLineOptions/DoubleOption";
import { FileOption } from "@vitral/base/vsdk/toolkit/common/commandLineOptions/FileOption";
import { IntegerOption } from "@vitral/base/vsdk/toolkit/common/commandLineOptions/IntegerOption";
import { StringOption } from "@vitral/base/vsdk/toolkit/common/commandLineOptions/StringOption";

// Application classes
import { CommandLineOptions } from "./CommandLineOptions.js";
import { TriangulatorFactory } from "./TriangulatorFactory.js";

/**
The command line of the program, `[options] [INPUT.polygon]`: after the
parse, `toCommandLineOptions` gives the settings it means.
*/
export class PolygonTriangulationOptions extends CommandLineOptionGroup {
    // Relative to the directory of this program, where it is meant to be run.
    private static readonly DEFAULT_INPUT_FILE = "../../../../etc/polygons/example01.polygon";
    private static readonly DEFAULT_OUTPUT_DIRECTORY = "output";
    private static readonly DEFAULT_ZONE_WIDTH = 512;
    private static readonly DEFAULT_ZONE_HEIGHT = 512;

    private readonly output = new FileOption(
        "output",
        "PNG output file; without it, output<N>.png for an input example<N>.polygon.",
        null,
    );
    private readonly outputDirectory = new StringOption(
        "output-dir",
        "DIR",
        "Directory of the output file, created if needed (output, unless an output file is given).",
        null,
    );
    private readonly zoneWidth = new IntegerOption(
        "zone-width",
        "PIXELS",
        "Width of each image zone.",
        PolygonTriangulationOptions.DEFAULT_ZONE_WIDTH,
    );
    private readonly zoneHeight = new IntegerOption(
        "zone-height",
        "PIXELS",
        "Height of each image zone.",
        PolygonTriangulationOptions.DEFAULT_ZONE_HEIGHT,
    );
    private readonly algorithm = new ChoiceOption(
        "algorithm",
        "NAME",
        "Triangulation method.",
        TriangulatorFactory.getMethods(),
        TriangulatorFactory.getDefaultMethod(),
    );
    private readonly triangles = new IntegerOption(
        "triangles",
        "COUNT",
        "Approximate triangle count for refined and optimized.",
        RefinedTriangulator.DEFAULT_TRIANGLE_COUNT,
    );
    private readonly edgeLength = new DoubleOption(
        "edge-length",
        "LENGTH",
        "Desired edge length, instead of a triangle count (0 uses --triangles).",
        0.0,
    );

    public constructor() {
        super("triangulation", "Triangulation options");
        this.output.setShortName("o");
        this.zoneWidth.setMinimum(1);
        this.zoneHeight.setMinimum(1);
        this.triangles.setMinimum(1);
        this.edgeLength.setMinimum(0.0);
        this.addOption(this.output);
        this.addOption(this.outputDirectory);
        this.addOption(this.zoneWidth);
        this.addOption(this.zoneHeight);
        this.addOption(this.algorithm);
        this.addOption(this.triangles);
        this.addOption(this.edgeLength);
    }

    /**
    Declares the command line of the program on `parser` (not copied: the
    options must outlive it)
    */
    public configure(parser: CommandLineParser): void {
        parser.setDescription(
            "Triangulates the polygon of INPUT.polygon (by default " +
                "etc/polygons/example01.polygon) and draws the triangles in a PNG image.",
        );
        parser.setOperandCount(0, 1);
        parser.enablePrintConfiguration();
        parser.addGroup(this);
    }

    private static baseNameOf(path: string): string {
        const slash: number = JavaMath.max(path.lastIndexOf("/"), path.lastIndexOf("\\"));
        return slash === -1 ? path : path.substring(slash + 1);
    }

    private static isNumber(text: string): boolean {
        for (let i = 0; i < text.length; ++i) {
            const c: string = text.charAt(i);
            if (c < "0" || c > "9") {
                return false;
            }
        }
        return text.length > 0;
    }

    /**
    The output of `example<number>.polygon` is `output<number>.png`.
    */
    private static deriveOutputFileName(inputFileName: string): string {
        const baseName: string = PolygonTriangulationOptions.baseNameOf(inputFileName);
        const prefix = "example";
        const suffix = ".polygon";

        if (
            baseName.length > prefix.length + suffix.length &&
            baseName.startsWith(prefix) &&
            baseName.endsWith(suffix)
        ) {
            const number: string = baseName.substring(prefix.length, baseName.length - suffix.length);
            if (PolygonTriangulationOptions.isNumber(number)) {
                return "output" + number + ".png";
            }
        }
        return "output.png";
    }

    /**
    An absolute file name does not depend on the directory.
    */
    private static resolve(directory: string, fileName: string): string {
        if (directory.length === 0 || fileName.startsWith("/")) {
            return fileName;
        }
        return directory.endsWith("/") ? directory + fileName : directory + "/" + fileName;
    }

    /**
    The settings of a parse that succeeded, with the input file of its
    operand
    */
    public toCommandLineOptions(result: CommandLineParseResult): CommandLineOptions {
        const inputFileName: string =
            result.getOperandCount() > 0 ? result.getOperand(0) : PolygonTriangulationOptions.DEFAULT_INPUT_FILE;
        let outputFileName: string = this.output.hasValue() ? this.output.getValue() : "";
        let directory: string = this.outputDirectory.hasValue() ? this.outputDirectory.getValue() : "";
        if (outputFileName.length === 0) {
            outputFileName = PolygonTriangulationOptions.deriveOutputFileName(inputFileName);
            if (directory.length === 0) {
                directory = PolygonTriangulationOptions.DEFAULT_OUTPUT_DIRECTORY;
            }
        }
        return new CommandLineOptions(
            inputFileName,
            PolygonTriangulationOptions.resolve(directory, outputFileName),
            directory,
            this.zoneWidth.getValue(),
            this.zoneHeight.getValue(),
            this.algorithm.getChoiceName(this.algorithm.getValue()) ?? "",
            this.edgeLength.getValue(),
            this.triangles.getValue(),
        );
    }
}
