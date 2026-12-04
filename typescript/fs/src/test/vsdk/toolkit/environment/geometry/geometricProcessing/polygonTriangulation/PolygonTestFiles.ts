import { existsSync, readFileSync } from "node:fs";
import { Double, Integer, type Polygon2D } from "@vitral/base";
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

    private static readContours(tokens: readonly string[], polygon: Polygon2D): void {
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
    }

    /**
    Adds the contours of the example to the polygon, which must be new. Returns false
    if the file can not be read.
    */
    public static read(name: string, polygon: Polygon2D): boolean {
        try {
            const text = readFileSync(PolygonTestFiles.POLYGONS_DIRECTORY + name + ".polygon", "utf8");
            PolygonTestFiles.readContours(text.trim().split(/\s+/u), polygon);
            return true;
        } catch {
            return false;
        }
    }
}
