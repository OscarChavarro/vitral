// Basic Node classes
import { readFileSync } from "node:fs";

// VSDK classes
import { Double, Integer, NumberFormatException, Polygon2D } from "@vitral/base";

// Application classes
import { ErrorReporter } from "../ErrorReporter.js";

export class PolygonReader {
    private static failReading(fileName: string, reason: string): never {
        return ErrorReporter.fail("failReading", reason + fileName);
    }

    private static readNumber(
        token: string | undefined,
        parse: (text: string) => number,
        fileName: string,
        reason: string,
    ): number {
        if (token === undefined) {
            return PolygonReader.failReading(fileName, reason);
        }
        try {
            return parse(token);
        } catch (exception) {
            if (!(exception instanceof NumberFormatException)) {
                throw exception;
            }
            return PolygonReader.failReading(fileName, reason);
        }
    }

    private static readContours(tokens: readonly string[], fileName: string, polygon: Polygon2D): void {
        const parseInt = (text: string): number => Integer.parseInt(text);
        const parseDouble = (text: string): number => Double.parseDouble(text);
        let tokenIndex = 0;
        const contourCount: number = PolygonReader.readNumber(
            tokens[tokenIndex++],
            parseInt,
            fileName,
            "Invalid or missing contour count in polygon file: ",
        );

        for (let contourIndex = 0; contourIndex < contourCount; ++contourIndex) {
            // A new polygon already has its first loop
            if (contourIndex > 0) {
                polygon.nextLoop();
            }
            const pointCount: number = PolygonReader.readNumber(
                tokens[tokenIndex++],
                parseInt,
                fileName,
                "Invalid or missing point count in polygon file: ",
            );
            const reason = "Invalid or missing coordinate data in polygon file: ";
            for (let pointIndex = 0; pointIndex < pointCount; ++pointIndex) {
                const x: number = PolygonReader.readNumber(tokens[tokenIndex++], parseDouble, fileName, reason);
                const y: number = PolygonReader.readNumber(tokens[tokenIndex++], parseDouble, fileName, reason);
                polygon.addVertex(x, y);
            }
        }
    }

    /**
    Adds the contours of the file to the polygon, which must be new. Throws a
    VSDKFatalException if the file can not be read.
    */
    public static read(fileName: string, polygon: Polygon2D): void {
        let text: string;
        try {
            text = readFileSync(fileName, "utf8");
        } catch {
            ErrorReporter.fail("read", "failed reading polygon file: " + fileName);
        }
        const tokens: string[] = text.split(/\s+/u).filter((token) => token.length > 0);
        PolygonReader.readContours(tokens, fileName, polygon);

        if (polygon.loops.length > 0 && polygon.loops[0]!.vertices.length === 0) {
            polygon.loops.splice(0, 1);
        }
    }
}
