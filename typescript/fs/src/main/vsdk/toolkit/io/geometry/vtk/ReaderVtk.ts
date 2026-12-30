import { BufferedInputStream } from "@vitral/base/java/io/BufferedInputStream";
import { DataInputStream } from "@vitral/base/java/io/DataInputStream";
import { IOException } from "@vitral/base/java/io/IOException";
import { Integer } from "@vitral/base/java/lang/Integer";
import { NumberFormatException } from "@vitral/base/java/lang/NumberFormatException";
import { ArrayListOfInts } from "@vitral/base/vsdk/toolkit/common/dataStructures/ArrayListOfInts";
import { Vector3Dd } from "@vitral/base/vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd";
import type { Geometry } from "@vitral/base/vsdk/toolkit/environment/geometry/Geometry";
import { Vertex } from "@vitral/base/vsdk/toolkit/environment/geometry/element/Vertex";
import { TriangleMesh } from "@vitral/base/vsdk/toolkit/environment/geometry/surface/TriangleMesh";
import { TriangleStripMesh } from "@vitral/base/vsdk/toolkit/environment/geometry/surface/TriangleStripMesh";
import { SimpleBody } from "@vitral/base/vsdk/toolkit/environment/scene/SimpleBody";
import type { SimpleScene } from "@vitral/base/vsdk/toolkit/environment/scene/SimpleScene";
import type { File } from "../../../../../java/io/File.js";
import { FileInputStream } from "../../../../../java/io/FileInputStream.js";
import { FilePersistenceElement } from "../../FilePersistenceElement.js";

/**
Port of `vsdk.toolkit.io.geometry.ReaderVtk`, the reader of binary legacy
VTK polygonal data files (.vtk), as WriterVtk writes them.

After the header (`# vtk DataFile Version`, a title, `BINARY` and a
`DATASET` line) come sections that start with a text line: `POINTS n float`,
`TRIANGLE_STRIPS n size`, `POLYGONS n size`, `CELL_DATA n` (ignored) and
`POINT_DATA n` followed by `NORMALS name float`. Numbers are big endian;
points are divided by 1000. The triangle strips become a body with a
triangle strip mesh, and the polygons a body with a triangle mesh, where
polygons of more than three points are split in fans of triangles. Vertex
normals come from the file, or are computed when it has none.
*/
export class ReaderVtk extends FilePersistenceElement {
    private static readonly UNITS_PER_COORDINATE = 1000.0;

    private points: number[] = [];
    private normals: number[] | null = null;
    private strips: number[] | null = null;
    private polygons: number[] | null = null;

    private constructor(private readonly input: DataInputStream) {
        super();
    }

    /**
    Adds to the scene a body for the triangle strips and another for the
    polygons of the file. Throws IOException when the file is not binary VTK
    polygonal data or has a section this reader does not know.
    */
    public static importEnvironment(inSceneFileFd: File, inoutSimpleScene: SimpleScene): void {
        const input = new DataInputStream(new BufferedInputStream(new FileInputStream(inSceneFileFd)));
        try {
            const reader = new ReaderVtk(input);
            reader.readHeader();
            while (input.available() > 0) {
                reader.readSection(FilePersistenceElement.readAsciiLine(input));
            }
            reader.addBodies(inoutSimpleScene);
        } finally {
            input.close();
        }
    }

    private readHeader(): void {
        if (!FilePersistenceElement.readAsciiLine(this.input).startsWith("# vtk DataFile Version ")) {
            throw new IOException("Not a VTK file: bad header");
        }
        FilePersistenceElement.readAsciiLine(this.input);
        const mode = FilePersistenceElement.readAsciiLine(this.input);
        if (!mode.startsWith("BINARY")) {
            throw new IOException("VTK data in " + mode + " mode; only BINARY is supported");
        }
        if (!FilePersistenceElement.readAsciiLine(this.input).startsWith("DATASET")) {
            throw new IOException("VTK file without DATASET");
        }
    }

