import { describe, expect, it } from "vitest";
import { Math as JavaMath } from "java/lang/Math.js";
import { ArrayList } from "java/util/ArrayList.js";
import { ColorRgb } from "vsdk/toolkit/common/color/ColorRgb.js";
import { GeometryBounds } from "vsdk/toolkit/environment/geometry/element/GeometryBounds.js";
import { PointCloud } from "vsdk/toolkit/environment/geometry/point/PointCloud.js";
import type { PolyhedralBoundedSolid } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.js";
import { PolyhedralBoundedSolidTopologySummary } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidTopologySummary.js";
import { PolyhedralBoundedSolidValidationEngine } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidValidationEngine.js";
import { Ray } from "vsdk/toolkit/environment/geometry/element/Ray.js";
import { RayBoundary } from "vsdk/toolkit/environment/geometry/element/RayBoundary.js";
import { RayCrossingQuery } from "vsdk/toolkit/environment/geometry/element/RayCrossingQuery.js";
import { RayCrossingTestCollector } from "../element/RayCrossingTestCollector.js";
import { RayFirstHitStatus } from "vsdk/toolkit/environment/geometry/element/RayFirstHitStatus.js";
import { RayHit } from "vsdk/toolkit/environment/geometry/element/RayHit.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";

class PointCloudTest {
    private static threePoints(): ArrayList<Vector3Dd> {
        let points: ArrayList<Vector3Dd> = new ArrayList<Vector3Dd>();
        points.add(new Vector3Dd(0, 0, 0));
        points.add(new Vector3Dd(0, 0, 0.15));
        points.add(new Vector3Dd(4, 0, 0));
        return points;
    }

    private static readonly TOLERANCE: number = 1.0e-9;

    public RaysHitTheSpheresAroundThePoints(): void {
        // 1. Arrange
        let cloud: PointCloud = new PointCloud(PointCloudTest.threePoints(), new ArrayList<ColorRgb>(), 0.1);
        let hit: RayHit = new RayHit(RayHit.DETAIL_POINT | RayHit.DETAIL_NORMAL, false);
        let boundary: RayBoundary = new RayBoundary();
        let crossings: RayCrossingTestCollector = new RayCrossingTestCollector();

        // Action
        let status: RayFirstHitStatus = cloud.queryFirstHit(
            Ray.fromAffine(new Vector3Dd(4, 0, -3), new Vector3Dd(0, 0, 1)),
            new RayCrossingQuery(0, 100),
            hit,
            boundary,
        );
        // Through the first two points, whose spheres overlap
        cloud.emitRayCrossings(
            Ray.fromAffine(new Vector3Dd(0, 0, -1), new Vector3Dd(0, 0, 1)),
            new RayCrossingQuery(0, 100),
            crossings,
        );

        // Assert
        expect(status).toEqual(RayFirstHitStatus.Hit);
        expect(JavaMath.abs(boundary.getT() - 2.9)).toBeLessThanOrEqual(PointCloudTest.TOLERANCE);
        expect(boundary.getSurfaceIndex()).toEqual(2);
        expect(
            JavaMath.abs(
                hit
                    .getNormal()
                    .subtract(new Vector3Dd(0, 0, -1))
                    .length() - 0.0,
            ),
        ).toBeLessThanOrEqual(PointCloudTest.TOLERANCE);
        expect(crossings.roots.size()).toEqual(2);
        expect(JavaMath.abs(crossings.roots.get(0) - 0.9)).toBeLessThanOrEqual(PointCloudTest.TOLERANCE);
        expect(JavaMath.abs(crossings.roots.get(1) - 1.25)).toBeLessThanOrEqual(PointCloudTest.TOLERANCE);
        expect(crossings.surfaceIndices.get(0)).toEqual(0);
        expect(crossings.surfaceIndices.get(1)).toEqual(1);
        let miss: RayHit = new RayHit();
        expect(
            cloud.doIntersectionFirstHit(Ray.fromAffine(new Vector3Dd(2, 0, -1), new Vector3Dd(0, 0, 1)), miss),
        ).toBe(false);
    }

    public BoundsAndBrepOfIsolatedVertices(): void {
        // 1. Arrange
        let colors: ArrayList<ColorRgb> = new ArrayList<ColorRgb>();
        colors.add(new ColorRgb(1, 0, 0));
        let cloud: PointCloud = new PointCloud(PointCloudTest.threePoints(), new ArrayList<ColorRgb>(), 0.5);
        let wrongColors: PointCloud = new PointCloud(PointCloudTest.threePoints(), colors, 0.5);
        let bounds: GeometryBounds = new GeometryBounds();
        let wrongBounds: GeometryBounds = new GeometryBounds();

        // Action
        cloud.getBounds(bounds);
        wrongColors.getBounds(wrongBounds);
        let solid: PolyhedralBoundedSolid | null = cloud.exportToPolyhedralBoundedSolid();

        // Assert
        expect(bounds.getKind()).toEqual(GeometryBounds.Kind.Finite);
        expect(
            JavaMath.abs(
                bounds
                    .getMinimum()
                    .subtract(new Vector3Dd(-0.5, -0.5, -0.5))
                    .length() - 0.0,
            ),
        ).toBeLessThanOrEqual(PointCloudTest.TOLERANCE);
        expect(
            JavaMath.abs(
                bounds
                    .getMaximum()
                    .subtract(new Vector3Dd(4.5, 0.5, 0.65))
                    .length() - 0.0,
            ),
        ).toBeLessThanOrEqual(PointCloudTest.TOLERANCE);
        expect(solid).not.toBeNull();
        // One vertex, one face and no edge per shell: faces without area (see
        // PolylineSetTest)
        expect(PolyhedralBoundedSolidValidationEngine.validateIntermediate(solid!, true)).toBe(true);
        expect(PolyhedralBoundedSolidValidationEngine.validateIntermediate(solid!, false)).toBe(false);
        let summary: PolyhedralBoundedSolidTopologySummary = PolyhedralBoundedSolidTopologySummary.from(solid);
        expect(summary.getFaceCount()).toEqual(3);
        expect(summary.getShellCount()).toEqual(3);
        expect(summary.getVertexCount()).toEqual(3);
        expect(summary.getEdgeCount()).toEqual(0);
        expect(wrongColors.isValid()).toBe(false);
        expect(wrongBounds.getKind()).toEqual(GeometryBounds.Kind.Indeterminate);
    }
}

describe("PointCloudTest", () => {
    it("RaysHitTheSpheresAroundThePoints", () => {
        new PointCloudTest().RaysHitTheSpheresAroundThePoints();
    });
    it("BoundsAndBrepOfIsolatedVertices", () => {
        new PointCloudTest().BoundsAndBrepOfIsolatedVertices();
    });
});
