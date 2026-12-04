// VSDK classes
import { Double, Integer, JavaMath, NumberFormatException, RefinedTriangulator } from "@vitral/base";

// Application classes
import { ErrorReporter } from "../ErrorReporter.js";
import { CommandLineOptions } from "./CommandLineOptions.js";
import { TriangulatorFactory } from "./TriangulatorFactory.js";

export class CommandLineParser {
    // Relative to the directory of this program, where it is meant to be run.
    private static readonly DEFAULT_INPUT_FILE: string = "../../../../etc/polygons/example01.polygon";
    private static readonly DEFAULT_OUTPUT_DIRECTORY: string = "output";
    private static readonly DEFAULT_ZONE_WIDTH: number = 512;
    private static readonly DEFAULT_ZONE_HEIGHT: number = 512;

    private static requireValue(args: readonly string[], index: number, option: string): string {
        if (index >= args.length) {
            ErrorReporter.fail("requireValue", "Missing value for " + option);
        }
        return args[index]!;
    }

    private static parsePositiveInt(value: string, option: string): number {
        let parsed = 0;
        try {
            parsed = Integer.parseInt(value);
        } catch (exception) {
            // Reported below, as the numbers that are not positive
            if (!(exception instanceof NumberFormatException)) {
                throw exception;
            }
        }
        if (parsed <= 0) {
            ErrorReporter.fail("parsePositiveInt", option + " must be a positive integer: " + value);
        }
        return parsed;
    }

    private static parsePositiveDouble(value: string, option: string): number {
        let parsed = 0.0;
        try {
            parsed = Double.parseDouble(value);
        } catch (exception) {
            // Reported below, as the numbers that are not positive
            if (!(exception instanceof NumberFormatException)) {
                throw exception;
            }
        }
        if (!Number.isFinite(parsed) || parsed <= 0.0) {
            ErrorReporter.fail("parsePositiveDouble", option + " must be a positive number: " + value);
        }
        return parsed;
    }

    private static parseAlgorithmName(value: string): string {
        if (!TriangulatorFactory.names().includes(value)) {
            ErrorReporter.fail("parseAlgorithmName", "Unknown triangulation algorithm: " + value);
        }
        return value;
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
        const baseName: string = CommandLineParser.baseNameOf(inputFileName);
        const prefix = "example";
        const suffix = ".polygon";

        if (
            baseName.length > prefix.length + suffix.length &&
            baseName.startsWith(prefix) &&
            baseName.endsWith(suffix)
        ) {
            const number: string = baseName.substring(prefix.length, baseName.length - suffix.length);
            if (CommandLineParser.isNumber(number)) {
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

    /** Throws a VSDKFatalException if the arguments are not valid. */
    public static parse(args: readonly string[]): CommandLineOptions {
        let inputFileName: string = CommandLineParser.DEFAULT_INPUT_FILE;
        let outputFileName = "";
        let outputDirectory = "";
        let zoneWidth: number = CommandLineParser.DEFAULT_ZONE_WIDTH;
        let zoneHeight: number = CommandLineParser.DEFAULT_ZONE_HEIGHT;
        let algorithmName: string = TriangulatorFactory.DEFAULT_NAME;
        let edgeLength = 0.0;
        let triangleCount: number = RefinedTriangulator.DEFAULT_TRIANGLE_COUNT;
        let showHelp = false;
        let positionalIndex = 0;

        for (let i = 0; i < args.length; ++i) {
            const argument: string = args[i]!;

            if (argument === "--help" || argument === "-h") {
                showHelp = true;
            } else if (argument === "--input" || argument === "-i") {
                inputFileName = CommandLineParser.requireValue(args, ++i, argument);
            } else if (argument === "--output" || argument === "-o") {
                outputFileName = CommandLineParser.requireValue(args, ++i, argument);
            } else if (argument === "--output-dir" || argument === "-d") {
                outputDirectory = CommandLineParser.requireValue(args, ++i, argument);
            } else if (argument === "--zone-width") {
                zoneWidth = CommandLineParser.parsePositiveInt(
                    CommandLineParser.requireValue(args, ++i, argument),
                    argument,
                );
            } else if (argument === "--zone-height") {
                zoneHeight = CommandLineParser.parsePositiveInt(
                    CommandLineParser.requireValue(args, ++i, argument),
                    argument,
                );
            } else if (argument === "--algorithm" || argument === "-a") {
                algorithmName = CommandLineParser.parseAlgorithmName(
                    CommandLineParser.requireValue(args, ++i, argument),
                );
            } else if (argument === "--triangles" || argument === "-t") {
                triangleCount = CommandLineParser.parsePositiveInt(
                    CommandLineParser.requireValue(args, ++i, argument),
                    argument,
                );
            } else if (argument === "--edge-length" || argument === "-e") {
                edgeLength = CommandLineParser.parsePositiveDouble(
                    CommandLineParser.requireValue(args, ++i, argument),
                    argument,
                );
            } else if (argument.startsWith("-")) {
                ErrorReporter.fail("parse", "Unknown option: " + argument);
            } else {
                if (positionalIndex === 0) {
                    inputFileName = argument;
                } else if (positionalIndex === 1) {
                    outputFileName = argument;
                } else {
                    ErrorReporter.fail("parse", "Unexpected positional argument: " + argument);
                }
                positionalIndex++;
            }
        }

        if (outputFileName.length === 0) {
            outputFileName = CommandLineParser.deriveOutputFileName(inputFileName);
            if (outputDirectory.length === 0) {
                outputDirectory = CommandLineParser.DEFAULT_OUTPUT_DIRECTORY;
            }
        }

        return new CommandLineOptions(
            inputFileName,
            CommandLineParser.resolve(outputDirectory, outputFileName),
            outputDirectory,
            zoneWidth,
            zoneHeight,
            algorithmName,
            edgeLength,
            triangleCount,
            showHelp,
        );
    }

    public static printUsage(): void {
        console.log("Usage: PolygonTriangulation [options] [input_file] [output_file]");
        console.log("Options:");
        console.log("  --input, -i <file>       Polygon input file (.polygon)");
        console.log("  --output, -o <file>      PNG output file");
        console.log("  --output-dir, -d <dir>   Directory of the output file, created if needed");
        console.log(
            "                           (default " +
                CommandLineParser.DEFAULT_OUTPUT_DIRECTORY +
                ", unless an output file is given)",
        );
        console.log(
            "  --zone-width <pixels>    Width of each image zone (default " +
                CommandLineParser.DEFAULT_ZONE_WIDTH +
                ")",
        );
        console.log(
            "  --zone-height <pixels>   Height of each image zone (default " +
                CommandLineParser.DEFAULT_ZONE_HEIGHT +
                ")",
        );
        let algorithms = "  --algorithm, -a <name>   One of:";
        for (const algorithmName of TriangulatorFactory.names()) {
            algorithms += " " + algorithmName;
        }
        console.log(algorithms + " (default " + TriangulatorFactory.DEFAULT_NAME + ")");
        console.log(
            "  --triangles, -t <count>  Approximate triangle count for refined and optimized (default " +
                RefinedTriangulator.DEFAULT_TRIANGLE_COUNT +
                ")",
        );
        console.log("  --edge-length, -e <len>  Desired edge length, instead of a triangle count");
        console.log("  --help, -h               Show this help");
    }
}
