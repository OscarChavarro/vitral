// Port of java/base/src/test/vsdk/toolkit/io/geometry/ply/ReaderPlyTest.java.
// The TypeScript reader assembles the mesh in two workers that the caller
// creates; here they run in the test thread. The test of the sample file is
// in the fs package, and the file without faces is given as a stream.
import { describe, expect, it } from "vitest";
import { ByteArrayInputStream } from "java/io/ByteArrayInputStream.js";
import { IOException } from "java/io/IOException.js";
import { IllegalArgumentException } from "java/lang/IllegalArgumentException.js";
import type { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { SimpleScene } from "vsdk/toolkit/environment/scene/SimpleScene.js";
import { ReaderPly } from "vsdk/toolkit/io/geometry/ply/ReaderPly.js";
import type { ReaderPlyResult } from "vsdk/toolkit/io/geometry/ply/ReaderPlyResult.js";
import {
    assembleReaderPlyMeshPart,
    type ReaderPlyMeshRequest,
    type ReaderPlyWorkerFactory,
} from "vsdk/toolkit/io/geometry/ply/ReaderPlyMeshWorker.js";

const inThread: ReaderPlyWorkerFactory = () => ({
    async execute(request) {
        return assembleReaderPlyMeshPart(request);
    },
    terminate() {},
});

function read(bytes: Uint8Array): Promise<ReaderPlyResult> {
    return ReaderPly.importGeometry(new ByteArrayInputStream(bytes), inThread);
}

function ascii(...lines: string[]): Uint8Array {
    return new TextEncoder().encode(lines.join("\n") + "\n");
}

/** The error that the action rejects with. */
async function thrown(action: () => Promise<unknown>): Promise<Error> {
    try {
        await action();
    } catch (e) {
        return e as Error;
    }
    throw new Error("No exception was thrown");
}

/** The point as the file has it: the reader turns (x, y, z) into (x, -z, y). */
function expectPoint(point: Vector3Dd, x: number, y: number, z: number): void {
    expect(point.x()).toBeCloseTo(x, 12);
    expect(point.y()).toBeCloseTo(-z, 12);
    expect(point.z()).toBeCloseTo(y, 12);
}

/**
Five vertices with a scalar of each type before x, y and z and a list to
skip, an element to skip, and three faces between two scalars.
*/
function binary(bigEndian: boolean): Uint8Array {
    const header =
        [
            "ply",
            "format binary_" + (bigEndian ? "big" : "little") + "_endian 1.0",
            "element vertex 5",
            "property char a",
            "property uchar b",
            "property short c",
            "property ushort d",
            "property int e",
            "property uint f",
            "property float x",
            "property double y",
            "property float32 z",
            "property list uint8 int16 skipme",
            "element edge 2",
            "property int32 v1",
            "property int32 v2",
            "property list ushort float64 w",
            "element face 3",
            "property int8 g",
            "property list uchar int32 vertex_indices",
            "property uint16 h",
            "end_header",
        ].join("\n") + "\n";
    const bytes = new Uint8Array(2048);
    const data = new DataView(bytes.buffer);
    const little = !bigEndian;
    let at = 0;
    const put = (size: number, write: (offset: number) => void): void => {
        write(at);
        at += size;
    };
    bytes.set(new TextEncoder().encode(header));
    at = header.length;
    for (let i = 0; i < 5; i++) {
        put(1, (o) => data.setInt8(o, -5));
        put(1, (o) => data.setUint8(o, 250));
        put(2, (o) => data.setInt16(o, -300, little));
        put(2, (o) => data.setUint16(o, 60000, little));
        put(4, (o) => data.setInt32(o, -70000, little));
        put(4, (o) => data.setUint32(o, 4000000000, little));
        put(4, (o) => data.setFloat32(o, i, little));
        put(8, (o) => data.setFloat64(o, i * 0.5, little));
        put(4, (o) => data.setFloat32(o, -i * 0.25, little));
        put(1, (o) => data.setUint8(o, 2));
        put(2, (o) => data.setInt16(o, -1, little));
        put(2, (o) => data.setInt16(o, 2, little));
    }
    for (let i = 0; i < 2; i++) {
        put(4, (o) => data.setInt32(o, i, little));
        put(4, (o) => data.setInt32(o, i + 1, little));
        put(2, (o) => data.setUint16(o, 1, little));
        put(8, (o) => data.setFloat64(o, 3.5, little));
    }
    for (const face of [
        [0, 1, 2],
        [0, 2, 3, 4],
        [1, 2, 7],
    ]) {
        put(1, (o) => data.setInt8(o, -1));
        put(1, (o) => data.setUint8(o, face.length));
        for (const index of face) {
            put(4, (o) => data.setInt32(o, index, little));
        }
        put(2, (o) => data.setUint16(o, 65535, little));
    }
    return bytes.slice(0, at);
}

describe("ReaderPlyTest", () => {
    it("given_polygons_when_reading_then_makesFansAndDropsOutOfRangeIndices", async () => {
        // 1. Arrange
        const source = ascii(
            "ply",
            "format ascii 1.0",
            "element vertex 4",
            "property float x",
            "property float y",
            "property float z",
            "element face 2",
            "property list uchar int vertex_indices",
            "end_header",
            "0 0 0",
            "1 0 0",
            "1 1 0",
            "0 1 0",
            "4 0 1 2 3",
            "3 0 1 -1",
        );
        const requests: ReaderPlyMeshRequest["kind"][] = [];
        let terminations = 0;
        const createWorker: ReaderPlyWorkerFactory = () => ({
            async execute(request) {
                requests.push(request.kind);
                return assembleReaderPlyMeshPart(request);
            },
            terminate() {
                terminations++;
            },
        });

        // Action
        const result = await ReaderPly.importGeometry(new ByteArrayInputStream(source), createWorker);

        // Assert
        expect(requests).toEqual(["vertices", "triangles"]);
        expect(terminations).toBe(2);
        expect(result.getPointCloud().size()).toBe(4);
        expect(result.getPointCloud().get(2).z()).toBe(1);
        expect(result.getTriangleMesh()?.getTriangleIndexes()).toEqual(Int32Array.of(0, 1, 2, 0, 2, 3));
    });

    it("given_asciiWithOtherProperties_when_reading_then_usesOnlyPositionsAndIndices", async () => {
        // 1. Arrange
        const source = new TextEncoder().encode(
            "ply\r\nFORMAT ascii 1.0\r\ncomment by hand\r\n" +
                "obj_info none\r\nelement vertex 4\r\nproperty float x\r\n" +
                "property float y\r\nproperty float z\r\nproperty uchar red\r\n" +
                "property list uchar int extra\r\nelement material 1\r\n" +
                "property list uchar float data\r\nelement face 3\r\n" +
                "property uchar flags\r\nproperty list uchar int vertex_index\r\n" +
                "property list uchar float texcoord\r\nEND_HEADER\r\n" +
                "0 0 0 255 2 7 8\r\n1 0 0 1 0\r\n1 1 0 2 1 9\r\n0 1\r\n" +
                "2 0.5 0.25\r\n" +
                "1 4 0 1 2 3 2 0.1 0.2\r\n7 3 0 1 9\r\n1 2 2 3\r\n",
        );

        // Action
        const result = await read(source);

        // Assert
        expect(result.getPointCloud().size()).toBe(4);
        expectPoint(result.getPointCloud().get(2), 1, 1, 0);
        expectPoint(result.getPointCloud().get(3), 0, 1, 0);
        const mesh = result.getTriangleMesh()!;
        expect(mesh.getTriangleIndexes()).toEqual(Int32Array.of(0, 1, 2, 0, 2, 3));
        expect(mesh.getName()).toBe("PLY mesh");
        expect(mesh.getVertexNormals()).toHaveLength(12);
        expect(mesh.getMaterialRanges()).toEqual([[0, 0]]);
    });

    it("given_binaryFiles_when_reading_then_decodesEachTypeInBothByteOrders", async () => {
        for (const bigEndian of [false, true]) {
            // 1. Arrange
            const source = binary(bigEndian);

            // Action
            const result = await read(source);

            // Assert
            expect(result.getPointCloud().size()).toBe(5);
            for (let i = 0; i < 5; i++) {
                expectPoint(result.getPointCloud().get(i), i, i * 0.5, -i * 0.25);
            }
            expect(result.getTriangleMesh()?.getTriangleIndexes()).toEqual(Int32Array.of(0, 1, 2, 0, 2, 3, 0, 3, 4));
        }
    });

    it("given_noUsableFaces_when_reading_then_hasOnlyThePointCloud", async () => {
        // 1. Arrange
        const points = ascii(
            "ply",
            "format ascii 1.0",
            "element vertex 2",
            "property float x",
            "property float y",
            "property float z",
            "end_header",
            "1 2 3",
            "4 5 6",
        );
        const outOfRange = ascii(
            "ply",
            "format ascii 1.0",
            "element vertex 3",
            "property float x",
            "property float y",
            "property float z",
            "element face 1",
            "property list uchar int vertex_indices",
            "end_header",
            "0 0 0",
            "1 0 0",
            "0 1 0",
            "3 0 1 5",
        );

        // Action
        const pointsResult = await read(points);
        const outOfRangeResult = await read(outOfRange);

        // Assert
        expect(pointsResult.getPointCloud().size()).toBe(2);
        expectPoint(pointsResult.getPointCloud().get(1), 4, 5, 6);
        expect(pointsResult.getTriangleMesh()).toBeNull();
        expect(outOfRangeResult.getPointCloud().size()).toBe(3);
        expect(outOfRangeResult.getTriangleMesh()).toBeNull();
    });

    it("given_fileWithoutFaces_when_importingTheEnvironment_then_addsNoBody", async () => {
        // 1. Arrange
        const source = ascii("ply", "format ascii 1.0", "element vertex 1", "property float x", "end_header", "1");
        const scene = new SimpleScene();

        // Action
        await ReaderPly.importEnvironment(new ByteArrayInputStream(source), scene, inThread);

        // Assert
        expect(scene.getSimpleBodies().isEmpty()).toBe(true);
    });

    it("given_brokenStreams_when_reading_then_throws", async () => {
        // 1. Arrange
        const full = binary(false);
        const streams = [
            ascii("solid"),
            new Uint8Array(0),
            ascii("ply", "format utf8 1.0", "end_header"),
            ascii("ply", "format ascii 1.0", "element vertex 1"),
            ascii("ply", "format"),
            ascii("ply", "element vertex"),
            ascii("ply", "element vertex 1", "property float"),
            ascii("ply", "element face 1", "property list uchar vertex_indices"),
            ascii("ply", "format ascii 1.0", "element vertex 2", "property float x", "end_header", "1"),
            full.slice(0, full.length - 1),
            ascii("ply", "format binary_little_endian 1.0", "element vertex 1", "property half x", "end_header", "12"),
        ];
        const types = [
            IllegalArgumentException,
            IllegalArgumentException,
            IllegalArgumentException,
            IOException,
            IOException,
            IOException,
            IOException,
            IOException,
            IOException,
            IOException,
            IOException,
        ];
        const problems = [
            "not a PLY",
            "not a PLY",
            "unsupported PLY format",
            "before end_header",
            "malformed",
            "malformed",
            "malformed",
            "malformed",
            "ends before its data",
            "ends before its data",
            '"half" is not supported',
        ];

        for (let i = 0; i < streams.length; i++) {
            // Action
            const error = await thrown(() => read(streams[i]!));

            // Assert
            expect(error, problems[i]).toBeInstanceOf(types[i]!);
            expect(error.message, problems[i]).toContain(problems[i]);
        }
    });
});
