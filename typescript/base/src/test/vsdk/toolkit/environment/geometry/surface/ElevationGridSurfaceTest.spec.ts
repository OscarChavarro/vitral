import { describe, expect, it } from "vitest";
import { Math as JavaMath } from "java/lang/Math.js";
import { ArrayList } from "java/util/ArrayList.js";
import type { ColorRgb } from "vsdk/toolkit/common/color/ColorRgb.js";
import { ElevationGridSurface } from "vsdk/toolkit/environment/geometry/surface/ElevationGridSurface.js";
import { GeometryBounds } from "vsdk/toolkit/environment/geometry/element/GeometryBounds.js";
import type { PolyhedralBoundedSolid } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.js";
import { PolyhedralBoundedSolidTopologySummary } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidTopologySummary.js";
import { PolyhedralBoundedSolidValidationEngine } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidValidationEngine.js";
import { Ray } from "vsdk/toolkit/environment/geometry/element/Ray.js";
import { RayBoundary } from "vsdk/toolkit/environment/geometry/element/RayBoundary.js";
import { RayCrossingQuery } from "vsdk/toolkit/environment/geometry/element/RayCrossingQuery.js";
import { RayCrossingTestCollector } from "../element/RayCrossingTestCollector.js";
import { RayFirstHitStatus } from "vsdk/toolkit/environment/geometry/element/RayFirstHitStatus.js";
import { RayHit } from "vsdk/toolkit/environment/geometry/element/RayHit.js";
import type { Vector2Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector2Dd.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";

class ElevationGridSurfaceTest {
    private static values(v: Float64Array, n: number): ArrayList<number> {
        let result: ArrayList<number> = new ArrayList<number>();
        for (let i: number = 0; i < n; i++) {
            result.add(v[i]!);
        }
        return result;
    }

    private static downAt(x: number, z: number): Ray {
        return Ray.fromAffine(new Vector3Dd(x, 10, z), new Vector3Dd(0, -1, 0));
    }

    private static readonly TOLERANCE: number = 1.0e-9;

    private static readonly PLANE: Float64Array = new Float64Array([0, 1, 2, 1, 2, 3, 2, 3, 4]);

    private static readonly BUMP: Float64Array = new Float64Array([0, 0, 0, 0, 1, 0, 0, 0, 0]);

    public HitsTheTrianglesOfEachCell(): void {
        // 1. Arrange
        let plane: ElevationGridSurface = new ElevationGridSurface(
            3,
            3,
            1,
            1,
            ElevationGridSurfaceTest.values(ElevationGridSurfaceTest.PLANE, 9),
        );
        let bump: ElevationGridSurface = new ElevationGridSurface(
            3,
            3,
            1,
            1,
            ElevationGridSurfaceTest.values(ElevationGridSurfaceTest.BUMP, 9),
        );
        let hit: RayHit = new RayHit(RayHit.DETAIL_POINT | RayHit.DETAIL_NORMAL | RayHit.DETAIL_UV, false);
        let boundary: RayBoundary = new RayBoundary();

        // Action
        let status: RayFirstHitStatus = plane.queryFirstHit(
            ElevationGridSurfaceTest.downAt(1.25, 0.5),
            new RayCrossingQuery(0, 100),
            hit,
            boundary,
        );

        // Assert
        expect(status).toEqual(RayFirstHitStatus.Hit);
        expect(JavaMath.abs(10 - 1.75 - boundary.getT())).toBeLessThanOrEqual(ElevationGridSurfaceTest.TOLERANCE);
        expect(plane).toEqual(boundary.getGeometry());
        // Cell (1, 0), its first triangle (below the diagonal from (2, 0) to (1, 1))
        expect(boundary.getSurfaceIndex()).toEqual(2);
        expect(
            JavaMath.abs(
                hit
                    .getNormal()
                    .subtract(new Vector3Dd(-1, 1, -1).normalized())
                    .length() - 0.0,
            ),
        ).toBeLessThanOrEqual(ElevationGridSurfaceTest.TOLERANCE);
        // Default texture coordinates: s along +X, t along +Z, 0 to 1
        expect(JavaMath.abs(hit.getU() - 0.625)).toBeLessThanOrEqual(ElevationGridSurfaceTest.TOLERANCE);
        expect(JavaMath.abs(hit.getV() - 0.25)).toBeLessThanOrEqual(ElevationGridSurfaceTest.TOLERANCE);
        expect(plane.getPolygonCount()).toEqual(8);

        // The bump: on cell (0, 0) the second triangle holds the middle point
        let high: RayHit = new RayHit();
        bump.doIntersectionFirstHit(ElevationGridSurfaceTest.downAt(0.75, 0.75), high);
        let low: RayHit = new RayHit();
        bump.doIntersectionFirstHit(ElevationGridSurfaceTest.downAt(0.25, 0.25), low);
        expect(JavaMath.abs(high.getHitDistance() - (10 - 0.5))).toBeLessThanOrEqual(
            ElevationGridSurfaceTest.TOLERANCE,
        );
        expect(JavaMath.abs(low.getHitDistance() - 10.0)).toBeLessThanOrEqual(ElevationGridSurfaceTest.TOLERANCE);
    }

    public CcwAndNormalsPerCellOrientTheFront(): void {
        // 1. Arrange
        let cellNormals: ArrayList<Vector3Dd> = new ArrayList<Vector3Dd>();
        for (let i: number = 0; i < 4; i++) {
            cellNormals.add(new Vector3Dd(i, 1, 0));
        }
        let clockwise: ElevationGridSurface = new ElevationGridSurface(
            3,
            3,
            1,
            1,
            ElevationGridSurfaceTest.values(ElevationGridSurfaceTest.BUMP, 9),
            new ArrayList<Vector3Dd>(),
            true,
            new ArrayList<ColorRgb>(),
            true,
            new ArrayList<Vector2Dd>(),
            false,
            true,
            0,
        );
        let perCell: ElevationGridSurface = new ElevationGridSurface(
            3,
            3,
            1,
            1,
            ElevationGridSurfaceTest.values(ElevationGridSurfaceTest.BUMP, 9),
            cellNormals,
            false,
            new ArrayList<ColorRgb>(),
            true,
            new ArrayList<Vector2Dd>(),
            true,
            true,
            0,
        );
        let a: RayHit = new RayHit(RayHit.DETAIL_NORMAL, false);
        let b: RayHit = new RayHit(RayHit.DETAIL_NORMAL, false);
        let boundary: RayBoundary = new RayBoundary();

        // Action
        clockwise.queryFirstHit(ElevationGridSurfaceTest.downAt(1.9, 1.9), new RayCrossingQuery(0, 100), a);
        perCell.queryFirstHit(ElevationGridSurfaceTest.downAt(1.9, 0.1), new RayCrossingQuery(0, 100), b, boundary);
        let detail: RayHit = new RayHit(RayHit.DETAIL_NORMAL, false);
        let status: RayFirstHitStatus = perCell.querySurfaceDetail(
            ElevationGridSurfaceTest.downAt(1.9, 0.1),
            boundary,
            detail,
        );

        // Assert
        expect(a.getNormal().y()).toBeLessThan(0);
        expect(
            JavaMath.abs(
                b
                    .getNormal()
                    .subtract(new Vector3Dd(1, 1, 0).normalized())
                    .length() - 0.0,
            ),
        ).toBeLessThanOrEqual(ElevationGridSurfaceTest.TOLERANCE);
        expect(status).toEqual(RayFirstHitStatus.Hit);
        expect(
            JavaMath.abs(
                detail
                    .getNormal()
                    .subtract(new Vector3Dd(1, 1, 0).normalized())
                    .length() - 0.0,
            ),
        ).toBeLessThanOrEqual(ElevationGridSurfaceTest.TOLERANCE);
    }

    public CrossingsAndBoundsAreThoseOfTheSurface(): void {
        // 1. Arrange
        let plane: ElevationGridSurface = new ElevationGridSurface(
            3,
            3,
            1,
            1,
            ElevationGridSurfaceTest.values(ElevationGridSurfaceTest.PLANE, 9),
        );
        let crossings: RayCrossingTestCollector = new RayCrossingTestCollector();
        let bounds: GeometryBounds = new GeometryBounds();

        // Action
        plane.emitRayCrossings(ElevationGridSurfaceTest.downAt(0.5, 0.25), new RayCrossingQuery(0, 100), crossings);
        plane.getBounds(bounds);

        // Assert
        expect(crossings.roots.size()).toEqual(1);
        expect(plane).toEqual(crossings.geometries.get(0));
        expect(bounds.getKind()).toEqual(GeometryBounds.Kind.Finite);
        expect(
            JavaMath.abs(
                bounds
                    .getMinimum()
                    .subtract(new Vector3Dd(0, 0, 0))
                    .length() - 0.0,
            ),
        ).toBeLessThanOrEqual(ElevationGridSurfaceTest.TOLERANCE);
        expect(
            JavaMath.abs(
                bounds
                    .getMaximum()
                    .subtract(new Vector3Dd(2, 4, 2))
                    .length() - 0.0,
            ),
        ).toBeLessThanOrEqual(ElevationGridSurfaceTest.TOLERANCE);
    }

    public ExportsALaminaAndRejectsWrongSizes(): void {
        // 1. Arrange
        let bump: ElevationGridSurface = new ElevationGridSurface(
            3,
            3,
            1,
            1,
            ElevationGridSurfaceTest.values(ElevationGridSurfaceTest.BUMP, 9),
        );
        let wrong: ElevationGridSurface = new ElevationGridSurface(
            3,
            2,
            1,
            1,
            ElevationGridSurfaceTest.values(ElevationGridSurfaceTest.BUMP, 9),
        );
        let bounds: GeometryBounds = new GeometryBounds();

        // Action
        let solid: PolyhedralBoundedSolid | null = bump.exportToPolyhedralBoundedSolid();
        wrong.getBounds(bounds);

        // Assert
        expect(solid).not.toBeNull();
        expect(PolyhedralBoundedSolidValidationEngine.validateIntermediate(solid!, false)).toBe(true);
        expect(PolyhedralBoundedSolidTopologySummary.from(solid).getFaceCount()).toEqual(16);
        expect(PolyhedralBoundedSolidTopologySummary.from(solid).getShellCount()).toEqual(1);
        expect(bump.isValid()).toBe(true);
        expect(wrong.isValid()).toBe(false);
        expect(wrong.getPolygonCount()).toEqual(0);
        expect(bounds.getKind()).toEqual(GeometryBounds.Kind.Indeterminate);
    }

    public given_aRoundedDistance_when_theExtraInformationIsAsked_then_itHasNormalAndCoordinates(): void {
        // 1. Arrange
        const heights = ElevationGridSurfaceTest.values(ElevationGridSurfaceTest.PLANE, 9);
        const plane = new ElevationGridSurface(3, 3, 1, 1, heights);

        for (const rounding of [-1e-9, 0, 1e-9]) {
            const hit = new RayHit(RayHit.DETAIL_POINT | RayHit.DETAIL_NORMAL | RayHit.DETAIL_UV, false);

            // Action
            plane.doExtraInformation(ElevationGridSurfaceTest.downAt(1.25, 0.5), 10 - 1.75 + rounding, hit);

            // Assert
            expect(
                hit
                    .getNormal()
                    .subtract(new Vector3Dd(-1, 1, -1).normalized())
                    .length(),
            ).toBeLessThan(1e-9);
            expect(hit.getU()).toBeCloseTo(0.625, 9);
            expect(hit.getV()).toBeCloseTo(0.25, 9);
        }
    }
}

describe("ElevationGridSurfaceTest", () => {
    it("HitsTheTrianglesOfEachCell", () => {
        new ElevationGridSurfaceTest().HitsTheTrianglesOfEachCell();
    });
    it("CcwAndNormalsPerCellOrientTheFront", () => {
        new ElevationGridSurfaceTest().CcwAndNormalsPerCellOrientTheFront();
    });
    it("CrossingsAndBoundsAreThoseOfTheSurface", () => {
        new ElevationGridSurfaceTest().CrossingsAndBoundsAreThoseOfTheSurface();
    });
    it("ExportsALaminaAndRejectsWrongSizes", () => {
        new ElevationGridSurfaceTest().ExportsALaminaAndRejectsWrongSizes();
    });
    it("given_aRoundedDistance_when_theExtraInformationIsAsked_then_itHasNormalAndCoordinates", () => {
        new ElevationGridSurfaceTest().given_aRoundedDistance_when_theExtraInformationIsAsked_then_itHasNormalAndCoordinates();
    });
});
