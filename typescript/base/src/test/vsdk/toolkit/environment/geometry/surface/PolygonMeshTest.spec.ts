import { describe, expect, it } from "vitest";
import { Math as JavaMath } from "java/lang/Math.js";
import { ArrayList } from "java/util/ArrayList.js";
import type { ColorRgb } from "vsdk/toolkit/common/color/ColorRgb.js";
import type { Geometry } from "vsdk/toolkit/environment/geometry/Geometry.js";
import { GeometryBounds } from "vsdk/toolkit/environment/geometry/element/GeometryBounds.js";
import { PolygonMesh } from "vsdk/toolkit/environment/geometry/surface/PolygonMesh.js";
import type { PolyhedralBoundedSolid } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.js";
import { PolyhedralBoundedSolidTopologySummary } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidTopologySummary.js";
import { PolyhedralBoundedSolidValidationEngine } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidValidationEngine.js";
import { Ray } from "vsdk/toolkit/environment/geometry/element/Ray.js";
import { RayBoundary } from "vsdk/toolkit/environment/geometry/element/RayBoundary.js";
import { RayCrossingKind } from "vsdk/toolkit/environment/geometry/element/RayCrossingKind.js";
import { RayCrossingQuery } from "vsdk/toolkit/environment/geometry/element/RayCrossingQuery.js";
import { RayCrossingSupport } from "vsdk/toolkit/environment/geometry/element/RayCrossingSupport.js";
import { RayCrossingTestCollector } from "../element/RayCrossingTestCollector.js";
import { RayFirstHitStatus } from "vsdk/toolkit/environment/geometry/element/RayFirstHitStatus.js";
import { RayHit } from "vsdk/toolkit/environment/geometry/element/RayHit.js";
import { Vector2Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector2Dd.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import type { _PolyhedralBoundedSolidFace } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.js";
import type { _PolyhedralBoundedSolidHalfEdge } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.js";

class PolygonMeshTest {
    private static points(xyz: Float64Array[], n: number): ArrayList<Vector3Dd> {
        let result: ArrayList<Vector3Dd> = new ArrayList<Vector3Dd>();
        for (let i: number = 0; i < n; i++) {
            result.add(new Vector3Dd(xyz[i]![0]!, xyz[i]![1]!, xyz[i]![2]!));
        }
        return result;
    }

    private static polygons(indexes: Int32Array, n: number): ArrayList<ArrayList<number>> {
        let result: ArrayList<ArrayList<number>> = new ArrayList<ArrayList<number>>();
        let face: ArrayList<number> = new ArrayList<number>();
        for (let i: number = 0; i < n; i++) {
            if (indexes[i]! < 0) {
                result.add(face);
                face = new ArrayList<number>();
            } else {
                face.add(indexes[i]!);
            }
        }
        return result;
    }

    private static downAt(x: number, y: number): Ray {
        return Ray.fromAffine(new Vector3Dd(x, y, 5), new Vector3Dd(0, 0, -1));
    }

    private static firstHit(geometry: Geometry, ray: Ray): number {
        let hit: RayHit = new RayHit();
        return geometry.doIntersectionFirstHit(ray, hit) ? hit.getHitDistance() : -1.0;
    }

    private static brepVolume(solid: PolyhedralBoundedSolid): number {
        let sum: number = 0;
        for (let i: number = 0; i < solid.getPolygonsList().size(); i++) {
            let face: _PolyhedralBoundedSolidFace | null = solid.getPolygonsList().get(i);
            for (let j: number = 0; j < face!.getBoundariesList().size(); j++) {
                let first: _PolyhedralBoundedSolidHalfEdge | null = face!
                    .getBoundariesList()
                    .get(j)!
                    .getBoundaryStartHalfEdge();
                let he: _PolyhedralBoundedSolidHalfEdge | null = first;
                do {
                    let a: Vector3Dd = he!.getStartingVertex().getPosition();
                    let b: Vector3Dd = he!.next()!.getStartingVertex().getPosition();
                    sum += first!.getStartingVertex().getPosition().dotProduct(a.crossProduct(b)) / 6.0;
                    he = he!.next();
                } while (he !== first);
            }
        }
        return sum;
    }

    private static readonly TOLERANCE: number = 1.0e-9;

    private static readonly L_POINTS: Float64Array[] = [
        new Float64Array([0, 0, 0]),
        new Float64Array([2, 0, 0]),
        new Float64Array([2, 0.7, 0]),
        new Float64Array([0.7, 0.7, 0]),
        new Float64Array([0.7, 2, 0]),
        new Float64Array([0, 2, 0]),
    ];

    private static readonly L_FACE: Int32Array = new Int32Array([0, 1, 2, 3, 4, 5, -1]);

    private static readonly CUBE_POINTS: Float64Array[] = [
        new Float64Array([0, 0, 0]),
        new Float64Array([1, 0, 0]),
        new Float64Array([1, 1, 0]),
        new Float64Array([0, 1, 0]),
        new Float64Array([0, 0, 1]),
        new Float64Array([1, 0, 1]),
        new Float64Array([1, 1, 1]),
        new Float64Array([0, 1, 1]),
    ];

    private static readonly CUBE_FACES: Int32Array = new Int32Array([
        0, 3, 2, 1, -1, 4, 5, 6, 7, -1, 0, 1, 5, 4, -1, 1, 2, 6, 5, -1, 2, 3, 7, 6, -1, 3, 0, 4, 7, -1,
    ]);

    public AConcaveFaceIsHitOnlyInside(): void {
        // 1. Arrange
        let mesh: PolygonMesh = new PolygonMesh(
            PolygonMeshTest.points(PolygonMeshTest.L_POINTS, 6),
            PolygonMeshTest.polygons(PolygonMeshTest.L_FACE, 7),
        );

        // Action
        let inArm: number = PolygonMeshTest.firstHit(mesh, PolygonMeshTest.downAt(1.5, 0.3));
        let inNotch: number = PolygonMeshTest.firstHit(mesh, PolygonMeshTest.downAt(1.5, 1.5));
        let onBorder: number = PolygonMeshTest.firstHit(mesh, PolygonMeshTest.downAt(0.7, 1.5));
        let outside: number = PolygonMeshTest.firstHit(mesh, PolygonMeshTest.downAt(-0.1, 1));

        // Assert
        expect(mesh.isValid()).toBe(true);
        expect(mesh.getFaceCount()).toEqual(1);
        expect(Math.trunc(mesh.getFace(0).size())).toEqual(6);
        expect(JavaMath.abs(inArm - 5.0)).toBeLessThanOrEqual(PolygonMeshTest.TOLERANCE);
        expect(inNotch).toEqual(-1.0);
        expect(JavaMath.abs(onBorder - 5.0)).toBeLessThanOrEqual(PolygonMeshTest.TOLERANCE);
        expect(outside).toEqual(-1.0);
    }

    public MeanValueCoordinatesInterpolateLinearAttributesExactly(): void {
        // 1. Arrange
        // u = x / 2 and v = y / 2, a linear function, on the concave hexagon;
        // the normals lean along x linearly
        let positions: ArrayList<Vector3Dd> = PolygonMeshTest.points(PolygonMeshTest.L_POINTS, 6);
        let uvs: ArrayList<Vector2Dd> = new ArrayList<Vector2Dd>();
        let normals: ArrayList<Vector3Dd> = new ArrayList<Vector3Dd>();
        for (let i: number = 0; i < 6; i++) {
            uvs.add(new Vector2Dd(PolygonMeshTest.L_POINTS[i]![0]! / 2, PolygonMeshTest.L_POINTS[i]![1]! / 2));
            normals.add(new Vector3Dd(PolygonMeshTest.L_POINTS[i]![0]! - 1, 0, 1));
        }
        let mesh: PolygonMesh = new PolygonMesh(
            positions,
            PolygonMeshTest.polygons(PolygonMeshTest.L_FACE, 7),
            normals,
            new ArrayList<ColorRgb>(),
            uvs,
            false,
            true,
            0.5,
        );
        let hit: RayHit = new RayHit(RayHit.DETAIL_POINT | RayHit.DETAIL_NORMAL | RayHit.DETAIL_UV, false);
        let boundary: RayBoundary = new RayBoundary();

        // Action
        let status: RayFirstHitStatus = mesh.queryFirstHit(
            PolygonMeshTest.downAt(0.3, 1.6),
            new RayCrossingQuery(0, 10),
            hit,
            boundary,
        );

        // Assert
        expect(status).toEqual(RayFirstHitStatus.Hit);
        expect(boundary.getSurfaceIndex()).toEqual(0);
        expect(JavaMath.abs(hit.getU() - 0.15)).toBeLessThanOrEqual(PolygonMeshTest.TOLERANCE);
        expect(JavaMath.abs(hit.getV() - 0.8)).toBeLessThanOrEqual(PolygonMeshTest.TOLERANCE);
        expect(
            JavaMath.abs(
                hit
                    .getNormal()
                    .subtract(new Vector3Dd(-0.7, 0, 1).normalized())
                    .length() - 0.0,
            ),
        ).toBeLessThanOrEqual(PolygonMeshTest.TOLERANCE);
        expect(mesh.isConvex()).toBe(false);
        expect(mesh.isSolid()).toBe(true);
        expect(mesh.getCreaseAngle()).toEqual(0.5);

        // Action
        let detail: RayHit = new RayHit(RayHit.DETAIL_UV, false);
        let status2: RayFirstHitStatus = mesh.querySurfaceDetail(PolygonMeshTest.downAt(0.3, 1.6), boundary, detail);

        // Assert
        expect(status2).toEqual(RayFirstHitStatus.Hit);
        expect(JavaMath.abs(detail.getU() - 0.15)).toBeLessThanOrEqual(PolygonMeshTest.TOLERANCE);
    }

    public EmitsEveryFaceCrossedInOrder(): void {
        // 1. Arrange
        let cube: PolygonMesh = new PolygonMesh(
            PolygonMeshTest.points(PolygonMeshTest.CUBE_POINTS, 8),
            PolygonMeshTest.polygons(PolygonMeshTest.CUBE_FACES, 30),
        );
        let crossings: RayCrossingTestCollector = new RayCrossingTestCollector();

        // Action
        let support: RayCrossingSupport = cube.emitRayCrossings(
            PolygonMeshTest.downAt(0.5, 0.25),
            new RayCrossingQuery(0, 10),
            crossings,
        );

        // Assert
        expect(support).toEqual(RayCrossingSupport.Supported);
        expect(crossings.roots.size()).toEqual(2);
        expect(JavaMath.abs(crossings.roots.get(0) - 4.0)).toBeLessThanOrEqual(PolygonMeshTest.TOLERANCE);
        expect(JavaMath.abs(crossings.roots.get(1) - 5.0)).toBeLessThanOrEqual(PolygonMeshTest.TOLERANCE);
        expect(crossings.surfaceIndices.get(0)).toEqual(1);
        expect(crossings.surfaceIndices.get(1)).toEqual(0);
        expect(crossings.kinds.get(0)).toEqual(RayCrossingKind.Unclassified);
    }

    public AClosedMeshExportsTheSolidItBounds(): void {
        // 1. Arrange
        let cube: PolygonMesh = new PolygonMesh(
            PolygonMeshTest.points(PolygonMeshTest.CUBE_POINTS, 8),
            PolygonMeshTest.polygons(PolygonMeshTest.CUBE_FACES, 30),
        );

        // Action
        let solid: PolyhedralBoundedSolid | null = cube.exportToPolyhedralBoundedSolid();

        // Assert
        expect(solid).not.toBeNull();
        expect(PolyhedralBoundedSolidValidationEngine.validateIntermediate(solid!, false)).toBe(true);
        expect(solid!.getPolygonsList().size()).toEqual(6);
        expect(JavaMath.abs(PolygonMeshTest.brepVolume(solid!) - 1.0)).toBeLessThanOrEqual(PolygonMeshTest.TOLERANCE);
    }

    public AnOpenMeshExportsALaminaWithItsChordsSplitOnTheBack(): void {
        // 1. Arrange
        // Two triangles sharing the chord 0-2 (both ends on the border), and a
        // pentagon with a quadrilateral and a triangle around an inner vertex 6
        let squarePoints: Float64Array[] = [
            new Float64Array([0, 0, 0]),
            new Float64Array([2, 0, 0]),
            new Float64Array([2, 2, 0]),
            new Float64Array([0, 2, 0]),
        ];
        let squareFaces: Int32Array = new Int32Array([0, 1, 2, -1, 0, 2, 3, -1]);
        let fanPoints: Float64Array[] = [
            new Float64Array([0, 0, 0]),
            new Float64Array([2, 0, 0]),
            new Float64Array([3, 1, 0]),
            new Float64Array([2, 2, 0]),
            new Float64Array([0, 2, 0]),
            new Float64Array([-1, 1, 0]),
            new Float64Array([1, 1, 0]),
        ];
        let fanFaces: Int32Array = new Int32Array([0, 1, 2, 3, 6, -1, 3, 4, 5, 6, -1, 5, 0, 6, -1]);
        let square: PolygonMesh = new PolygonMesh(
            PolygonMeshTest.points(squarePoints, 4),
            PolygonMeshTest.polygons(squareFaces, 8),
        );
        let fan: PolygonMesh = new PolygonMesh(
            PolygonMeshTest.points(fanPoints, 7),
            PolygonMeshTest.polygons(fanFaces, fanFaces.length),
        );

        // Action
        let squareSolid: PolyhedralBoundedSolid | null = square.exportToPolyhedralBoundedSolid();
        let fanSolid: PolyhedralBoundedSolid | null = fan.exportToPolyhedralBoundedSolid();

        // Assert
        expect(squareSolid).not.toBeNull();
        expect(PolyhedralBoundedSolidValidationEngine.validateIntermediate(squareSolid!, false)).toBe(true);
        let summary: PolyhedralBoundedSolidTopologySummary = PolyhedralBoundedSolidTopologySummary.from(squareSolid);
        expect(summary.getShellCount()).toEqual(1);
        expect(summary.getFaceCount()).toEqual(4);
        // The 4 corners are shared; the back chord has its middle vertex
        expect(summary.getVertexCount()).toEqual(5);
        expect(JavaMath.abs(PolygonMeshTest.brepVolume(squareSolid!) - 0.0)).toBeLessThanOrEqual(
            PolygonMeshTest.TOLERANCE,
        );
        expect(
            JavaMath.abs(
                PolygonMeshTest.firstHit(square, PolygonMeshTest.downAt(1.5, 0.5)) -
                    PolygonMeshTest.firstHit(squareSolid!, PolygonMeshTest.downAt(1.5, 0.5)),
            ),
        ).toBeLessThanOrEqual(PolygonMeshTest.TOLERANCE);

        expect(fanSolid).not.toBeNull();
        expect(PolyhedralBoundedSolidValidationEngine.validateIntermediate(fanSolid!, false)).toBe(true);
        summary = PolyhedralBoundedSolidTopologySummary.from(fanSolid);
        expect(summary.getFaceCount()).toEqual(6);
        // 6 border vertices shared, the inner one copied
        expect(summary.getVertexCount()).toEqual(8);
        expect(JavaMath.abs(PolygonMeshTest.brepVolume(fanSolid!) - 0.0)).toBeLessThanOrEqual(
            PolygonMeshTest.TOLERANCE,
        );
    }

    public InvalidAndNonManifoldMeshesAreReported(): void {
        // 1. Arrange
        let outOfRange: Int32Array = new Int32Array([0, 1, 9, -1, 0]);
        let fin: Int32Array = new Int32Array([0, 1, 2, -1, 1, 0, 3, -1, 0, 1, 4, -1]);
        let finPoints: Float64Array[] = [
            new Float64Array([0, 0, 0]),
            new Float64Array([1, 0, 0]),
            new Float64Array([0, 1, 0]),
            new Float64Array([0, -1, 0]),
            new Float64Array([0, 0, 1]),
        ];
        let invalid: PolygonMesh = new PolygonMesh(
            PolygonMeshTest.points(PolygonMeshTest.L_POINTS, 6),
            PolygonMeshTest.polygons(outOfRange, 4),
        );
        let nonManifold: PolygonMesh = new PolygonMesh(
            PolygonMeshTest.points(finPoints, 5),
            PolygonMeshTest.polygons(fin, 12),
        );
        let bounds: GeometryBounds = new GeometryBounds();

        // Action
        invalid.getBounds(bounds);

        // Assert
        expect(invalid.isValid()).toBe(false);
        expect(bounds.getKind()).toEqual(GeometryBounds.Kind.Indeterminate);
        expect(PolygonMeshTest.firstHit(invalid, PolygonMeshTest.downAt(0.2, 0.2))).toEqual(-1.0);
        expect(invalid.exportToPolyhedralBoundedSolid()).toBeNull();
        // Two faces on the same side of edge 0-1
        expect(nonManifold.isValid()).toBe(true);
        expect(nonManifold.exportToPolyhedralBoundedSolid()).toBeNull();
    }

    public given_aRoundedDistance_when_theExtraInformationIsAsked_then_itIsThatOfTheNearestFace(): void {
        // 1. Arrange
        const cube = new PolygonMesh(
            PolygonMeshTest.points(PolygonMeshTest.CUBE_POINTS, 8),
            PolygonMeshTest.polygons(PolygonMeshTest.CUBE_FACES, 30),
        );
        const ray = PolygonMeshTest.downAt(0.3, 0.6);

        for (const rounding of [-1e-9, 0, 1e-9]) {
            const top = new RayHit();
            const bottom = new RayHit();

            // Action
            cube.doExtraInformation(ray, 4 + rounding, top);
            cube.doExtraInformation(ray, 5 + rounding, bottom);
            const face = cube.getFaceNear(ray, 4.5, new Float64Array([0]));

            // Assert
            expect(
                top
                    .getNormal()
                    .subtract(new Vector3Dd(0, 0, 1))
                    .length(),
            ).toBeLessThan(1e-9);
            expect(
                bottom
                    .getNormal()
                    .subtract(new Vector3Dd(0, 0, -1))
                    .length(),
            ).toBeLessThan(1e-9);
            expect(face).toBe(-1);
        }
    }
}

describe("PolygonMeshTest", () => {
    it("AConcaveFaceIsHitOnlyInside", () => {
        new PolygonMeshTest().AConcaveFaceIsHitOnlyInside();
    });
    it("MeanValueCoordinatesInterpolateLinearAttributesExactly", () => {
        new PolygonMeshTest().MeanValueCoordinatesInterpolateLinearAttributesExactly();
    });
    it("EmitsEveryFaceCrossedInOrder", () => {
        new PolygonMeshTest().EmitsEveryFaceCrossedInOrder();
    });
    it("AClosedMeshExportsTheSolidItBounds", () => {
        new PolygonMeshTest().AClosedMeshExportsTheSolidItBounds();
    });
    it("AnOpenMeshExportsALaminaWithItsChordsSplitOnTheBack", () => {
        new PolygonMeshTest().AnOpenMeshExportsALaminaWithItsChordsSplitOnTheBack();
    });
    it("InvalidAndNonManifoldMeshesAreReported", () => {
        new PolygonMeshTest().InvalidAndNonManifoldMeshesAreReported();
    });
    it("given_aRoundedDistance_when_theExtraInformationIsAsked_then_itIsThatOfTheNearestFace", () => {
        new PolygonMeshTest().given_aRoundedDistance_when_theExtraInformationIsAsked_then_itIsThatOfTheNearestFace();
    });
});
