import { ByteArrayInputStream } from "@vitral/base/java/io/ByteArrayInputStream";
import { IOException } from "@vitral/base/java/io/IOException";
import type { ArrayList } from "@vitral/base/java/util/ArrayList";
import { ArrayListOfInts } from "@vitral/base/vsdk/toolkit/common/dataStructures/ArrayListOfInts";
import { Matrix4x4d } from "@vitral/base/vsdk/toolkit/common/linealAlgebra/Matrix4x4d";
import { TriangleMesh } from "@vitral/base/vsdk/toolkit/environment/geometry/surface/TriangleMesh";
import type { SimpleBody } from "@vitral/base/vsdk/toolkit/environment/scene/SimpleBody";
import type { SimpleScene } from "@vitral/base/vsdk/toolkit/environment/scene/SimpleScene";
import type { File } from "../../../../java/io/File.js";
import { FileInputStream } from "../../../../java/io/FileInputStream.js";
import { GZIPInputStream } from "../../../../java/util/zip/GZIPInputStream.js";
import { FilePersistenceElement } from "../FilePersistenceElement.js";
import { _ImportedBody } from "@vitral/base/vsdk/toolkit/io/geometry/_ImportedBody";
import type { _ReaderVrmlNode } from "./_ReaderVrmlNode.js";
import { _ReaderVrmlParser } from "./_ReaderVrmlParser.js";

/**
Port of `vsdk.toolkit.io.geometry.ReaderVrml`, the reader of the geometry
of VRML 97 files (.wrl), plain or compressed with gzip.

Each `Shape` whose geometry is an `IndexedFaceSet` becomes a body with a
triangle mesh: the polygons of `coordIndex` are split in fans of triangles,
and the colors of a `Color` node are kept as vertex colors when there is one
for each point. Shapes are found inside every node with `children`
(`Transform`, `Group`, `Collision`...). A `Transform` places its children
with its `translation` and `rotation`; its `scale`, `center` and
`scaleOrientation` are not applied. Appearances, lights, cameras and the
other geometry nodes are not imported.
*/
export class ReaderVrml extends FilePersistenceElement {
    private constructor(private readonly bodies: ArrayList<SimpleBody>) {
        super();
    }

    /**
    Adds to the scene a body for each indexed face set of the file. Throws
    IOException when the file is not VRML or its syntax is wrong.
    */
    public static importEnvironment(inSceneFileFd: File, inoutSimpleScene: SimpleScene): void {
        const text = ReaderVrml.readText(inSceneFileFd);

        if (!text.startsWith("#")) {
            throw new IOException(
                '"' + inSceneFileFd.toString() + '" is not a VRML file: it does not start with a #VRML line',
            );
        }
        const reader = new ReaderVrml(inoutSimpleScene.getSimpleBodies());
        for (const node of _ReaderVrmlParser.parse(text)) {
            reader.readNode(node, new Matrix4x4d());
        }
    }

    /** The text of the file, which may be compressed with gzip. */
    private static readText(file: File): string {
        const input = new FileInputStream(file);
        let bytes: Uint8Array;
        try {
            bytes = input.readAllBytes();
        } finally {
            input.close();
        }
        if (bytes.length >= 2 && bytes[0] === 0x1f && bytes[1] === 0x8b) {
            bytes = new GZIPInputStream(new ByteArrayInputStream(bytes)).readAllBytes();
        }
        return new TextDecoder("utf-8").decode(bytes);
    }

    /** Reads a node placed by the transformation. */
    private readNode(node: _ReaderVrmlNode, transformation: Matrix4x4d): void {
        if (node.type === "Shape") {
            this.readShape(node, transformation);
            return;
        }
        let placement = transformation;
        if (node.type === "Transform") {
            const t = node.numbers("translation", 0, 0, 0);
            const r = node.numbers("rotation", 0, 0, 1, 0);
            placement = transformation
                .multiply(new Matrix4x4d().translation(t[0]!, t[1]!, t[2]!))
                .multiply(new Matrix4x4d().axisRotation(r[3]!, r[0]!, r[1]!, r[2]!));
        }
        for (const child of node.nodes("children")) {
            this.readNode(child, placement);
        }
    }

    private readShape(shape: _ReaderVrmlNode, transformation: Matrix4x4d): void {
        const geometry = shape.node("geometry");

        if (geometry === null || geometry.type !== "IndexedFaceSet") {
            return;
        }
        this.bodies.add(
            _ImportedBody.create(
                ReaderVrml.indexedFaceSet(geometry),
                transformation,
                _ImportedBody.defaultMaterial(false),
            ),
        );
    }

    private static indexedFaceSet(faceSet: _ReaderVrmlNode): TriangleMesh {
        const mesh = new TriangleMesh();
        const coordinate = faceSet.node("coord");
        const color = faceSet.node("color");
        const points = coordinate === null ? [] : coordinate.numbers("point");
        const numPoints = Math.trunc(points.length / 3);

        mesh.initVertexPositionsArray(numPoints);
        mesh.getVertexPositions()!.set(points.slice(0, 3 * numPoints));
        if (color !== null && faceSet.bool("colorPerVertex", true) && !faceSet.hasField("colorIndex")) {
            const colors = color.numbers("color");
            if (colors.length === 3 * numPoints) {
                mesh.initVertexColorsArray();
                mesh.getVertexColors()!.set(colors);
            }
        }

        const triangles = ReaderVrml.fanTriangles(faceSet.numbers("coordIndex"), numPoints);
        mesh.initTriangleArrays(Math.trunc(triangles.length / 3));
        mesh.getTriangleIndexes()!.set(triangles);
        mesh.calculateNormals();
        return mesh;
    }

    /**
    Splits each polygon of the index list in a fan of triangles around its
    first point. Polygons end with -1 or with the list; polygons with less
    than three points or with points that do not exist are left out.
    */
    private static fanTriangles(indexes: number[], numPoints: number): Int32Array {
        const triangles = new ArrayListOfInts(Math.max(3 * indexes.length, 1));
        let start = 0;

        for (let i = 0; i <= indexes.length; i++) {
            if (i < indexes.length && indexes[i] !== -1) {
                continue;
            }
            if (i - start >= 3 && ReaderVrml.pointsExist(indexes, start, i, numPoints)) {
                for (let j = start + 1; j + 1 < i; j++) {
                    triangles.add(Math.trunc(indexes[start]!));
                    triangles.add(Math.trunc(indexes[j]!));
                    triangles.add(Math.trunc(indexes[j + 1]!));
                }
            }
            start = i + 1;
        }

        const result = new Int32Array(triangles.size());
        for (let i = 0; i < result.length; i++) {
            result[i] = triangles.get(i);
        }
        return result;
    }

    private static pointsExist(indexes: number[], start: number, end: number, numPoints: number): boolean {
        for (let i = start; i < end; i++) {
            if (indexes[i]! < 0 || indexes[i]! >= numPoints) {
                return false;
            }
        }
        return true;
    }
}
