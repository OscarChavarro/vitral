// Port of java/base/src/test/vsdk/toolkit/render/PolyhedralBoundedSolidShadingTest.java
import { describe, expect, it } from "vitest";
import { ColorRgb } from "vsdk/toolkit/common/color/ColorRgb.js";
import { Matrix4x4d } from "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { Box } from "vsdk/toolkit/environment/geometry/volume/Box.js";
import type { PolyhedralBoundedSolid } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.js";
import type { Light } from "vsdk/toolkit/environment/light/Light.js";
import { PointLight } from "vsdk/toolkit/environment/light/PointLight.js";
import { SimpleMaterial } from "vsdk/toolkit/environment/material/SimpleMaterial.js";
import { PolyhedralBoundedSolidShading } from "vsdk/toolkit/render/PolyhedralBoundedSolidShading.js";

const EPS = 1.0e-6;

function createCube(): PolyhedralBoundedSolid {
    return new Box(new Vector3Dd(1, 1, 1)).exportToPolyhedralBoundedSolid();
}

/** Gray material lit only by its ambient and diffuse terms */
function createMaterial(): SimpleMaterial {
    return new SimpleMaterial()
        .withAmbient(new ColorRgb(0.1, 0.1, 0.1))
        .withDiffuse(new ColorRgb(0.5, 0.5, 0.5))
        .withSpecular(new ColorRgb(0, 0, 0));
}

function createLights(): Light[] {
    const lights: Light[] = [];
    lights.push(new PointLight(new Vector3Dd(0, 0, 10), new ColorRgb(1, 1, 1)));
    return lights;
}

function expectCloseTo(actual: number, expected: number, eps: number = EPS): void {
    expect(Math.abs(actual - expected)).toBeLessThanOrEqual(eps);
}

/**
Exercises the normals and colors of the triangles of a solid, on a unit
cube centered at the origin.
*/
describe("PolyhedralBoundedSolidShadingTest", () => {
    it("given_coordinates_when_keyed_then_quantizedToMillionths", () => {
        // 1. Arrange
        const x = 0.5;

        // Action
        const key = PolyhedralBoundedSolidShading.vertexKey(x, -0.25, 1e-7);

        // Assert
        expect(key).toBe("500000,-250000,0");
    });

    it("given_cube_when_facesChecked_then_allAreShadedWithUnitNormals", () => {
        // 1. Arrange
        const solid = createCube();

        // Action
        let shaded = 0;
        for (let i = 0; i < solid.getPolygonsList().size(); i++) {
            if (PolyhedralBoundedSolidShading.isShadedFace(solid.getPolygonsList().get(i))) {
                shaded++;
                expectCloseTo(
                    PolyhedralBoundedSolidShading.calculateFaceNormal(solid.getPolygonsList().get(i)!).length(),
                    1,
                );
            }
        }

        // Assert
        expect(shaded).toBe(6);
        expect(PolyhedralBoundedSolidShading.isShadedFace(null)).toBe(false);
    });

    it("given_cube_when_smoothedNormalsBuilt_then_threeFacesPerCorner", () => {
        // 1. Arrange
        const solid = createCube();

        // Action
        const normals = PolyhedralBoundedSolidShading.buildSmoothedVertexNormals(solid);

        // Assert
        expect(normals.size).toBe(8);
        for (const n of normals.values()) {
            expect(n).toHaveLength(3);
        }
    });

    it("given_cornerNormals_when_resolvedWithThresholds_then_averagesOnlyCloseFaces", () => {
        // 1. Arrange
        const normals = PolyhedralBoundedSolidShading.buildSmoothedVertexNormals(createCube());
        const up = new Vector3Dd(0, 0, 1);

        // Action
        const sharp = PolyhedralBoundedSolidShading.resolveVertexNormal(normals, 0.5, 0.5, 0.5, up, 45);
        const smooth = PolyhedralBoundedSolidShading.resolveVertexNormal(normals, 0.5, 0.5, 0.5, up, 100);
        const flat = PolyhedralBoundedSolidShading.resolveVertexNormal(null, 0.5, 0.5, 0.5, up, 100);

        // Assert
        expectCloseTo(sharp.z(), 1);
        const c = 1 / Math.sqrt(3);
        expectCloseTo(smooth.x(), c);
        expectCloseTo(smooth.y(), c);
        expectCloseTo(smooth.z(), c);
        expect(flat).toBe(up);
    });

    it("given_pointFacingTheLight_when_flatColorEvaluated_then_ambientPlusDiffuse", () => {
        // 1. Arrange
        const material = createMaterial();
        const camera = new Vector3Dd(0, 0, 5);

        // Action
        const front = PolyhedralBoundedSolidShading.evaluateFlatColor(
            new Vector3Dd(0, 0, 0),
            new Vector3Dd(0, 0, 1),
            material,
            createLights(),
            camera,
        );
        const back = PolyhedralBoundedSolidShading.evaluateFlatColor(
            new Vector3Dd(0, 0, 0),
            new Vector3Dd(0, 0, -1),
            material,
            createLights(),
            camera,
        );

        // Assert
        expectCloseTo(front.r(), 0.6);
        expectCloseTo(back.g(), 0.6);
    });

    it("given_triangle_when_flatShaded_then_oneColorForItsThreeVertices", () => {
        // 1. Arrange
        const positions = new Float32Array([0, 0, 0, 1, 1, 0, 0, 1, 0, 1, 0, 1]);
        const normals = new Float32Array([0, 0, 1, 0, 0, 1, 0, 0, 1]);
        const identity = Matrix4x4d.identityMatrix();

        // Action
        const triangles = PolyhedralBoundedSolidShading.buildFlatShadedTriangles(
            positions,
            normals,
            identity,
            identity,
            createMaterial(),
            createLights(),
            new Vector3Dd(0, 0, 5),
        );

        // Assert
        expect(Array.from(triangles.getPositions())).toEqual([0, 0, 0, 1, 0, 0, 0, 1, 0]);
        expect(triangles.getColors()).toHaveLength(9);
        for (const c of triangles.getColors()) {
            expectCloseTo(c, 0.6, 1e-3);
        }
    });
});
