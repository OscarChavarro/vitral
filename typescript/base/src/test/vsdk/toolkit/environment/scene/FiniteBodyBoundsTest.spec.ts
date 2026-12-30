// Port of java/base/src/test/vsdk/toolkit/environment/scene/FiniteBodyBoundsTest.java
import { describe, it } from "vitest";
import { expectEq, expectGt, expectNear, expectTrue } from "../../GTestAssertions.js";
import { VSDK } from "vsdk/toolkit/common/VSDK.js";
import { Matrix4x4d } from "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import type { Geometry } from "vsdk/toolkit/environment/geometry/Geometry.js";
import { RayQueryWorkspace } from "vsdk/toolkit/environment/geometry/RayQueryWorkspace.js";
import { ParametricCurve } from "vsdk/toolkit/environment/geometry/curve/ParametricCurve.js";
import { GeometryBounds } from "vsdk/toolkit/environment/geometry/element/GeometryBounds.js";
import { Ray } from "vsdk/toolkit/environment/geometry/element/Ray.js";
import { RayHit } from "vsdk/toolkit/environment/geometry/element/RayHit.js";
import { FunctionalExplicitSurface } from "vsdk/toolkit/environment/geometry/surface/FunctionalExplicitSurface.js";
import { ParametricBiCubicPatch } from "vsdk/toolkit/environment/geometry/surface/ParametricBiCubicPatch.js";
import { TriangleStripMesh } from "vsdk/toolkit/environment/geometry/surface/TriangleStripMesh.js";
import { Polygon2D } from "vsdk/toolkit/environment/geometry/surface/polygon/Polygon2D.js";
import { Arrow } from "vsdk/toolkit/environment/geometry/volume/Arrow.js";
import { VoxelVolume } from "vsdk/toolkit/environment/geometry/volume/VoxelVolume.js";
import { Vertex } from "vsdk/toolkit/environment/geometry/element/Vertex.js";
import { Double } from "java/lang/Double.js";
import { Math as JavaMath } from "java/lang/Math.js";
import { QuadMesh } from "vsdk/toolkit/environment/geometry/surface/QuadMesh.js";
import { TriangleMeshGroup } from "vsdk/toolkit/environment/geometry/surface/TriangleMeshGroup.js";
import { Box } from "vsdk/toolkit/environment/geometry/volume/Box.js";
import { Torus } from "vsdk/toolkit/environment/geometry/volume/Torus.js";
import { PolyhedralBoundedSolid } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.js";
import { SimpleMaterial } from "vsdk/toolkit/environment/material/SimpleMaterial.js";
import { PreparedSimpleScene } from "vsdk/toolkit/environment/scene/PreparedSimpleScene.js";
import { SceneIndexMethod } from "vsdk/toolkit/environment/scene/SceneIndexMethod.js";
import { SimpleBody } from "vsdk/toolkit/environment/scene/SimpleBody.js";
import { SimpleScene } from "vsdk/toolkit/environment/scene/SimpleScene.js";

/*
The finite geometries whose box is not that of a simpler one: a scene puts
their bodies in its hierarchy, and not with the infinite ones.
*/

/** Two unit quads at `x`, and a vertex that no quad uses */
function buildCorner(x: number): QuadMesh {
    const positions = [0, 0, 0, 1, 0, 0, 1, 1, 0, 0, 1, 0, 0, 0, 1, 0, 1, 1, 9, 9, 9];
    const mesh = new QuadMesh();
    mesh.initVertexPositionsArray(7);
    for (let i = 0; i < 21; i++) {
        mesh.getVertexPositions()![i] = positions[i]! + (i % 3 === 0 ? x : 0);
    }
    mesh.initQuadArrays(2);
    mesh.setQuadAt(0, 0, 1, 2, 3);
    mesh.setQuadAt(1, 0, 3, 5, 4);
    return mesh;
}

function kindOf(geometry: Geometry): GeometryBounds.Kind {
    const bounds = new GeometryBounds();
    geometry.getBounds(bounds);
    return bounds.getKind();
}

function expectBox(geometry: Geometry, minimum: Vector3Dd, maximum: Vector3Dd): void {
    const bounds = new GeometryBounds();
    geometry.getBounds(bounds);
    expectTrue(bounds.getKind() === GeometryBounds.Kind.Finite);
    expectNear(0, Vector3Dd.distance(minimum, bounds.getMinimum()), 1e-12);
    expectNear(0, Vector3Dd.distance(maximum, bounds.getMaximum()), 1e-12);
}

function addBody(scene: SimpleScene, geometry: Geometry, x: number): void {
    const body = new SimpleBody();
    body.setGeometry(geometry);
    body.setPosition(new Vector3Dd(x, 0, 0));
    body.setRotation(new Matrix4x4d());
    body.setRotationInverse(new Matrix4x4d());
    body.setMaterial(new SimpleMaterial());
    scene.addBody(body);
}

