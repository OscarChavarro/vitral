import { BufferedReader } from "@vitral/base/java/io/BufferedReader";
import { IOException } from "@vitral/base/java/io/IOException";
import { Double } from "@vitral/base/java/lang/Double";
import { Long } from "@vitral/base/java/lang/Long";
import { NumberFormatException } from "@vitral/base/java/lang/NumberFormatException";
import { TriangleMesh } from "@vitral/base/vsdk/toolkit/environment/geometry/surface/TriangleMesh";
import type { SimpleScene } from "@vitral/base/vsdk/toolkit/environment/scene/SimpleScene";
import type { File } from "../../../../../java/io/File.js";
import { FileReader } from "../../../../../java/io/FileReader.js";
import { FilePersistenceElement } from "../../FilePersistenceElement.js";
import { _ImportedBody } from "@vitral/base/vsdk/toolkit/io/geometry/_ImportedBody";

/**
Port of `vsdk.toolkit.io.geometry.ReaderGts`, the reader of GNU Triangulated
Surface files (.gts), as WriterGts writes them.

The first line has the number of vertices, edges and triangles. Then come a
line for each vertex (x y z), for each edge (the numbers of its two
vertices, from 1) and for each triangle (the numbers of its three edges,
from 1); a triangle starts at the vertex its third and first edges share.
Lines that start with `#` are comments. The surface becomes a body with a
triangle mesh.
*/
export class ReaderGts extends FilePersistenceElement {
    private lineNumber = 0;

    private constructor(private readonly reader: BufferedReader) {
        super();
    }

    /**
    Adds to the scene a body with the surface of the file. Throws
    IOException when a line is missing or malformed, or the edges of a
    triangle do not close it.
    */
    public static importEnvironment(inSceneFileFd: File, inoutSimpleScene: SimpleScene): void {
        const input = new BufferedReader(new FileReader(inSceneFileFd));
        try {
            const mesh = new ReaderGts(input).readSurface();
            inoutSimpleScene.getSimpleBodies().add(_ImportedBody.create(mesh, _ImportedBody.defaultMaterial(false)));
        } finally {
            input.close();
        }
    }

    private readSurface(): TriangleMesh {
        const header = this.readIntegers(3);
        const numVertices = header[0]!;
        const edges: number[][] = new Array<number[]>(header[1]!);
        const numTriangles = header[2]!;
        const mesh = new TriangleMesh();
        let i: number;

        mesh.initVertexPositionsArray(numVertices);
        const positions = mesh.getVertexPositions()!;
        for (i = 0; i < numVertices; i++) {
            const values = this.readValues(3);
            for (let axis = 0; axis < 3; axis++) {
                positions[3 * i + axis] = this.parseDouble(values[axis]!);
            }
        }
        for (i = 0; i < edges.length; i++) {
            const ends = this.readIntegers(2);
            edges[i] = [ends[0]! - 1, ends[1]! - 1];
        }

        mesh.initTriangleArrays(numTriangles);
        const triangles = mesh.getTriangleIndexes()!;
        for (i = 0; i < numTriangles; i++) {
            const sides = this.readIntegers(3);
            const a = this.edge(edges, sides[0]!);
            const b = this.edge(edges, sides[1]!);
            const c = this.edge(edges, sides[2]!);
            triangles[3 * i] = this.sharedVertex(c, a);
            triangles[3 * i + 1] = this.sharedVertex(a, b);
            triangles[3 * i + 2] = this.sharedVertex(b, c);
        }
        mesh.calculateNormals();
        return mesh;
    }

    private edge(edges: number[][], index: number): number[] {
        if (index < 1 || index > edges.length) {
            throw this.error("refers to edge " + index + " of " + edges.length);
        }
        return edges[index - 1]!;
    }

    /** The vertex where two consecutive edges of a triangle meet. */
    private sharedVertex(first: number[], second: number[]): number {
        for (const vertex of first) {
            if (vertex === second[0] || vertex === second[1]) {
                return vertex;
            }
        }
        throw this.error("has two edges without a common vertex");
    }

    /** The first values of the next line that is not a comment. */
    private readValues(count: number): string[] {
        let line: string | null;

        do {
            line = this.reader.readLine();
            this.lineNumber++;
            if (line === null) {
                throw new IOException("GTS file ends at line " + this.lineNumber);
            }
            line = line.trim();
        } while (line.length === 0 || line.startsWith("#"));

        const values = line.split(/\s+/);
        if (values.length < count) {
            throw this.error("has " + values.length + " values instead of " + count);
        }
        return values;
    }

    private readIntegers(count: number): number[] {
        const values = this.readValues(count);
        const integers: number[] = [];

        for (let i = 0; i < count; i++) {
            try {
                integers.push(Number(Long.parseLong(values[i]!)));
            } catch (e) {
                if (e instanceof NumberFormatException) {
                    throw this.error('has "' + values[i]! + '" where an integer is expected');
                }
                throw e;
            }
        }
        return integers;
    }

    private parseDouble(value: string): number {
        try {
            return Double.parseDouble(value);
        } catch (e) {
            if (e instanceof NumberFormatException) {
                throw this.error('has "' + value + '" where a number is expected');
            }
            throw e;
        }
    }

    private error(problem: string): IOException {
        return new IOException("GTS line " + this.lineNumber + " " + problem);
    }
}
