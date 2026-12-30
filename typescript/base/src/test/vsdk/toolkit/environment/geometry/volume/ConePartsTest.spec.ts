import { describe, expect, it } from "vitest";
import { Math as JavaMath } from "java/lang/Math.js";
import { Box } from "vsdk/toolkit/environment/geometry/volume/Box.js";
import { Cone } from "vsdk/toolkit/environment/geometry/volume/Cone.js";
import { CsgBodyOperand } from "vsdk/toolkit/environment/scene/csg/CsgBodyOperand.js";
import { CsgOperation } from "vsdk/toolkit/environment/scene/csg/CsgOperation.js";
import { CsgRayClassification } from "vsdk/toolkit/environment/scene/csg/CsgRayClassification.js";
import { CsgRothRayClassifier } from "vsdk/toolkit/environment/scene/csg/CsgRothRayClassifier.js";
import { CsgTree } from "vsdk/toolkit/environment/scene/csg/CsgTree.js";
import { Geometry } from "vsdk/toolkit/environment/geometry/Geometry.js";
import { GeometryContainment } from "vsdk/toolkit/environment/geometry/element/GeometryContainment.js";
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
import { RaySolidClassification } from "vsdk/toolkit/environment/geometry/element/RaySolidClassification.js";
import { RaySolidQueryStatus } from "vsdk/toolkit/environment/geometry/element/RaySolidQueryStatus.js";
import { SimpleBody } from "vsdk/toolkit/environment/scene/SimpleBody.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import type { _PolyhedralBoundedSolidFace } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.js";
import type { _PolyhedralBoundedSolidHalfEdge } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.js";

