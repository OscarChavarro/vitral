import { describe, expect, it } from "vitest";
import { Math as JavaMath } from "java/lang/Math.js";
import { ArrayList } from "java/util/ArrayList.js";
import { Box } from "vsdk/toolkit/environment/geometry/volume/Box.js";
import { ExtrusionSurface } from "vsdk/toolkit/environment/geometry/surface/ExtrusionSurface.js";
import type { Geometry } from "vsdk/toolkit/environment/geometry/Geometry.js";
import type { PolyhedralBoundedSolid } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.js";
import { PolyhedralBoundedSolidModeler } from "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidModeler.js";
import { PolyhedralBoundedSolidTopologySummary } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidTopologySummary.js";
import { PolyhedralBoundedSolidValidationEngine } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidValidationEngine.js";
import { Ray } from "vsdk/toolkit/environment/geometry/element/Ray.js";
import { RayHit } from "vsdk/toolkit/environment/geometry/element/RayHit.js";
import { Vector2Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector2Dd.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import type { _PolyhedralBoundedSolidFace } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.js";
import type { _PolyhedralBoundedSolidHalfEdge } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.js";

class ExtrusionSurfaceTest {
    private static section(xz: Float64Array[], n: number): ArrayList<Vector2Dd> {
        let result: ArrayList<Vector2Dd> = new ArrayList<Vector2Dd>();
        for (let i: number = 0; i < n; i++) {
            result.add(new Vector2Dd(xz[i]![0]!, xz[i]![1]!));
        }
        return result;
    }

    private static path(xyz: Float64Array[], n: number): ArrayList<Vector3Dd> {
        let result: ArrayList<Vector3Dd> = new ArrayList<Vector3Dd>();
        for (let i: number = 0; i < n; i++) {
            result.add(new Vector3Dd(xyz[i]![0]!, xyz[i]![1]!, xyz[i]![2]!));
        }
        return result;
    }

    /**
    The VRML default: a unit square along +Y, capped
    */
    private static defaultExtrusion(caps: boolean): ExtrusionSurface {
        return new ExtrusionSurface(
            ExtrusionSurfaceTest.section(ExtrusionSurfaceTest.SQUARE, 5),
            ExtrusionSurfaceTest.path(ExtrusionSurfaceTest.UP, 2),
            new ArrayList<Vector2Dd>(),
            new ArrayList<Vector3Dd>(),
            new ArrayList<number>(),
            caps,
            caps,
            true,
            true,
            true,
            0,
        );
    }

    private static firstHit(geometry: Geometry, ray: Ray, hit: RayHit): number {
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

    private static readonly SQUARE: Float64Array[] = [
        new Float64Array([1, 1]),
        new Float64Array([1, -1]),
        new Float64Array([-1, -1]),
        new Float64Array([-1, 1]),
        new Float64Array([1, 1]),
    ];

    private static readonly UP: Float64Array[] = [new Float64Array([0, 0, 0]), new Float64Array([0, 1, 0])];

    public TheDefaultIsACappedBoxLookingOut(): void {
        // 1. Arrange
        let box: ExtrusionSurface = ExtrusionSurfaceTest.defaultExtrusion(true);
        let side: RayHit = new RayHit(RayHit.DETAIL_POINT | RayHit.DETAIL_NORMAL | RayHit.DETAIL_UV, false);
        let top: RayHit = new RayHit(RayHit.DETAIL_NORMAL | RayHit.DETAIL_UV, false);
        let bottom: RayHit = new RayHit(RayHit.DETAIL_NORMAL, false);

        // Action
        let sideT: number = ExtrusionSurfaceTest.firstHit(
            box,
            Ray.fromAffine(new Vector3Dd(5, 0.25, 0.5), new Vector3Dd(-1, 0, 0)),
            side,
        );
        let topT: number = ExtrusionSurfaceTest.firstHit(
            box,
            Ray.fromAffine(new Vector3Dd(0.5, 5, 0), new Vector3Dd(0, -1, 0)),
            top,
        );
        let bottomT: number = ExtrusionSurfaceTest.firstHit(
            box,
            Ray.fromAffine(new Vector3Dd(0, -5, 0), new Vector3Dd(0, 1, 0)),
            bottom,
        );
        let solid: PolyhedralBoundedSolid | null = box.exportToPolyhedralBoundedSolid();

        // Assert
        expect(JavaMath.abs(sideT - 4.0)).toBeLessThanOrEqual(ExtrusionSurfaceTest.TOLERANCE);
        expect(
            JavaMath.abs(
                side
                    .getNormal()
                    .subtract(new Vector3Dd(1, 0, 0))
                    .length() - 0.0,
            ),
        ).toBeLessThanOrEqual(ExtrusionSurfaceTest.TOLERANCE);
        // A quarter of the edge from (1, 1) to (1, -1), which is a quarter of the square's length
        expect(JavaMath.abs(0.25 / 4 - side.getU())).toBeLessThanOrEqual(ExtrusionSurfaceTest.TOLERANCE);
        expect(JavaMath.abs(side.getV() - 0.25)).toBeLessThanOrEqual(ExtrusionSurfaceTest.TOLERANCE);
        expect(JavaMath.abs(topT - 4.0)).toBeLessThanOrEqual(ExtrusionSurfaceTest.TOLERANCE);
        expect(
            JavaMath.abs(
                top
                    .getNormal()
                    .subtract(new Vector3Dd(0, 1, 0))
                    .length() - 0.0,
            ),
        ).toBeLessThanOrEqual(ExtrusionSurfaceTest.TOLERANCE);
        expect(JavaMath.abs(top.getU() - 0.75)).toBeLessThanOrEqual(ExtrusionSurfaceTest.TOLERANCE);
        expect(JavaMath.abs(top.getV() - 0.5)).toBeLessThanOrEqual(ExtrusionSurfaceTest.TOLERANCE);
        expect(JavaMath.abs(bottomT - 5.0)).toBeLessThanOrEqual(ExtrusionSurfaceTest.TOLERANCE);
        expect(
            JavaMath.abs(
                bottom
                    .getNormal()
                    .subtract(new Vector3Dd(0, -1, 0))
                    .length() - 0.0,
            ),
        ).toBeLessThanOrEqual(ExtrusionSurfaceTest.TOLERANCE);
        // 8 side triangles and 2 caps
        expect(box.getPolygonCount()).toEqual(10);
        expect(solid).not.toBeNull();
        expect(PolyhedralBoundedSolidValidationEngine.validateIntermediate(solid!, false)).toBe(true);
        expect(JavaMath.abs(ExtrusionSurfaceTest.brepVolume(solid!) - 4.0)).toBeLessThanOrEqual(
            ExtrusionSurfaceTest.TOLERANCE,
        );
    }

    public ScaleOrientationAndAStraightSpineAlongX(): void {
        // 1. Arrange
        // A quarter turn about the spine's Y at the second point, and scale 2
        let alongX: Float64Array[] = [new Float64Array([0, 0, 0]), new Float64Array([3, 0, 0])];
        let scales: ArrayList<Vector2Dd> = new ArrayList<Vector2Dd>();
        scales.add(new Vector2Dd(1, 1));
        scales.add(new Vector2Dd(2, 2));
        let axes: ArrayList<Vector3Dd> = new ArrayList<Vector3Dd>();
        let angles: ArrayList<number> = new ArrayList<number>();
        axes.add(new Vector3Dd(0, 1, 0));
        angles.add(0.0);
        let surface: ExtrusionSurface = new ExtrusionSurface(
            ExtrusionSurfaceTest.section(ExtrusionSurfaceTest.SQUARE, 5),
            ExtrusionSurfaceTest.path(alongX, 2),
            scales,
            axes,
            angles,
            false,
            true,
            true,
            true,
            true,
            0,
        );
        let end: RayHit = new RayHit(RayHit.DETAIL_NORMAL, false);

        // Action
        // The end cap is at x = 3, a square of half side 2, looking along +X
        let endT: number = ExtrusionSurfaceTest.firstHit(
            surface,
            Ray.fromAffine(new Vector3Dd(8, 1.9, 0), new Vector3Dd(-1, 0, 0)),
            end,
        );
        let miss: RayHit = new RayHit();
        let outsideT: number = ExtrusionSurfaceTest.firstHit(
            surface,
            Ray.fromAffine(new Vector3Dd(8, 2.1, 0), new Vector3Dd(-1, 0, 0)),
            miss,
        );

        // Assert
        expect(JavaMath.abs(endT - 5.0)).toBeLessThanOrEqual(ExtrusionSurfaceTest.TOLERANCE);
        expect(
            JavaMath.abs(
                end
                    .getNormal()
                    .subtract(new Vector3Dd(1, 0, 0))
                    .length() - 0.0,
            ),
        ).toBeLessThanOrEqual(ExtrusionSurfaceTest.TOLERANCE);
        expect(outsideT).toEqual(-1.0);
    }

    public OrientationTwistsTheCrossSection(): void {
        // 1. Arrange
        // An eighth of a turn at the top: the square's corner (1, 1) goes to x = sqrt(2)
        let twoPoints: Float64Array[] = [new Float64Array([0, 0, 0]), new Float64Array([0, 2, 0])];
        let axes: ArrayList<Vector3Dd> = new ArrayList<Vector3Dd>();
        let angles: ArrayList<number> = new ArrayList<number>();
        axes.add(new Vector3Dd(0, 1, 0));
        axes.add(new Vector3Dd(0, 1, 0));
        angles.add(0.0);
        angles.add(Math.PI / 4);
        let twisted: ExtrusionSurface = new ExtrusionSurface(
            ExtrusionSurfaceTest.section(ExtrusionSurfaceTest.SQUARE, 5),
            ExtrusionSurfaceTest.path(twoPoints, 2),
            new ArrayList<Vector2Dd>(),
            axes,
            angles,
            false,
            true,
            true,
            true,
            true,
            0,
        );
        let hit: RayHit = new RayHit();

        // Action
        let t: number = ExtrusionSurfaceTest.firstHit(
            twisted,
            Ray.fromAffine(new Vector3Dd(5, 2.5, 0), new Vector3Dd(0, -1, 0)),
            hit,
        );
        let past: number = ExtrusionSurfaceTest.firstHit(
            twisted,
            Ray.fromAffine(new Vector3Dd(1.4, 2.5, 0), new Vector3Dd(0, -1, 0)),
            hit,
        );

        // Assert
        expect(t).toEqual(-1.0);
        expect(JavaMath.abs(past - 0.5)).toBeLessThanOrEqual(ExtrusionSurfaceTest.TOLERANCE);
    }

    public AClosedRingExportsASolidUsableInCsg(): void {
        // 1. Arrange
        let diamond: Float64Array[] = [
            new Float64Array([0.3, 0]),
            new Float64Array([0, -0.3]),
            new Float64Array([-0.3, 0]),
            new Float64Array([0, 0.3]),
            new Float64Array([0.3, 0]),
        ];
        let octagon: Float64Array[] = Array.from({ length: 9 }, () => new Float64Array(3));
        for (let i: number = 0; i < 9; i++) {
            octagon[i]![0] = 2 * JavaMath.cos((i * Math.PI) / 4);
            octagon[i]![1] = 0;
            octagon[i]![2] = 2 * JavaMath.sin((i * Math.PI) / 4);
        }
        octagon[8]![0] = octagon[0]![0]!;
        octagon[8]![2] = octagon[0]![2]!;
        let ring: ExtrusionSurface = new ExtrusionSurface(
            ExtrusionSurfaceTest.section(diamond, 5),
            ExtrusionSurfaceTest.path(octagon, 9),
            new ArrayList<Vector2Dd>(),
            new ArrayList<Vector3Dd>(),
            new ArrayList<number>(),
            false,
            false,
            true,
            true,
            true,
            0,
        );
        // Pappus (the area of the diamond times the length of the octagon), but
        // each cross section is in the plane bisecting a corner, not stretched:
        // across each segment it is narrower by cos(pi / 8) in the plane of the ring
        let volume: number = 0.18 * 8 * 4 * JavaMath.sin(Math.PI / 8) * JavaMath.cos(Math.PI / 8);

        // Action
        let solid: PolyhedralBoundedSolid | null = ring.exportToPolyhedralBoundedSolid();

        // Assert
        expect(solid).not.toBeNull();
        expect(PolyhedralBoundedSolidValidationEngine.validateIntermediate(solid!, false)).toBe(true);
        let summary: PolyhedralBoundedSolidTopologySummary = PolyhedralBoundedSolidTopologySummary.from(solid);
        expect(summary.getShellCount()).toEqual(1);
        // 8 x 4 quadrilaterals as triangles, on 8 x 4 vertices (a torus)
        expect(summary.getFaceCount()).toEqual(64);
        expect(summary.getVertexCount()).toEqual(32);
        expect(JavaMath.abs(volume - ExtrusionSurfaceTest.brepVolume(solid!))).toBeLessThanOrEqual(1e-9);

        // Action
        // Half of the ring is cut away by a box over x > 0
        let half: Box = new Box(new Vector3Dd(0, -1, -3), new Vector3Dd(3, 1, 3));
        let cutter: PolyhedralBoundedSolid = half.exportToPolyhedralBoundedSolid();
        let difference: PolyhedralBoundedSolid = PolyhedralBoundedSolidModeler.setOp(
            solid!,
            cutter,
            PolyhedralBoundedSolidModeler.SUBTRACT,
            false,
            true,
            false,
        );

        // Assert
        expect(difference).not.toBeNull();
        expect(JavaMath.abs(volume / 2 - ExtrusionSurfaceTest.brepVolume(difference))).toBeLessThanOrEqual(1e-6);
    }

    public CapsOfAClosedSpineCancelOutInTheBrep(): void {
        // 1. Arrange
        // As NIST's PROTO tests: a ring with the default caps, both on the joint
        let diamond: Float64Array[] = [
            new Float64Array([0.3, 0]),
            new Float64Array([0, -0.3]),
            new Float64Array([-0.3, 0]),
            new Float64Array([0, 0.3]),
            new Float64Array([0.3, 0]),
        ];
        let square: Float64Array[] = [
            new Float64Array([2, 0, 0]),
            new Float64Array([0, 0, 2]),
            new Float64Array([-2, 0, 0]),
            new Float64Array([0, 0, -2]),
            new Float64Array([2, 0, 0]),
        ];
        let ring: ExtrusionSurface = new ExtrusionSurface(
            ExtrusionSurfaceTest.section(diamond, 5),
            ExtrusionSurfaceTest.path(square, 5),
            new ArrayList<Vector2Dd>(),
            new ArrayList<Vector3Dd>(),
            new ArrayList<number>(),
            true,
            true,
            true,
            true,
            true,
            0,
        );

        // Action
        let solid: PolyhedralBoundedSolid | null = ring.exportToPolyhedralBoundedSolid();

        // Assert
        // The surface keeps its caps: 4 x 4 quadrilaterals as triangles, and 2 caps
        expect(ring.getPolygonCount()).toEqual(34);
        expect(solid).not.toBeNull();
        expect(PolyhedralBoundedSolidValidationEngine.validateIntermediate(solid!, false)).toBe(true);
        expect(solid!.getPolygonsList().size()).toEqual(32);
        expect(ExtrusionSurfaceTest.brepVolume(solid!)).toBeGreaterThan(0);
    }

    public AnOpenTubeExportsALamina(): void {
        // 1. Arrange
        let tube: ExtrusionSurface = ExtrusionSurfaceTest.defaultExtrusion(false);

        // Action
        let solid: PolyhedralBoundedSolid | null = tube.exportToPolyhedralBoundedSolid();

        // Assert
        expect(solid).not.toBeNull();
        expect(PolyhedralBoundedSolidValidationEngine.validateIntermediate(solid!, false)).toBe(true);
        expect(solid!.getPolygonsList().size()).toEqual(16);
        expect(JavaMath.abs(ExtrusionSurfaceTest.brepVolume(solid!) - 0.0)).toBeLessThanOrEqual(
            ExtrusionSurfaceTest.TOLERANCE,
        );
    }
}

describe("ExtrusionSurfaceTest", () => {
    it("TheDefaultIsACappedBoxLookingOut", () => {
        new ExtrusionSurfaceTest().TheDefaultIsACappedBoxLookingOut();
    });
    it("ScaleOrientationAndAStraightSpineAlongX", () => {
        new ExtrusionSurfaceTest().ScaleOrientationAndAStraightSpineAlongX();
    });
    it("OrientationTwistsTheCrossSection", () => {
        new ExtrusionSurfaceTest().OrientationTwistsTheCrossSection();
    });
    it("AClosedRingExportsASolidUsableInCsg", () => {
        new ExtrusionSurfaceTest().AClosedRingExportsASolidUsableInCsg();
    });
    it("CapsOfAClosedSpineCancelOutInTheBrep", () => {
        new ExtrusionSurfaceTest().CapsOfAClosedSpineCancelOutInTheBrep();
    });
    it("AnOpenTubeExportsALamina", () => {
        new ExtrusionSurfaceTest().AnOpenTubeExportsALamina();
    });
});
