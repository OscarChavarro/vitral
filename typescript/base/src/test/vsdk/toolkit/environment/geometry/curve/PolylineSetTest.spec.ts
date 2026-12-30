import { describe, expect, it } from "vitest";
import { Math as JavaMath } from "java/lang/Math.js";
import { ArrayList } from "java/util/ArrayList.js";
import { Box } from "vsdk/toolkit/environment/geometry/volume/Box.js";
import type { Calligraphic3DBuffer } from "vsdk/toolkit/media/calligraphic/Calligraphic3DBuffer.js";
import { ColorRgb } from "vsdk/toolkit/common/color/ColorRgb.js";
import { GeometryBounds } from "vsdk/toolkit/environment/geometry/element/GeometryBounds.js";
import type { PolyhedralBoundedSolid } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.js";
import { PolyhedralBoundedSolidTopologySummary } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidTopologySummary.js";
import { PolyhedralBoundedSolidValidationEngine } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidValidationEngine.js";
import { PolylineSet } from "vsdk/toolkit/environment/geometry/curve/PolylineSet.js";
import { Ray } from "vsdk/toolkit/environment/geometry/element/Ray.js";
import { RayBoundary } from "vsdk/toolkit/environment/geometry/element/RayBoundary.js";
import { RayCrossingQuery } from "vsdk/toolkit/environment/geometry/element/RayCrossingQuery.js";
import { RayCrossingSupport } from "vsdk/toolkit/environment/geometry/element/RayCrossingSupport.js";
import { RayCrossingTestCollector } from "../element/RayCrossingTestCollector.js";
import { RayFirstHitStatus } from "vsdk/toolkit/environment/geometry/element/RayFirstHitStatus.js";
import { RayHit } from "vsdk/toolkit/environment/geometry/element/RayHit.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import type { _PolyhedralBoundedSolidVertex } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.js";

class PolylineSetTest {
    private static line(indexes: Int32Array, n: number): ArrayList<number> {
        let result: ArrayList<number> = new ArrayList<number>();
        for (let i: number = 0; i < n; i++) {
            result.add(indexes[i]!);
        }
        return result;
    }

    /**
    An open L along +X then +Y, a closed square at z = 5, and a single point
    */
    private static sample(radius: number): PolylineSet {
        let points: ArrayList<Vector3Dd> = new ArrayList<Vector3Dd>();
        points.add(new Vector3Dd(0, 0, 0));
        points.add(new Vector3Dd(2, 0, 0));
        points.add(new Vector3Dd(2, 2, 0));
        points.add(new Vector3Dd(0, 0, 5));
        points.add(new Vector3Dd(1, 0, 5));
        points.add(new Vector3Dd(1, 1, 5));
        points.add(new Vector3Dd(0, 1, 5));
        points.add(new Vector3Dd(9, 9, 9));
        let open: Int32Array = new Int32Array([0, 1, 2]);
        let closed: Int32Array = new Int32Array([3, 4, 5, 6, 3]);
        let single: Int32Array = new Int32Array([7]);
        let polylines: ArrayList<ArrayList<number>> = new ArrayList<ArrayList<number>>();
        polylines.add(PolylineSetTest.line(open, 3));
        polylines.add(PolylineSetTest.line(closed, 5));
        polylines.add(PolylineSetTest.line(single, 1));
        return new PolylineSet(points, polylines, new ArrayList<ColorRgb>(), true, radius);
    }

    private static readonly TOLERANCE: number = 1.0e-9;

    public RaysHitTheCapsulesAroundTheSegments(): void {
        // 1. Arrange
        let lines: PolylineSet = PolylineSetTest.sample(0.1);
        let hit: RayHit = new RayHit(RayHit.DETAIL_POINT | RayHit.DETAIL_NORMAL, false);
        let boundary: RayBoundary = new RayBoundary();

        // Action
        // Down onto the middle of the first segment
        let status: RayFirstHitStatus = lines.queryFirstHit(
            Ray.fromAffine(new Vector3Dd(1, 0, 3), new Vector3Dd(0, 0, -1)),
            new RayCrossingQuery(0, 100),
            hit,
            boundary,
        );

        // Assert
        expect(status).toEqual(RayFirstHitStatus.Hit);
        expect(JavaMath.abs(boundary.getT() - 2.9)).toBeLessThanOrEqual(PolylineSetTest.TOLERANCE);
        expect(boundary.getSurfaceIndex()).toEqual(0);
        expect(lines).toEqual(boundary.getGeometry());
        expect(
            JavaMath.abs(
                hit
                    .getNormal()
                    .subtract(new Vector3Dd(0, 0, 1))
                    .length() - 0.0,
            ),
        ).toBeLessThanOrEqual(PolylineSetTest.TOLERANCE);
        expect(2 + 4 + 1).toEqual(lines.getSegmentCount());

        // Past the end of a segment its half sphere is hit; beyond the radius, nothing
        let end: RayHit = new RayHit();
        expect(
            lines.doIntersectionFirstHit(Ray.fromAffine(new Vector3Dd(2.05, -1, 0), new Vector3Dd(0, 1, 0)), end),
        ).toBe(true);
        expect(JavaMath.abs(1 - JavaMath.sqrt(0.01 - 0.0025) - end.getHitDistance())).toBeLessThanOrEqual(
            PolylineSetTest.TOLERANCE,
        );
        expect(
            lines.doIntersectionFirstHit(Ray.fromAffine(new Vector3Dd(1, 0.2, 3), new Vector3Dd(0, 0, -1)), end),
        ).toBe(false);
        // The single point is a sphere, surface index 6
        expect(
            lines.queryFirstHit(
                Ray.fromAffine(new Vector3Dd(9, 9, 0), new Vector3Dd(0, 0, 1)),
                new RayCrossingQuery(0, 100),
                null,
                boundary,
            ),
        ).toEqual(RayFirstHitStatus.Hit);
        expect(JavaMath.abs(boundary.getT() - 8.9)).toBeLessThanOrEqual(PolylineSetTest.TOLERANCE);
        expect(boundary.getSurfaceIndex()).toEqual(6);
    }

