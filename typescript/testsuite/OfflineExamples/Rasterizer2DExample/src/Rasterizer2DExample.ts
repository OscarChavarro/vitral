// VSDK classes
import { CommandLineParser } from "@vitral/base/vsdk/toolkit/common/commandLineOptions/CommandLineParser";
import { LineTest } from "./LineTest.js";
import { PolygonTest } from "./PolygonTest.js";
import { Rasterizer2DOptions } from "./Rasterizer2DOptions.js";
import { SmoothPolygonTest } from "./SmoothPolygonTest.js";

/**
Draws one of the drawings of the 2D rasterizer tests (`--mode`) and writes
it as PNG
*/
export class Rasterizer2DExample {
    public static main(args: string[]): number {
        const options = new Rasterizer2DOptions();
        const parser = new CommandLineParser("Rasterizer2DExample", "[options]");
        options.configure(parser);
        const result = parser.parse(args);
        const exitCode = CommandLineParser.reportOutcome(parser, result);
        if (exitCode !== null) {
            return exitCode;
        }

        const outputFileName = options.getOutputFile();
        const outputWidth = options.getWidth();
        const outputHeight = options.getHeight();
        switch (options.getMode()) {
            case Rasterizer2DOptions.POLYGON:
                return PolygonTest.run(outputFileName, outputWidth, outputHeight);
            case Rasterizer2DOptions.SMOOTH:
                return SmoothPolygonTest.run(outputFileName, outputWidth, outputHeight);
            case Rasterizer2DOptions.LINE:
            default:
                return LineTest.run(outputFileName, outputWidth, outputHeight);
        }
    }
}

process.exitCode = Rasterizer2DExample.main(process.argv.slice(2));
