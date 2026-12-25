// Basic Node classes
import { readFileSync } from "node:fs";

// VSDK classes
import { Double, Integer, NumberFormatException, Polygon2D, type TriangulationConstraints } from "@vitral/base";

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

    /** Returns the index of the first token after the contours. */
    private static readContours(tokens: readonly string[], fileName: string, polygon: Polygon2D): number {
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
        return tokenIndex;
    }

    private static readConstraints(
        tokens: readonly string[],
        firstToken: number,
        fileName: string,
        constraints: TriangulationConstraints,
    ): void {
        const parseInt = (text: string): number => Integer.parseInt(text);
        const parseDouble = (text: string): number => Double.parseDouble(text);
        let tokenIndex = firstToken;
        let section: string | undefined = tokens[tokenIndex++];
        if (section === "segments") {
            const segmentCount: number = PolygonReader.readNumber(
                tokens[tokenIndex++],
                parseInt,
                fileName,
                "Invalid or missing segment count in polygon file: ",
            );
            const reason = "Invalid or missing segment data in polygon file: ";
            for (let i = 0; i < segmentCount; ++i) {
                const x0: number = PolygonReader.readNumber(tokens[tokenIndex++], parseDouble, fileName, reason);
                const y0: number = PolygonReader.readNumber(tokens[tokenIndex++], parseDouble, fileName, reason);
                const x1: number = PolygonReader.readNumber(tokens[tokenIndex++], parseDouble, fileName, reason);
                const y1: number = PolygonReader.readNumber(tokens[tokenIndex++], parseDouble, fileName, reason);
                constraints.addSegment(x0, y0, x1, y1);
            }
            section = tokens[tokenIndex++];
        }
        if (section === "points") {
            const pointCount: number = PolygonReader.readNumber(
                tokens[tokenIndex++],
                parseInt,
                fileName,
                "Invalid or missing point count in polygon file: ",
            );
            const reason = "Invalid or missing point data in polygon file: ";
            for (let i = 0; i < pointCount; ++i) {
                const x: number = PolygonReader.readNumber(tokens[tokenIndex++], parseDouble, fileName, reason);
                const y: number = PolygonReader.readNumber(tokens[tokenIndex++], parseDouble, fileName, reason);
                constraints.addPoint(x, y);
            }
            section = tokens[tokenIndex++];
        }
        if (section !== undefined) {
            PolygonReader.failReading(fileName, "Unknown section in polygon file: ");
        }
    }

    /**
    Adds the contours of the file to the polygon, which must be new, and its
    constraints, if it has any, to the constraints, which must be empty. After
    the contours, an optional section `segments N` has N lines `x0 y0 x1 y1`,
    and an optional section `points M` has M lines `x y`, in that order.
    Throws a VSDKFatalException if the file can not be read.
    */
    public static read(fileName: string, polygon: Polygon2D, constraints: TriangulationConstraints): void {
        let text: string;
        try {
            text = readFileSync(fileName, "utf8");
        } catch {
            ErrorReporter.fail("read", "failed reading polygon file: " + fileName);
        }
        const tokens: string[] = text.split(/\s+/u).filter((token) => token.length > 0);
        const firstToken: number = PolygonReader.readContours(tokens, fileName, polygon);
        PolygonReader.readConstraints(tokens, firstToken, fileName, constraints);

        if (polygon.getLoops().length > 0 && polygon.getLoops()[0]!.getVertices().length === 0) {
            polygon.getLoops().splice(0, 1);
        }
    }
}
