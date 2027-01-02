// Port of java/base/src/test/vsdk/toolkit/render/Md2FrameBuilderTest.java
import { describe, expect, it } from "vitest";
import { Md2Mesh } from "vsdk/toolkit/environment/geometry/surface/Md2Mesh.js";
import { QuantizedVertexNormals } from "vsdk/toolkit/environment/geometry/surface/QuantizedVertexNormals.js";
import { Md2FrameBuilder } from "vsdk/toolkit/render/Md2FrameBuilder.js";

const EPS = Math.fround(1.0e-6);

function createMesh(): Md2Mesh {
    const mesh = new Md2Mesh();

    mesh.getFrameNames().push("run1");
    mesh.getFrameNames().push("run2");
    mesh.getFrameVertices().push(new Float32Array([0, 0, 0, 1, 0, 0, 0, 1, 0]));
    mesh.getFrameVertices().push(new Float32Array([2, 0, 0, 3, 0, 0, 2, 1, 0]));
    mesh.getFrameNormalIndices().push(new Int16Array([0, 0, 0]));
    mesh.getFrameNormalIndices().push(new Int16Array([2, 2, 2]));
    mesh.setNumTriangles(1);
    mesh.setTriangles([
        [0, 1, 2],
        [0, 1, 2],
    ]);
    mesh.setTexCoords(new Float32Array([0, 0, 1, 0, 0, Math.fround(0.25)]));
    mesh.setFrameTimeSeg(Math.fround(0.25));
    return mesh;
}

function expectNear(actual: number, expected: number): void {
    expect(Math.abs(actual - expected)).toBeLessThanOrEqual(EPS);
}

/**
Exercises the poses of an animated MD2 model: one triangle, and one
animation of two key frames where the triangle moves 2 units along x.
*/
describe("Md2FrameBuilderTest", () => {
    it("given_halfwayBetweenFrames_when_built_then_positionsAndNormalsAreInterpolated", () => {
        // 1. Arrange
        const mesh = createMesh();

        mesh.setElapsedTimeSeg(Math.fround(0.125));

        // Action
        const frame = Md2FrameBuilder.buildFrame(mesh)!;

        // Assert
        expect(frame.getVertexCount()).toBe(3);
        expectNear(frame.getPositions()[0]!, 1.0);
        expectNear(frame.getPositions()[3]!, 2.0);
        const expected = Math.fround(
            Math.fround(
                Math.fround(QuantizedVertexNormals.get(0).z()) + Math.fround(QuantizedVertexNormals.get(2).z()),
            ) / 2,
        );
        expectNear(frame.getNormals()[2]!, expected);
        // The texture coordinate v is flipped
        expectNear(frame.getUvs()[5]!, 0.75);
    });

    it("given_lastFrameOfTheAnimation_when_framesSelected_then_itLoopsToTheFirst", () => {
        // 1. Arrange
        const mesh = createMesh();

        mesh.setElapsedTimeSeg(Math.fround(Math.fround(0.25) * Math.fround(1.5)));

        // Action
        const selection = Md2FrameBuilder.selectFrames(mesh);

        // Assert
        expect(selection[0]).toBe(1.0);
        expect(selection[1]).toBe(0.0);
        expectNear(selection[2]!, 0.5);
    });

    it("given_stripsAndFans_when_built_then_theyAreTurnedToTriangles", () => {
        // 1. Arrange
        const mesh = createMesh();

        mesh.getGlCmdVertIndexStrip().push(new Int32Array([0, 1, 2, 0]));
        mesh.getGlCmdTexCoordsStrip().push(new Float32Array([0, 0, 1, 0, 0, 1, 0, 0]));
        mesh.getGlCmdVertIndexFan().push(new Int32Array([2, 0, 1]));
        mesh.getGlCmdTexCoordsFan().push(new Float32Array([0, 1, 0, 0, 1, 0]));

        // Action
        const frame = Md2FrameBuilder.buildFrame(mesh)!;

        // Assert
        // A strip of 4 vertices makes 2 triangles, a fan of 3 makes 1
        expect(frame.getVertexCount()).toBe(9);
        // The second triangle of the strip is turned around: 2, 1, 0
        expectNear(frame.getPositions()[3 * 3 + 1]!, 1.0);
        expectNear(frame.getPositions()[4 * 3]!, 1.0);
        // The fan starts at its center, vertex 2
        expectNear(frame.getPositions()[6 * 3 + 1]!, 1.0);
    });

    it("given_meshWithoutFrames_when_built_then_isNull", () => {
        // 1. Arrange
        const mesh = new Md2Mesh();

        // Action
        const frame = Md2FrameBuilder.buildFrame(mesh);

        // Assert
        expect(frame).toBeNull();
    });
});