    public CrossingsAreTheBoundariesOfTheUnion(): void {
        // 1. Arrange
        let lines: PolylineSet = PolylineSetTest.sample(0.1);
        let crossings: RayCrossingTestCollector = new RayCrossingTestCollector();
        let detail: RayHit = new RayHit(RayHit.DETAIL_NORMAL, false);

        // Action
        // Along the first segment: inside the capsules of segments 0 and 1, joined
        let support: RayCrossingSupport = lines.emitRayCrossings(
            Ray.fromAffine(new Vector3Dd(-1, 0, 0), new Vector3Dd(1, 0, 0)),
            new RayCrossingQuery(0, 100),
            crossings,
        );

        // Assert
        expect(support).toEqual(RayCrossingSupport.Supported);
        expect(crossings.roots.size()).toEqual(2);
        expect(JavaMath.abs(crossings.roots.get(0) - 0.9)).toBeLessThanOrEqual(PolylineSetTest.TOLERANCE);
        expect(JavaMath.abs(crossings.roots.get(1) - 3.1)).toBeLessThanOrEqual(PolylineSetTest.TOLERANCE);
        expect(crossings.surfaceIndices.get(0)).toEqual(0);
        expect(
            lines.querySurfaceDetail(
                Ray.fromAffine(new Vector3Dd(-1, 0, 0), new Vector3Dd(1, 0, 0)),
                new RayBoundary(3.1, lines, false, crossings.surfaceIndices.get(1)),
                detail,
            ),
        ).toEqual(RayFirstHitStatus.Hit);
        expect(
            JavaMath.abs(
                detail
                    .getNormal()
                    .subtract(new Vector3Dd(1, 0, 0))
                    .length() - 0.0,
            ),
        ).toBeLessThanOrEqual(PolylineSetTest.TOLERANCE);
    }

    public BoundsIncludeThePickRadius(): void {
        // 1. Arrange
        let lines: PolylineSet = PolylineSetTest.sample(0.5);
        let bounds: GeometryBounds = new GeometryBounds();

        // Action
        lines.getBounds(bounds);
        let drawing: Calligraphic3DBuffer = lines.exportToCalligraphic3DBuffer();

        // Assert
        expect(bounds.getKind()).toEqual(GeometryBounds.Kind.Finite);
        expect(
            JavaMath.abs(
                bounds
                    .getMinimum()
                    .subtract(new Vector3Dd(-0.5, -0.5, -0.5))
                    .length() - 0.0,
            ),
        ).toBeLessThanOrEqual(PolylineSetTest.TOLERANCE);
        expect(
            JavaMath.abs(
                bounds
                    .getMaximum()
                    .subtract(new Vector3Dd(9.5, 9.5, 9.5))
                    .length() - 0.0,
            ),
        ).toBeLessThanOrEqual(PolylineSetTest.TOLERANCE);
        // The single point is not drawn
        expect(drawing.getNumLines()).toEqual(6);
    }

    public ExportsAWireWithAShellPerPolyline(): void {
        // 1. Arrange
        let lines: PolylineSet = PolylineSetTest.sample(0.1);

        // Action
        let wire: PolyhedralBoundedSolid | null = lines.exportToPolyhedralBoundedSolid();

        // Assert
        expect(wire).not.toBeNull();
        // The topology is sound (Euler-Poincare per shell, edges with 2 halves).
        // A wire's faces go and come back along its edges: they have no area and
        // no plane, which validateIntermediate accepts only when asked to
        expect(PolyhedralBoundedSolidValidationEngine.validateIntermediate(wire!, true)).toBe(true);
        expect(PolyhedralBoundedSolidValidationEngine.validateIntermediate(wire!, false)).toBe(false);
        let summary: PolyhedralBoundedSolidTopologySummary = PolyhedralBoundedSolidTopologySummary.from(wire);
        expect(summary.getInvalidEdgeAdjacencyCount()).toEqual(0);
        expect(2 * summary.getShellCount()).toEqual(
            summary.getVertexCount() - summary.getEdgeCount() + summary.getFaceCount(),
        );
        expect(summary.getShellCount()).toEqual(3);
        expect(3 + 4 + 1).toEqual(summary.getVertexCount());
        expect(2 + 4).toEqual(summary.getEdgeCount());
        // One face per shell, and the closed square splits its own in two
        expect(summary.getFaceCount()).toEqual(4);
    }