    private readSection(line: string): void {
        const words = line.trim().split(/\s+/);

        switch (words[0]) {
            case "POINTS":
                this.points = this.readFloats(3 * ReaderVtk.count(words, 1), words, 2).map(
                    (value) => value / ReaderVtk.UNITS_PER_COORDINATE,
                );
                break;
            case "TRIANGLE_STRIPS":
                this.strips = this.readIntegers(ReaderVtk.count(words, 2));
                break;
            case "POLYGONS":
                this.polygons = this.readIntegers(ReaderVtk.count(words, 2));
                break;
            case "CELL_DATA":
                break;
            case "POINT_DATA": {
                const numNormals = ReaderVtk.count(words, 1);
                const data = FilePersistenceElement.readAsciiLine(this.input).trim().split(/\s+/);
                if (data[0] !== "NORMALS") {
                    throw new IOException("VTK point data " + data[0]! + " is not supported, only NORMALS");
                }
                this.normals = this.readFloats(3 * numNormals, data, 2);
                break;
            }
            default:
                throw new IOException('VTK section "' + line + '" is not supported');
        }
    }

    private static count(words: string[], index: number): number {
        if (words.length <= index) {
            throw new IOException("VTK section " + words[0]! + " misses its size");
        }
        try {
            return Integer.parseInt(words[index]!);
        } catch (e) {
            if (e instanceof NumberFormatException) {
                throw new IOException("VTK section " + words[0]! + " has the size " + words[index]!);
            }
            throw e;
        }
    }

    /** Floats, and the end of line after them. */
    private readFloats(count: number, words: string[], typeIndex: number): number[] {
        if (words.length <= typeIndex || !words[typeIndex]!.startsWith("float")) {
            throw new IOException("VTK section " + words[0]! + " is not of type float");
        }
        const values: number[] = [];
        for (let i = 0; i < count; i++) {
            values.push(this.input.readFloat());
        }
        FilePersistenceElement.readAsciiLine(this.input);
        return values;
    }

    /** 32-bit integers, and the end of line after them. */
    private readIntegers(count: number): number[] {
        const values: number[] = [];

        for (let i = 0; i < count; i++) {
            values.push(this.input.readInt());
        }
        FilePersistenceElement.readAsciiLine(this.input);
        return values;
    }

    private addBodies(scene: SimpleScene): void {
        if (this.strips !== null) {
            const mesh = new TriangleStripMesh();
            mesh.setVertexes(this.vertices());
            mesh.setStrips(ReaderVtk.cells(this.strips));
            scene.getSimpleBodies().add(ReaderVtk.body(mesh));
        }
        if (this.polygons !== null) {
            scene.getSimpleBodies().add(ReaderVtk.body(this.triangleMesh(this.polygons)));
        }
    }

    private static body(geometry: Geometry): SimpleBody {
        const body = new SimpleBody();

        body.setGeometry(geometry);
        return body;
    }

    /** Vertices with the normals of the file, or (0, 0, 1). */
    private vertices(): Vertex[] {
        const vertices: Vertex[] = [];
        const points = this.points;
        const normals = this.normals;

        for (let i = 0; i < Math.trunc(points.length / 3); i++) {
            const normal =
                normals !== null && 3 * i + 2 < normals.length
                    ? new Vector3Dd(normals[3 * i]!, normals[3 * i + 1]!, normals[3 * i + 2]!)
                    : new Vector3Dd(0, 0, 1);
            vertices.push(new Vertex(new Vector3Dd(points[3 * i]!, points[3 * i + 1]!, points[3 * i + 2]!), normal));
        }
        return vertices;
    }

    /** The cells of a list made of a size and that many indexes each. */
    private static cells(list: number[]): number[][] {
        const cells: number[][] = [];

        for (let i = 0; i < list.length; i += Math.max(list[i]!, 0) + 1) {
            cells.push(list.slice(i + 1, Math.min(list.length, i + 1 + Math.max(list[i]!, 0))));
        }
        return cells;
    }

    private triangleMesh(polygons: number[]): TriangleMesh {
        const mesh = new TriangleMesh();
        const triangles = new ArrayListOfInts(Math.max(polygons.length, 1));

        for (const polygon of ReaderVtk.cells(polygons)) {
            for (let j = 1; j + 1 < polygon.length; j++) {
                triangles.add(polygon[0]!);
                triangles.add(polygon[j]!);
                triangles.add(polygon[j + 1]!);
            }
        }
        mesh.setVertexes(this.vertices(), true, false, false, false);
        const fileNormals = mesh.getVertexNormals()!.slice();
        mesh.initTriangleArrays(Math.trunc(triangles.size() / 3));
        const indexes = mesh.getTriangleIndexes()!;
        for (let i = 0; i < indexes.length; i++) {
            indexes[i] = triangles.get(i);
        }
        mesh.calculateNormals();
        if (this.normals !== null) {
            mesh.getVertexNormals()!.set(fileNormals);
        }
        return mesh;
    }
}
