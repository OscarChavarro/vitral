// Basic JDK classes
import { File } from "@vitral/fs";

// VSDK classes
import {
    Logger,
    Polygon2D,
    type PolygonTriangulation as Triangulation,
    type PolygonTriangulator,
    RGBImageUncompressed,
} from "@vitral/base";

// Application classes
import { ErrorReporter } from "./ErrorReporter.js";
import { ImageExporter } from "./io/ImageExporter.js";
import { PolygonReader } from "./io/PolygonReader.js";
import { TriangulationPrinter } from "./io/TriangulationPrinter.js";
import type { PolygonModel } from "./model/PolygonModel.js";
import type { CommandLineOptions } from "./options/CommandLineOptions.js";
import { CommandLineParser } from "./options/CommandLineParser.js";
import { TriangulatorFactory } from "./options/TriangulatorFactory.js";
import { TriangulationImageRenderer } from "./render/TriangulationImageRenderer.js";

export class PolygonTriangulation {
    private static computeTriangulation(polygon: Polygon2D, options: CommandLineOptions): Triangulation {
        const triangulator: PolygonTriangulator = TriangulatorFactory.create(
            options.getAlgorithmName(),
            options.getEdgeLength(),
            options.getTriangleCount(),
        )!;
        return triangulator.triangulate(polygon);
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
        PolygonReader.read(options.getInputFileName(), inputPolygon);
        const model: PolygonModel = options.toPolygonModel(inputPolygon);

        const triangulation: Triangulation = PolygonTriangulation.computeTriangulation(inputPolygon, options);
        TriangulationPrinter.printAddedVertices(triangulation);
        TriangulationPrinter.printTriangles(triangulation);
        TriangulationPrinter.printQuality(triangulation, options.getAlgorithmName());

        const image: RGBImageUncompressed = new RGBImageUncompressed();
        TriangulationImageRenderer.render(model, triangulation, image);
        ImageExporter.exportImage(image, model.getOutputFileName());
    }

    /** Returns the exit code of the program. */
    public static main(args: readonly string[]): number {
        let options: CommandLineOptions;
        try {
            options = CommandLineParser.parse(args);
        } catch (exception) {
            Logger.reportMessageWithException(
                null,
                Logger.ERROR,
                "main",
                "invalid command line argument",
                exception as Error,
            );
            CommandLineParser.printUsage();
            return 1;
        }

        if (options.shouldShowHelp()) {
            CommandLineParser.printUsage();
            return 0;
        }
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