/**
The hierarchy has all the bodies, and gives the hits of the tests of all of
them; each of the first `bodiesToHit` gets some
*/
function expectSameHits(scene: SimpleScene, bodiesToHit: number): void {
    const linear = new PreparedSimpleScene(scene.getSimpleBodies());
    const tree = new PreparedSimpleScene(scene.getSimpleBodies(), SceneIndexMethod.WALD2007_BINNED_SAH);
    const workspace = new RayQueryWorkspace();
    const candidate = new RayHit(RayHit.DETAIL_NONE, false);
    const hits = [0, 0, 0, 0, 0, 0, 0];

    for (let i = 0; i < 60; i++) {
        for (let j = 0; j < 12; j++) {
            const ray = new Ray(new Vector3Dd(5, -8, 10), new Vector3Dd(-7 + 0.21 * i, 6.53 + 0.27 * j, -10));
            const a = new RayHit(RayHit.DETAIL_NONE, false);
            const b = new RayHit(RayHit.DETAIL_NONE, false);
            const foundA = linear.closestHit(ray, VSDK.EPSILON, a, candidate, workspace);
            const foundB = tree.closestHit(ray, VSDK.EPSILON, b, candidate, workspace);

            expectEq(foundA, foundB);
            if (foundA) {
                hits[a.getInstanceIndex()]!++;
                expectEq(a.getInstanceIndex(), b.getInstanceIndex());
                expectEq(a.getHitDistance(), b.getHitDistance());
            }
        }
    }
    expectEq(0, tree.getScene().getUnboundedPrimitives().size());
    for (let i = 0; i < bodiesToHit; i++) {
        expectGt(hits[i]!, 0);
    }
}

function buildStrips(lastX: number): TriangleStripMesh {
    const mesh = new TriangleStripMesh();
    mesh.setVertexes([
        new Vertex(new Vector3Dd(0, 0, 0)),
        new Vertex(new Vector3Dd(1, 0, 0)),
        new Vertex(new Vector3Dd(0, 1, 0.5)),
        new Vertex(new Vector3Dd(lastX, 1, 0)),
        new Vertex(new Vector3Dd(9, 9, 9)),
    ]);
    // The second strip has a wrong index, and the third one no triangle
    mesh.setStrips([
        [0, 1, 2, 3],
        [0, 1, 7],
        [4, 0],
    ]);
    return mesh;
}

function buildDome(height: number): ParametricBiCubicPatch {
    const points: Vector3Dd[][] = [[], [], [], []];
    for (let i = 0; i < 4; i++) {
        for (let j = 0; j < 4; j++) {
            const inner = (i === 1 || i === 2) && (j === 1 || j === 2);
            points[i]![j] = new Vector3Dd(i / 3.0, j / 3.0, inner ? height : 0);
        }
    }
    const patch = new ParametricBiCubicPatch();
    patch.buildBezierPatch(points);
    return patch;
}

function buildVoxels(): VoxelVolume {
    const volume = new VoxelVolume();
    volume.init(2, 2, 2);
    for (let i = 0; i < 8; i++) {
        volume.putVoxel(i % 2, JavaMath.floor(i / 2) % 2, JavaMath.floor(i / 4), 200);
    }
    return volume;
}

/** A Bezier arch of height 3/4, and a straight segment in another piece */
function buildCurve(lastX: number): ParametricCurve {
    const curve = new ParametricCurve();
    curve.addPoint([new Vector3Dd(0, 0, 0), new Vector3Dd(0, 0, 0), new Vector3Dd(0, 0, 1)], ParametricCurve.BEZIER);
    curve.addPoint([new Vector3Dd(1, 0, 0), new Vector3Dd(1, 0, 1), new Vector3Dd(1, 0, 0)], ParametricCurve.BEZIER);
    curve.addPoint([], ParametricCurve.BREAK);
    curve.addPoint([new Vector3Dd(0, 2, 0)], ParametricCurve.CORNER);
    curve.addPoint([new Vector3Dd(lastX, 3, 0)], ParametricCurve.CORNER);
    return curve;
}