class ConePartsTest {
    private static frustumWith(parts: number): Cone {
        // Radius 2 at z = 0, 1 at z = 2: the side is at radius 1.5 at z = 1
        return new Cone(
            2,
            1,
            2,
            (parts & ConePartsTest.SIDE) !== 0,
            (parts & ConePartsTest.BOTTOM) !== 0,
            (parts & ConePartsTest.TOP) !== 0,
        );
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

    private static readonly SIDE: number = 1;

    private static readonly BOTTOM: number = 2;

    private static readonly TOP: number = 4;

    private static readonly down: Ray = Ray.fromAffine(new Vector3Dd(0.5, 0.25, 5), new Vector3Dd(0, 0, -1));

    private static readonly across: Ray = Ray.fromAffine(new Vector3Dd(5, 0, 1), new Vector3Dd(-1, 0, 0));

    public OnlyTheClosedCombinationIsASolid(): void {
        for (let parts: number = 0; parts < 8; parts++) {
            // 1. Arrange
            let cone: Cone = ConePartsTest.frustumWith(parts);

            // Action
            let closed: boolean = cone.isClosed();

            // Assert
            expect(
                parts === (ConePartsTest.SIDE | ConePartsTest.BOTTOM | ConePartsTest.TOP),
                String("parts " + parts),
            ).toEqual(closed);
            expect((parts & ConePartsTest.SIDE) !== 0).toEqual(cone.hasSide());
            expect((parts & ConePartsTest.BOTTOM) !== 0).toEqual(cone.hasBottom());
            expect((parts & ConePartsTest.TOP) !== 0).toEqual(cone.hasTop());
        }
        // A disk of radius 0 is not needed to close the cone
        expect(new Cone(1, 0, 2, true, true, false).isClosed()).toBe(true);
        expect(new Cone(0, 1, 2, true, false, true).isClosed()).toBe(true);
        expect(new Cone(1, 0, 2, true, false, true).isClosed()).toBe(false);
    }

    public RaysHitOnlyThePartsThatArePresent(): void {
        for (let parts: number = 0; parts < 8; parts++) {
            // 1. Arrange
            let cone: Cone = ConePartsTest.frustumWith(parts);
            let downExpected: number =
                (parts & ConePartsTest.TOP) !== 0 ? 3.0 : (parts & ConePartsTest.BOTTOM) !== 0 ? 5.0 : -1.0;
            let acrossExpected: number = (parts & ConePartsTest.SIDE) !== 0 ? 3.5 : -1.0;
            let detail: RayHit = new RayHit(RayHit.DETAIL_POINT | RayHit.DETAIL_NORMAL, false);
            let boundary: RayBoundary = new RayBoundary();

            // Action
            let downT: number = ConePartsTest.firstHit(cone, ConePartsTest.down);
            let acrossT: number = ConePartsTest.firstHit(cone, ConePartsTest.across);
            let status: RayFirstHitStatus = cone.queryFirstHit(
                ConePartsTest.across,
                new RayCrossingQuery(0, 100),
                detail,
                boundary,
            );
            // From just after the first side hit, the side is hit again at x = -1.5
            let second: RayHit = new RayHit();
            let secondStatus: RayFirstHitStatus = cone.queryFirstHit(
                ConePartsTest.across,
                new RayCrossingQuery(3.6, 100),
                second,
            );

            // Assert
            expect(JavaMath.abs(downExpected - downT), String("parts " + parts)).toBeLessThanOrEqual(
                ConePartsTest.TOLERANCE,
            );
            expect(JavaMath.abs(acrossExpected - acrossT), String("parts " + parts)).toBeLessThanOrEqual(
                ConePartsTest.TOLERANCE,
            );
            if ((parts & ConePartsTest.SIDE) !== 0) {
                expect(status).toEqual(RayFirstHitStatus.Hit);
                expect(JavaMath.abs(boundary.getT() - 3.5)).toBeLessThanOrEqual(ConePartsTest.TOLERANCE);
                expect(
                    JavaMath.abs(
                        detail
                            .getPoint()
                            .subtract(new Vector3Dd(1.5, 0, 1))
                            .length() - 0.0,
                    ),
                ).toBeLessThanOrEqual(ConePartsTest.TOLERANCE);
                // The side leans in by 1/2 per unit of height
                expect(
                    JavaMath.abs(
                        detail
                            .getNormal()
                            .subtract(new Vector3Dd(2, 0, 1).normalized())
                            .length() - 0.0,
                    ),
                ).toBeLessThanOrEqual(ConePartsTest.TOLERANCE);
                expect(secondStatus).toEqual(RayFirstHitStatus.Hit);
                expect(JavaMath.abs(second.getHitDistance() - 6.5)).toBeLessThanOrEqual(ConePartsTest.TOLERANCE);
            } else {
                expect(status).toEqual(RayFirstHitStatus.Miss);
                expect(secondStatus).toEqual(RayFirstHitStatus.Miss);
            }
        }
    }

    public CrossingsEnterAndLeaveOnlyTheClosedCone(): void {
        for (let parts: number = 0; parts < 8; parts++) {
            // 1. Arrange
            let cone: Cone = ConePartsTest.frustumWith(parts);
            let acrossCrossings: RayCrossingTestCollector = new RayCrossingTestCollector();
            let downCrossings: RayCrossingTestCollector = new RayCrossingTestCollector();

            // Action
            let support1: RayCrossingSupport = cone.emitRayCrossings(
                ConePartsTest.across,
                new RayCrossingQuery(0, 100),
                acrossCrossings,
            );
            let support2: RayCrossingSupport = cone.emitRayCrossings(
                ConePartsTest.down,
                new RayCrossingQuery(0, 100),
                downCrossings,
            );

            // Assert
            expect(support1).toEqual(RayCrossingSupport.Supported);
            expect(support2).toEqual(RayCrossingSupport.Supported);
            let disks: number =
                ((parts & ConePartsTest.BOTTOM) !== 0 ? 1 : 0) + ((parts & ConePartsTest.TOP) !== 0 ? 1 : 0);
            expect((parts & ConePartsTest.SIDE) !== 0 ? 2 : 0, String("parts " + parts)).toEqual(
                acrossCrossings.roots.size(),
            );
            expect(disks, String("parts " + parts)).toEqual(downCrossings.roots.size());
            let closed: boolean = parts === (ConePartsTest.SIDE | ConePartsTest.BOTTOM | ConePartsTest.TOP);
            for (let i: number = 0; i < acrossCrossings.roots.size(); i++) {
                expect(JavaMath.abs((i === 0 ? 3.5 : 6.5) - acrossCrossings.roots.get(i))).toBeLessThanOrEqual(
                    ConePartsTest.TOLERANCE,
                );
                let expected: RayCrossingKind = !closed
                    ? RayCrossingKind.Tangent
                    : i === 0
                      ? RayCrossingKind.Entering
                      : RayCrossingKind.Leaving;
                expect(expected).toEqual(acrossCrossings.kinds.get(i));
            }
            if (disks === 2) {
                expect(JavaMath.abs(downCrossings.roots.get(0) - 3.0)).toBeLessThanOrEqual(ConePartsTest.TOLERANCE);
                expect(JavaMath.abs(downCrossings.roots.get(1) - 5.0)).toBeLessThanOrEqual(ConePartsTest.TOLERANCE);
            }
        }
    }

    public RothClassificationOnlyForTheClosedCone(): void {
        for (let parts: number = 0; parts < 8; parts++) {
            // 1. Arrange
            let cone: Cone = ConePartsTest.frustumWith(parts);
            let result: RaySolidClassification = new RaySolidClassification();

            // Action
            let status: RaySolidQueryStatus = cone.classifyRay(
                ConePartsTest.across,
                new RayCrossingQuery(0, 100),
                result,
            );
            let center: GeometryContainment = cone.classifyPoint(new Vector3Dd(0, 0, 1), 1e-6);
            let legacyCenter: number = cone.doContainmentTest(new Vector3Dd(0, 0, 1), 1e-6);
            let legacyOnBottom: number = cone.doContainmentTest(new Vector3Dd(0.5, 0, 0), 1e-6);
            let legacyOnSide: number = cone.doContainmentTest(new Vector3Dd(0, 1.5, 1), 1e-6);

            // Assert
            if (parts === (ConePartsTest.SIDE | ConePartsTest.BOTTOM | ConePartsTest.TOP)) {
                expect(status).toEqual(RaySolidQueryStatus.Supported);
                expect(result.getBoundaries().size()).toEqual(2);
                expect(result.getInsideSegments().size()).toEqual(3);
                expect(JavaMath.abs(result.getBoundaries().get(0).getT() - 3.5)).toBeLessThanOrEqual(
                    ConePartsTest.TOLERANCE,
                );
                expect(JavaMath.abs(result.getBoundaries().get(1).getT() - 6.5)).toBeLessThanOrEqual(
                    ConePartsTest.TOLERANCE,
                );
                expect(result.getInsideSegments().get(0)).toBe(false);
                expect(result.getInsideSegments().get(1)).toBe(true);
                expect(result.getInsideSegments().get(2)).toBe(false);
                expect(center).toEqual(GeometryContainment.Inside);
                expect(legacyCenter).toEqual(Geometry.INSIDE);
            } else {
                expect(status, String("parts " + parts)).toEqual(RaySolidQueryStatus.Unsupported);
                expect(result.getBoundaries().size()).toEqual(0);
                expect(center).toEqual(GeometryContainment.Unsupported);
                // An open cone has no interior, only its surface
                expect(legacyCenter).toEqual(Geometry.OUTSIDE);
                expect((parts & ConePartsTest.BOTTOM) !== 0 ? Geometry.LIMIT : Geometry.OUTSIDE).toEqual(
                    legacyOnBottom,
                );
                expect((parts & ConePartsTest.SIDE) !== 0 ? Geometry.LIMIT : Geometry.OUTSIDE).toEqual(legacyOnSide);
            }
        }
    }

    public ClassifiesRaysThroughTangentToAndMissingTheClosedCone(): void {
        // 1. Arrange
        let cone: Cone = new Cone(1, 0, 2);
        // Down the axis from above the apex; along the side line x = 1 - z/2 from outside; far away
        let axis: Ray = Ray.fromAffine(new Vector3Dd(0, 0, 3), new Vector3Dd(0, 0, -1));
        let grazing: Ray = Ray.fromAffine(new Vector3Dd(1, -3, 0), new Vector3Dd(0, 1, 0));
        let miss: Ray = Ray.fromAffine(new Vector3Dd(5, 5, 1), new Vector3Dd(0, 1, 0));
        let a: RaySolidClassification = new RaySolidClassification();
        let g: RaySolidClassification = new RaySolidClassification();
        let m: RaySolidClassification = new RaySolidClassification();

        // Action
        let s1: RaySolidQueryStatus = cone.classifyRay(axis, new RayCrossingQuery(0, 10), a);
        let s2: RaySolidQueryStatus = cone.classifyRay(grazing, new RayCrossingQuery(0, 10), g);
        let s3: RaySolidQueryStatus = cone.classifyRay(miss, new RayCrossingQuery(0, 10), m);
        // Starting inside the cone, below the apex
        let inside: RaySolidClassification = new RaySolidClassification();
        let s4: RaySolidQueryStatus = cone.classifyRay(axis, new RayCrossingQuery(2, 10), inside);

        // Assert
        expect(s1).toEqual(RaySolidQueryStatus.Supported);
        expect(a.getBoundaries().size()).toEqual(2);
        expect(JavaMath.abs(a.getBoundaries().get(0).getT() - 1.0)).toBeLessThanOrEqual(ConePartsTest.TOLERANCE);
        expect(JavaMath.abs(a.getBoundaries().get(1).getT() - 3.0)).toBeLessThanOrEqual(ConePartsTest.TOLERANCE);
        // A line touching the rim encloses no interior
        expect(s2).toEqual(RaySolidQueryStatus.Supported);
        expect(g.getBoundaries().size()).toEqual(0);
        expect(g.getInsideSegments().get(0)).toBe(false);
        expect(s3).toEqual(RaySolidQueryStatus.Supported);
        expect(m.getBoundaries().size()).toEqual(0);
        expect(s4).toEqual(RaySolidQueryStatus.Supported);
        expect(inside.getInsideSegments().get(0)).toBe(true);
        expect(inside.getBoundaries().size()).toEqual(1);
        expect(JavaMath.abs(inside.getBoundaries().get(0).getT() - 3.0)).toBeLessThanOrEqual(ConePartsTest.TOLERANCE);
    }

    public TheClosedConeTakesPartInCsgWithABox(): void {
        // 1. Arrange
        // A cylinder of radius 1 from z = 0 to 2 and a box from x = 0 to 2 around it
        let cylinder: SimpleBody = new SimpleBody();
        let box: SimpleBody = new SimpleBody();
        cylinder.setGeometry(new Cone(1, 1, 2));
        box.setGeometry(new Box(new Vector3Dd(0, -1, 0), new Vector3Dd(2, 1, 2)));
        let c: CsgBodyOperand = new CsgBodyOperand(cylinder);
        let b: CsgBodyOperand = new CsgBodyOperand(box);
        let unionTree: CsgTree = new CsgTree(CsgOperation.UNION);
        let difference: CsgTree = new CsgTree(CsgOperation.DIFFERENCE);
        expect(unionTree.addOperand(c)).toBe(true);
        expect(unionTree.addOperand(b)).toBe(true);
        expect(difference.addOperand(c)).toBe(true);
        expect(difference.addOperand(b)).toBe(true);
        let alongX: Ray = Ray.fromAffine(new Vector3Dd(-3, 0, 1), new Vector3Dd(1, 0, 0));
        let u: CsgRayClassification = new CsgRayClassification();
        let d: CsgRayClassification = new CsgRayClassification();

        // Action
        let s1: RaySolidQueryStatus = CsgRothRayClassifier.classify(unionTree, alongX, new RayCrossingQuery(0, 20), u);
        let s2: RaySolidQueryStatus = CsgRothRayClassifier.classify(difference, alongX, new RayCrossingQuery(0, 20), d);

        // Assert
        expect(s1).toEqual(RaySolidQueryStatus.Supported);
        expect(u.getSolid().getBoundaries().size()).toEqual(2);
        expect(JavaMath.abs(u.getSolid().getBoundaries().get(0).getT() - 2.0)).toBeLessThanOrEqual(
            ConePartsTest.TOLERANCE,
        );
        expect(JavaMath.abs(u.getSolid().getBoundaries().get(1).getT() - 5.0)).toBeLessThanOrEqual(
            ConePartsTest.TOLERANCE,
        );
        expect(s2).toEqual(RaySolidQueryStatus.Supported);
        expect(d.getSolid().getBoundaries().size()).toEqual(2);
        expect(JavaMath.abs(d.getSolid().getBoundaries().get(0).getT() - 2.0)).toBeLessThanOrEqual(
            ConePartsTest.TOLERANCE,
        );
        expect(JavaMath.abs(d.getSolid().getBoundaries().get(1).getT() - 3.0)).toBeLessThanOrEqual(
            ConePartsTest.TOLERANCE,
        );

        // An open cylinder cannot take part
        let open: SimpleBody = new SimpleBody();
        open.setGeometry(new Cone(1, 1, 2, true, false, true));
        let o: CsgBodyOperand = new CsgBodyOperand(open);
        let openUnion: CsgTree = new CsgTree(CsgOperation.UNION);
        expect(openUnion.addOperand(o)).toBe(true);
        expect(openUnion.addOperand(b)).toBe(true);
        let ou: CsgRayClassification = new CsgRayClassification();
        expect(CsgRothRayClassifier.classify(openUnion, alongX, new RayCrossingQuery(0, 20), ou)).toEqual(
            RaySolidQueryStatus.Unsupported,
        );
    }

    public ExportsAValidBrepForEveryCombination(): void {
        // Shells, faces and vertices with n sides; -1: the closed solid, not counted
        let n: number = 24;
        let expected: Int32Array[] = [
            new Int32Array([0, 0, 0]),
            new Int32Array([1, -1, -1]),
            new Int32Array([1, 2, n]),
            new Int32Array([1, 2 * n + 2, 3 * n]),
            new Int32Array([1, 2, n]),
            new Int32Array([1, 2 * n + 2, 3 * n]),
            new Int32Array([2, 4, 2 * n]),
            new Int32Array([1, -1, -1]),
        ];
        for (let parts: number = 0; parts < 8; parts++) {
            // 1. Arrange
            let cone: Cone = ConePartsTest.frustumWith(parts);

            // Action
            let solid: PolyhedralBoundedSolid = cone.exportToPolyhedralBoundedSolid(n, 1);
            let summary: PolyhedralBoundedSolidTopologySummary = PolyhedralBoundedSolidTopologySummary.from(solid);

            // Assert
            if (parts !== 0) {
                expect(
                    PolyhedralBoundedSolidValidationEngine.validateIntermediate(solid, false),
                    String("parts " + parts),
                ).toBe(true);
            }
            expect(expected[parts]![0], String("parts " + parts)).toEqual(summary.getShellCount());
            if (expected[parts]![1]! >= 0) {
                expect(expected[parts]![1], String("parts " + parts)).toEqual(summary.getFaceCount());
                expect(expected[parts]![2], String("parts " + parts)).toEqual(summary.getVertexCount());
            }
            // Only the closed cone encloses a volume: the frustum's is 14 pi / 3
            let volume: number = parts === 7 ? (14.0 * Math.PI) / 3.0 : 0.0;
            expect(
                JavaMath.abs(volume - ConePartsTest.brepVolume(solid)),
                String("parts " + parts),
            ).toBeLessThanOrEqual((0.02 * 14.0 * Math.PI) / 3.0);
            // The B-rep is hit where the cone is, within the chord of its polygons
            if (parts !== 0) {
                expect(
                    JavaMath.abs(
                        ConePartsTest.firstHit(cone, ConePartsTest.down) -
                            ConePartsTest.firstHit(solid, ConePartsTest.down),
                    ),
                    String("parts " + parts),
                ).toBeLessThanOrEqual(0.02);
                expect(
                    JavaMath.abs(
                        ConePartsTest.firstHit(cone, ConePartsTest.across) -
                            ConePartsTest.firstHit(solid, ConePartsTest.across),
                    ),
                    String("parts " + parts),
                ).toBeLessThanOrEqual(0.02);
            }
        }
    }

    public ExportsTheCupsOfACylinderAndTheDiskOfAConeWithApex(): void {
        // 1. Arrange
        let cup: Cone = new Cone(1.5, 1.5, 3, true, true, false);
        let apexUp: Cone = new Cone(1, 0, 2, false, true, true);

        // Action
        let cupSolid: PolyhedralBoundedSolid = cup.exportToPolyhedralBoundedSolid(12, 1);
        let disk: PolyhedralBoundedSolid = apexUp.exportToPolyhedralBoundedSolid(12, 1);
        // withCaps false keeps only the side
        let none: PolyhedralBoundedSolid = apexUp.exportToPolyhedralBoundedSolid(12, 1, false);

        // Assert
        expect(PolyhedralBoundedSolidValidationEngine.validateIntermediate(cupSolid, false)).toBe(true);
        expect(cupSolid.getPolygonsList().size()).toEqual(26);
        expect(JavaMath.abs(ConePartsTest.brepVolume(cupSolid) - 0.0)).toBeLessThanOrEqual(1e-9);
        // The top disk of radius 0 does not exist
        expect(disk.getPolygonsList().size()).toEqual(2);
        expect(none.getPolygonsList().size()).toEqual(0);
    }
}

describe("ConePartsTest", () => {
    it("OnlyTheClosedCombinationIsASolid", () => {
        new ConePartsTest().OnlyTheClosedCombinationIsASolid();
    });
    it("RaysHitOnlyThePartsThatArePresent", () => {
        new ConePartsTest().RaysHitOnlyThePartsThatArePresent();
    });
    it("CrossingsEnterAndLeaveOnlyTheClosedCone", () => {
        new ConePartsTest().CrossingsEnterAndLeaveOnlyTheClosedCone();
    });
    it("RothClassificationOnlyForTheClosedCone", () => {
        new ConePartsTest().RothClassificationOnlyForTheClosedCone();
    });
    it("ClassifiesRaysThroughTangentToAndMissingTheClosedCone", () => {
        new ConePartsTest().ClassifiesRaysThroughTangentToAndMissingTheClosedCone();
    });
    it("TheClosedConeTakesPartInCsgWithABox", () => {
        new ConePartsTest().TheClosedConeTakesPartInCsgWithABox();
    });
    it("ExportsAValidBrepForEveryCombination", () => {
        new ConePartsTest().ExportsAValidBrepForEveryCombination();
    });
    it("ExportsTheCupsOfACylinderAndTheDiskOfAConeWithApex", () => {
        new ConePartsTest().ExportsTheCupsOfACylinderAndTheDiskOfAConeWithApex();
    });
});
