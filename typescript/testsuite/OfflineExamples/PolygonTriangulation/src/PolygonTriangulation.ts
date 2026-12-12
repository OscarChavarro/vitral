// Basic JDK classes
import { File } from "@vitral/fs";

// VSDK classes
import {
    Logger,
    Polygon2D,
    type PolygonTriangulation as Triangulation,
    type PolygonTriangulator,
    RGBImageUncompressed,
    TriangulationConstraints,
} from "@vitral/base";
import { CommandLineParser } from "@vitral/base/vsdk/toolkit/common/commandLineOptions/CommandLineParser";

// Application classes
import { ErrorReporter } from "./ErrorReporter.js";
import { ImageExporter } from "./io/ImageExporter.js";
import { PolygonReader } from "./io/PolygonReader.js";
import { TriangulationPrinter } from "./io/TriangulationPrinter.js";
import type { PolygonModel } from "./model/PolygonModel.js";
import type { CommandLineOptions } from "./options/CommandLineOptions.js";
import { PolygonTriangulationOptions } from "./options/PolygonTriangulationOptions.js";
import { TriangulatorFactory } from "./options/TriangulatorFactory.js";
import { TriangulationImageRenderer } from "./render/TriangulationImageRenderer.js";

export class PolygonTriangulation {
    private static computeTriangulation(
        polygon: Polygon2D,
        constraints: TriangulationConstraints,
        options: CommandLineOptions,
    ): Triangulation {
        const triangulator: PolygonTriangulator = TriangulatorFactory.create(
            options.getAlgorithmName(),
            options.getEdgeLength(),
            options.getTriangleCount(),
        )!;
        return triangulator.triangulate(polygon, constraints);
    }

    private static createDirectory(directory: string): void {
        const file: File = new File(directory);
        if (!file.isDirectory() && !file.mkdirs()) {
            ErrorReporter.fail("createDirectory", "failed creating directory: " + directory);
        }
    }

    private static triangulatePolygon(options: CommandLineOptions): void {
        if (options.getOutputDirectory().length > 0) {
            PolygonTriangulation.createDirectory(options.getOutputDirectory());
        }

        const inputPolygon: Polygon2D = new Polygon2D();
        const constraints: TriangulationConstraints = new TriangulationConstraints();
        PolygonReader.read(options.getInputFileName(), inputPolygon, constraints);
        const model: PolygonModel = options.toPolygonModel(inputPolygon, constraints);

        const triangulation: Triangulation = PolygonTriangulation.computeTriangulation(
            inputPolygon,
            constraints,
            options,
        );
        TriangulationPrinter.printConstraintVertices(triangulation);
        TriangulationPrinter.printAddedVertices(triangulation);
        TriangulationPrinter.printTriangles(triangulation);
        TriangulationPrinter.printConstrainedEdges(triangulation);
        TriangulationPrinter.printQuality(triangulation, options.getAlgorithmName());

        const image: RGBImageUncompressed = new RGBImageUncompressed();
        TriangulationImageRenderer.render(model, triangulation, image);
        ImageExporter.exportImage(image, model.getOutputFileName());
    }

    /** Returns the exit code of the program. */
    public static main(args: readonly string[]): number {
        const commandLine = new PolygonTriangulationOptions();
        const parser = new CommandLineParser("PolygonTriangulation", "[options] [INPUT.polygon]");
        commandLine.configure(parser);
        const result = parser.parse(args);
        const exitCode = CommandLineParser.reportOutcome(parser, result);
        if (exitCode !== null) {
            return exitCode;
        }

        const options: CommandLineOptions = commandLine.toCommandLineOptions(result);
        try {
            PolygonTriangulation.triangulatePolygon(options);
        } catch (exception) {
            Logger.reportMessageWithException(
                null,
                Logger.ERROR,
                "main",
                "PolygonTriangulation failed",
                exception as Error,
            );
            return 1;
        }
        return 0;
    }
}

process.exitCode = PolygonTriangulation.main(process.argv.slice(2));
