import { existsSync, readFileSync } from "node:fs";
import { Double, Integer, type Polygon2D, type TriangulationConstraints } from "@vitral/base";
import { VITRAL_REPOSITORY_ROOT } from "../../../../ReaderTestPaths.js";

/** Example polygons of the repository, in `etc/polygons`. */
export class PolygonTestFiles {
    private static readonly POLYGONS_DIRECTORY: string = VITRAL_REPOSITORY_ROOT + "/etc/polygons/";

    /** Names without extension. The examples are numbered from 1, without gaps. */
    public static names(): string[] {
        const names: string[] = [];
        for (;;) {
            const name = "example" + String(names.length + 1).padStart(2, "0");
            if (!existsSync(PolygonTestFiles.POLYGONS_DIRECTORY + name + ".polygon")) {
                return names;
            }
            names.push(name);
        }
    }

    /**
    Names of the examples that the monotone decomposition and the ear clipping do not
    support. Each line of the file is the name of an example, and the reason.
    */
    public static monotoneExclusions(): string[] {
        const fileName = PolygonTestFiles.POLYGONS_DIRECTORY + "monotoneExclusions.txt";
        if (!existsSync(fileName)) {
            return [];
        }
        return readFileSync(fileName, "utf8")
            .split("\n")
            .map((line) => line.trim().split(/\s+/u)[0]!)
            .filter((name) => name.length > 0);
    }

    /**
    Names of the examples whose constraints the method does not support. Each line of the
    file is the name of an example, the methods separated by commas, and the reason.
    */
    public static constraintExclusions(method: string): string[] {
        const fileName = PolygonTestFiles.POLYGONS_DIRECTORY + "constraintExclusions.txt";
        if (!existsSync(fileName)) {
            return [];
        }
        const names: string[] = [];
        for (const line of readFileSync(fileName, "utf8").split("\n")) {
            const fields = line.trim().split(/\s+/u);
            if (fields.length < 2) {
                continue;
            }
            const list = "," + fields[1]! + ",";
            if (list.includes("," + method + ",")) {
                names.push(fields[0]!);
            }
        }
        return names;
    }

    /** Returns the index of the first token after the contours. */
    private static readContours(tokens: readonly string[], polygon: Polygon2D): number {
        let tokenIndex = 0;
        const contourCount = Integer.parseInt(tokens[tokenIndex++]!);
        for (let i = 0; i < contourCount; ++i) {
            // A new polygon already has its first loop
            if (i > 0) {
                polygon.nextLoop();
            }
            const vertexCount = Integer.parseInt(tokens[tokenIndex++]!);
            for (let j = 0; j < vertexCount; ++j) {
                const x = Double.parseDouble(tokens[tokenIndex++]!);
                const y = Double.parseDouble(tokens[tokenIndex++]!);
                polygon.addVertex(x, y);
            }
        }
        return tokenIndex;
    }

    /**
    Optional sections after the contours: `segments N` with N lines `x0 y0 x1 y1`, and
    `points M` with M lines `x y`. Returns false if there is anything else.
    */
    private static readConstraints(
        tokens: readonly string[],
        firstToken: number,
        constraints: TriangulationConstraints,
    ): boolean {
        let tokenIndex = firstToken;
        let section: string | undefined = tokens[tokenIndex++];
        if (section === "segments") {
            const count = Integer.parseInt(tokens[tokenIndex++]!);
            for (let i = 0; i < count; ++i) {
                const x0 = Double.parseDouble(tokens[tokenIndex++]!);
                const y0 = Double.parseDouble(tokens[tokenIndex++]!);
                const x1 = Double.parseDouble(tokens[tokenIndex++]!);
                const y1 = Double.parseDouble(tokens[tokenIndex++]!);
                constraints.addSegment(x0, y0, x1, y1);
            }
            section = tokens[tokenIndex++];
        }
        if (section === "points") {
            const count = Integer.parseInt(tokens[tokenIndex++]!);
            for (let i = 0; i < count; ++i) {
                const x = Double.parseDouble(tokens[tokenIndex++]!);
                const y = Double.parseDouble(tokens[tokenIndex++]!);
                constraints.addPoint(x, y);
            }
            section = tokens[tokenIndex++];
        }
        return section === undefined;
    }

    /**
    Adds the contours of the example to the polygon, which must be new. Returns false
    if the file can not be read. With constraints, which must be empty, it also adds
    the ones of the example, if it has any.
    */
    public static read(name: string, polygon: Polygon2D, constraints?: TriangulationConstraints): boolean {
        try {
            const text = readFileSync(PolygonTestFiles.POLYGONS_DIRECTORY + name + ".polygon", "utf8");
            const tokens = text.trim().split(/\s+/u);
            const firstToken = PolygonTestFiles.readContours(tokens, polygon);
            return constraints === undefined || PolygonTestFiles.readConstraints(tokens, firstToken, constraints);
        } catch {
            return false;
        }
    }
}