    public RejectsWrongIndexesColorsAndRadius(): void {
        // 1. Arrange
        let points: ArrayList<Vector3Dd> = new ArrayList<Vector3Dd>();
        points.add(new Vector3Dd(0, 0, 0));
        points.add(new Vector3Dd(1, 0, 0));
        let good: Int32Array = new Int32Array([0, 1]);
        let wrong: Int32Array = new Int32Array([0, 2]);
        let goodLines: ArrayList<ArrayList<number>> = new ArrayList<ArrayList<number>>();
        let wrongLines: ArrayList<ArrayList<number>> = new ArrayList<ArrayList<number>>();
        goodLines.add(PolylineSetTest.line(good, 2));
        wrongLines.add(PolylineSetTest.line(wrong, 2));
        let oneColor: ArrayList<ColorRgb> = new ArrayList<ColorRgb>();
        oneColor.add(new ColorRgb(1, 0, 0));

        // Action
        let outOfRange: PolylineSet = new PolylineSet(points, wrongLines, new ArrayList<ColorRgb>(), true, 0.1);
        let colorPerPoint: PolylineSet = new PolylineSet(points, goodLines, oneColor, true, 0.1);
        let colorPerLine: PolylineSet = new PolylineSet(points, goodLines, oneColor, false, 0.1);
        let noRadius: PolylineSet = new PolylineSet(points, goodLines, new ArrayList<ColorRgb>(), true, 0);
        let bounds: GeometryBounds = new GeometryBounds();
        outOfRange.getBounds(bounds);
        let hit: RayHit = new RayHit();

        // Assert
        expect(outOfRange.isValid()).toBe(false);
        expect(colorPerPoint.isValid()).toBe(false);
        expect(colorPerLine.isValid()).toBe(true);
        expect(noRadius.isValid()).toBe(false);
        expect(bounds.getKind()).toEqual(GeometryBounds.Kind.Indeterminate);
        expect(outOfRange.exportToPolyhedralBoundedSolid()).toBeNull();
        expect(
            noRadius.queryFirstHit(
                Ray.fromAffine(new Vector3Dd(0.5, 0, 1), new Vector3Dd(0, 0, -1)),
                new RayCrossingQuery(0, 10),
                hit,
            ),
        ).toEqual(RayFirstHitStatus.InvalidInput);
    }

    public FacesWithAreaStillNeedAPlaneWhenFacesWithoutAreaAreAccepted(): void {
        // 1. Arrange: a box, and the same box with one corner moved off its faces
        let box: Box = new Box(new Vector3Dd(1, 1, 1));
        let solid: PolyhedralBoundedSolid = box.exportToPolyhedralBoundedSolid();
        let bent: PolyhedralBoundedSolid = box.exportToPolyhedralBoundedSolid();
        expect(solid).not.toBeNull();
        expect(bent).not.toBeNull();
        let corner: _PolyhedralBoundedSolidVertex | null = bent.getVerticesList().get(0);
        corner!.setPosition(corner!.getPosition().add(new Vector3Dd(0.25, 0.25, 0.25)));

        // Action and assert: the flag changes nothing for faces with area
        expect(PolyhedralBoundedSolidValidationEngine.validateIntermediate(solid, true)).toBe(true);
        expect(PolyhedralBoundedSolidValidationEngine.validateIntermediate(solid, false)).toBe(true);
        expect(PolyhedralBoundedSolidValidationEngine.validateIntermediate(bent, true)).toBe(false);
        expect(PolyhedralBoundedSolidValidationEngine.validateIntermediate(bent, false)).toBe(false);
    }
}

describe("PolylineSetTest", () => {
    it("RaysHitTheCapsulesAroundTheSegments", () => {
        new PolylineSetTest().RaysHitTheCapsulesAroundTheSegments();
    });
    it("CrossingsAreTheBoundariesOfTheUnion", () => {
        new PolylineSetTest().CrossingsAreTheBoundariesOfTheUnion();
    });
    it("BoundsIncludeThePickRadius", () => {
        new PolylineSetTest().BoundsIncludeThePickRadius();
    });
    it("ExportsAWireWithAShellPerPolyline", () => {
        new PolylineSetTest().ExportsAWireWithAShellPerPolyline();
    });
    it("RejectsWrongIndexesColorsAndRadius", () => {
        new PolylineSetTest().RejectsWrongIndexesColorsAndRadius();
    });
    it("FacesWithAreaStillNeedAPlaneWhenFacesWithoutAreaAreAccepted", () => {
        new PolylineSetTest().FacesWithAreaStillNeedAPlaneWhenFacesWithoutAreaAreAccepted();
    });
});