describe("FiniteBodyBoundsTest", () => {
    it("given_aTorus_when_askingItsBounds_then_theyEncloseItsTube", () => {
        expectBox(new Torus(1.0, 0.25), new Vector3Dd(-1.25, -1.25, -0.25), new Vector3Dd(1.25, 1.25, 0.25));
    });

    it("given_aPolyhedralSolid_when_askingItsBounds_then_theyEncloseItsVertices", () => {
        expectBox(new Box(2, 4, 6).exportToPolyhedralBoundedSolid(), new Vector3Dd(-1, -2, -3), new Vector3Dd(1, 2, 3));
        expectTrue(kindOf(new PolyhedralBoundedSolid()) === GeometryBounds.Kind.Empty);
    });

    it("given_aQuadMesh_when_askingItsBounds_then_theyEncloseItsQuads", () => {
        // 1. Arrange
        const wrong = buildCorner(0);

        // Action
        wrong.setQuadAt(1, 0, 3, 5, 7);

        // Assert
        expectBox(buildCorner(0), new Vector3Dd(0, 0, 0), new Vector3Dd(1, 1, 1));
        expectTrue(kindOf(new QuadMesh()) === GeometryBounds.Kind.Empty);
        expectTrue(kindOf(wrong) === GeometryBounds.Kind.Indeterminate);
    });

    it("given_aGroupOfMeshes_when_askingItsBounds_then_theyEncloseAllOfThem", () => {
        // 1. Arrange
        const group = buildCorner(0).exportToTriangleMeshGroup();
        const other = buildCorner(5).exportToTriangleMeshGroup();

        // Action
        group.addMesh(other.getMeshAt(0));

        // Assert
        expectBox(group, new Vector3Dd(0, 0, 0), new Vector3Dd(6, 1, 1));
        expectTrue(kindOf(new TriangleMeshGroup()) === GeometryBounds.Kind.Empty);
    });

    it("given_aSceneOfFiniteBodies_when_prepared_then_allAreInTheHierarchyWithTheSameHits", () => {
        // 1. Arrange
        const scene = new SimpleScene();
        addBody(scene, new Torus(1.0, 0.25), 0);
        addBody(scene, new Box(2, 2, 2).exportToPolyhedralBoundedSolid(), 3);
        addBody(scene, buildCorner(0), 6);
        addBody(scene, buildCorner(0).exportToTriangleMeshGroup(), 9);

        // Action, Assert
        expectSameHits(scene, 4);
    });

    it("given_anArrow_when_askingItsBounds_then_theyEncloseItsBaseAndItsHead", () => {
        expectBox(new Arrow(1.0, 0.5, 0.1, 0.25), new Vector3Dd(-0.25, -0.25, 0), new Vector3Dd(0.25, 0.25, 1.5));
    });

    it("given_aVoxelVolume_when_askingItsBounds_then_theyAreItsCube", () => {
        expectBox(buildVoxels(), new Vector3Dd(-1, -1, -1), new Vector3Dd(1, 1, 1));
    });

    it("given_aBicubicPatch_when_askingItsBounds_then_theyEncloseItsControlNet", () => {
        expectBox(buildDome(1.2), new Vector3Dd(0, 0, 0), new Vector3Dd(1, 1, 1.2));
        expectTrue(kindOf(new ParametricBiCubicPatch()) === GeometryBounds.Kind.Empty);
        expectTrue(kindOf(buildDome(Double.NaN)) === GeometryBounds.Kind.Indeterminate);
    });

    it("given_aStripMesh_when_askingItsBounds_then_theyEncloseItsStrips", () => {
        expectBox(buildStrips(1), new Vector3Dd(0, 0, 0), new Vector3Dd(1, 1, 0.5));
        expectTrue(kindOf(new TriangleStripMesh()) === GeometryBounds.Kind.Empty);
        expectTrue(kindOf(buildStrips(Double.NaN)) === GeometryBounds.Kind.Indeterminate);
    });

    it("given_anExplicitSurface_when_askingItsBounds_then_theyEncloseItsTessellation", () => {
        expectBox(new FunctionalExplicitSurface("x*y"), new Vector3Dd(-1, -1, -1), new Vector3Dd(1, 1, 1));
    });

    it("given_aPolygon2D_when_askingItsBounds_then_theyEncloseItsContours", () => {
        // 1. Arrange
        const polygon = new Polygon2D();

        // Action
        polygon.addVertex(0, 0);
        polygon.addVertex(2, 0);
        polygon.addVertex(0, 1);
        polygon.nextLoop();
        polygon.addVertex(-3, 5);

        // Assert
        expectBox(polygon, new Vector3Dd(-3, 0, 0), new Vector3Dd(2, 5, 0));
        expectTrue(kindOf(new Polygon2D()) === GeometryBounds.Kind.Empty);
    });

    it("given_aCurve_when_askingItsBounds_then_theyEncloseItsPolylines", () => {
        expectBox(buildCurve(-2), new Vector3Dd(-2, 0, 0), new Vector3Dd(1, 3, 0.75));
        expectTrue(kindOf(new ParametricCurve()) === GeometryBounds.Kind.Empty);
        expectTrue(kindOf(buildCurve(Double.NaN)) === GeometryBounds.Kind.Indeterminate);
    });

    it("given_aSceneOfTheOtherFiniteBodies_when_prepared_then_allAreInTheHierarchyWithTheSameHits", () => {
        // 1. Arrange
        const scene = new SimpleScene();
        const polygon = new Polygon2D();
        polygon.addVertex(0, 0);
        polygon.addVertex(1, 1);
        addBody(scene, new Arrow(1.0, 0.5, 0.2, 0.4), 0);
        addBody(scene, buildVoxels(), 2.5);
        addBody(scene, buildStrips(1), 4.5);
        addBody(scene, new FunctionalExplicitSurface("x*y"), 7);
        addBody(scene, buildDome(1.2), 9);
        // No ray hits a `Polygon2D` or a curve
        addBody(scene, polygon, 5);
        addBody(scene, buildCurve(-2), 5);

        // Action, Assert
        expectSameHits(scene, 5);
    });
});
