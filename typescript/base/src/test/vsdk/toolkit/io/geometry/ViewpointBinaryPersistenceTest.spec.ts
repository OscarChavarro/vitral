// Port of java/base/src/test/vsdk/toolkit/io/geometry/ViewpointBinaryPersistenceTest.java
import { describe, expect, it } from "vitest";
import { ByteArrayInputStream } from "java/io/ByteArrayInputStream.js";
import { IOException } from "java/io/IOException.js";
import type { QuadMesh } from "vsdk/toolkit/environment/geometry/surface/QuadMesh.js";
import { SimpleScene } from "vsdk/toolkit/environment/scene/SimpleScene.js";
import { ViewpointBinaryPersistence } from "vsdk/toolkit/io/geometry/ViewpointBinaryPersistence.js";

/** The exception that the action throws. */
function thrown(action: () => unknown): Error {
    try {
        action();
    } catch (e) {
        return e as Error;
    }
    throw new Error("No exception was thrown");
}

/** Big endian integers and floats. */
function stream(header: number[], floats: number[], quads: number[]): Uint8Array {
    const bytes = new Uint8Array(4 * (header.length + floats.length + quads.length));
    const view = new DataView(bytes.buffer);
    let at = 0;

    for (const value of header) {
        view.setInt32(at, value);
        at += 4;
    }
    for (const value of floats) {
        view.setFloat32(at, value);
        at += 4;
    }
    for (const value of quads) {
        view.setInt32(at, value);
        at += 4;
    }
    return bytes;
}

/** Two quads over six vertices i at (i, 2i, 0) with normal z. */
function geometry(version: number, primitiveType: number): Uint8Array {
    const floats = new Array<number>(36).fill(0);
    for (let i = 0; i < 6; i++) {
        floats[3 * i] = i;
        floats[3 * i + 1] = 2 * i;
        floats[18 + 3 * i + 2] = 1;
    }
    return stream([version, primitiveType, 2, 8, 6], floats, [1, 2, 3, 4, 3, 4, 5, 6]);
}

/** Vertex i has the color (i / 10, 0.5, 1) and a fourth value 9. */
function colors(): Uint8Array {
    const floats: number[] = [];
    for (let i = 0; i < 6; i++) {
        floats.push(i / 10.0, 0.5, 1, 9);
    }
    return stream([], floats, []);
}

function importStreams(geometryBytes: Uint8Array, colorBytes: Uint8Array): SimpleScene {
    const scene = new SimpleScene();

    ViewpointBinaryPersistence.importViewpointPolygonBinary(
        new ByteArrayInputStream(geometryBytes),
        new ByteArrayInputStream(colorBytes),
        scene,
    );
    return scene;
}

describe("ViewpointBinaryPersistenceTest", () => {
    it("given_quadMeshStreams_when_importing_then_addsItsBody", () => {
        // 1. Arrange
        const geometryBytes = geometry(0, 7);
        const colorBytes = colors();

        // Action
        const scene = importStreams(geometryBytes, colorBytes);

        // Assert
        expect(scene.getSimpleBodies().size()).toBe(1);
        const mesh = scene.getSimpleBodies().get(0).getGeometry() as QuadMesh;
        expect(Array.from(mesh.getQuadIndices()!)).toEqual([0, 1, 2, 3, 2, 3, 4, 5]);
        expect(Array.from(mesh.getVertexPositions()!.subarray(3, 6))).toEqual([1, 2, 0]);
        expect(mesh.getVertexNormals()![17]).toBe(1.0);
        expect(Array.from(mesh.getVertexColors()!.subarray(15, 18))).toEqual([0.5, 0.5, 1]);
        expect(scene.getSimpleBodies().get(0).getMaterial()!.isDoubleSided()).toBe(true);
    });

    it("given_wrongStreams_when_importing_then_throws", () => {
        // 1. Arrange
        const geometryBytes = geometry(0, 7);
        const colorBytes = colors();
        const cases = [
            [geometry(1, 7), colorBytes],
            [geometry(0, 3), colorBytes],
            [geometryBytes.slice(0, geometryBytes.length - 2), colorBytes],
            [geometryBytes, colorBytes.slice(0, colorBytes.length - 4)],
        ];
        const problems = ["version 1 is not supported", "primitive type 3 is not supported", null, null];

        cases.forEach((streams, i) => {
            // Action
            const error = thrown(() => importStreams(streams[0]!, streams[1]!));

            // Assert
            expect(error, "case " + i).toBeInstanceOf(IOException);
            if (problems[i] !== null) {
                expect(error.message, "case " + i).toContain(problems[i]);
            }
        });
    });
});
