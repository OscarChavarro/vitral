// Port of java/base/src/test/vsdk/toolkit/environment/geometry/volume/TubeTest.java
import { describe, expect, it } from "vitest";
import { expectNear } from "../../../GTestAssertions.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { Geometry } from "vsdk/toolkit/environment/geometry/Geometry.js";
import { Ray } from "vsdk/toolkit/environment/geometry/element/Ray.js";
import { RayCrossingQuery } from "vsdk/toolkit/environment/geometry/element/RayCrossingQuery.js";
import { RayHit } from "vsdk/toolkit/environment/geometry/element/RayHit.js";
import { RaySolidClassification } from "vsdk/toolkit/environment/geometry/element/RaySolidClassification.js";
import { RaySolidQueryStatus } from "vsdk/toolkit/environment/geometry/element/RaySolidQueryStatus.js";
import { Tube } from "vsdk/toolkit/environment/geometry/volume/Tube.js";
import type { PolyhedralBoundedSolid } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.js";
import { PolyhedralBoundedSolidTopologySummary } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidTopologySummary.js";
import { PolyhedralBoundedSolidValidationEngine } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidValidationEngine.js";
import type { _PolyhedralBoundedSolidFace } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.js";
import { StringBuilder } from "java/lang/StringBuilder.js";

/**
Exercises the `Tube` (axis along Z, base at z = 0): ray intersection, ray
classification, point containment, and its boundary representation built
with Euler operators, also for the washer (height 0) case.
*/
describe("TubeTest", () => {
    const TOLERANCE = 0.01;
    const EPS = 1e-9;

    function ray(ox: number, oy: number, oz: number, dx: number, dy: number, dz: number): Ray {
        return new Ray(new Vector3Dd(ox, oy, oz), new Vector3Dd(dx, dy, dz));
    }

    function fullHit(): RayHit {
        return new RayHit(RayHit.DETAIL_ALL, true);
    }

    it("given_tube_when_rayFromOutsideHitsExternalWall_then_normalPointsOut", () => {
        // 1. Arrange
        const tube = new Tube(1, 2, 3);
        const hit = fullHit();

        // Action
        const isHit = tube.doIntersectionFirstHit(ray(-5, 0, 1, 1, 0, 0), hit);

        // Assert
        expect(isHit).toBe(true);
        expectNear(3, hit.getRay()!.getT(), EPS);
        expectNear(-1, hit.getNormal().x(), EPS);
    });

    it("given_tube_when_rayStartsInHole_then_hitsInternalWallWithNormalToAxis", () => {
        // 1. Arrange
        const tube = new Tube(1, 2, 3);
        const hit = fullHit();

        // Action
        const isHit = tube.doIntersectionFirstHit(ray(0, 0, 1, 1, 0, 0), hit);

        // Assert
        expect(isHit).toBe(true);
        expectNear(1, hit.getRay()!.getT(), EPS);
        expectNear(-1, hit.getNormal().x(), EPS);
    });

    it("given_tube_when_verticalRayOverWallOrHole_then_capOrNothingIsHit", () => {
        // 1. Arrange
        const tube = new Tube(1, 2, 3);
        const hit = fullHit();

        // Action
        const isFirstHit = tube.doIntersectionFirstHit(ray(1.5, 0, 10, 0, 0, -1), hit);
        const isSecondHit = tube.doIntersectionFirstHit(ray(0.5, 0, 10, 0, 0, -1), fullHit());
        const isThirdHit = tube.doIntersectionFirstHit(ray(2.5, 0, 10, 0, 0, -1), fullHit());

        // Assert
        expect(isFirstHit).toBe(true);
        expectNear(7, hit.getRay()!.getT(), EPS);
        expectNear(1, hit.getNormal().z(), EPS);
        expect(isSecondHit).toBe(false);
        expect(isThirdHit).toBe(false);
    });

    it("given_solidCylinderTube_when_rayCrossesAxis_then_oneInterval", () => {
        // 1. Arrange
        const tube = new Tube(0, 2, 3);
        const c = new RaySolidClassification();

        // Action
        const solidStatus = tube.classifyRay(ray(-5, 0, 1, 1, 0, 0), new RayCrossingQuery(0, 100), c);

        // Assert
        expect(solidStatus).toBe(RaySolidQueryStatus.Supported);
        expect(c.getBoundaries().size()).toBe(2);
        expectNear(3, c.getBoundaries().get(0).getT(), EPS);
        expectNear(7, c.getBoundaries().get(1).getT(), EPS);
    });

    it("given_tube_when_rayCrossesHole_then_twoInteriorIntervals", () => {
        // 1. Arrange
        const tube = new Tube(1, 2, 3);
        const c = new RaySolidClassification();
        const expected = [3, 4, 6, 7];

        // Action
        const solidStatus = tube.classifyRay(ray(-5, 0, 1, 1, 0, 0), new RayCrossingQuery(0, 100), c);

        // Assert
        expect(solidStatus).toBe(RaySolidQueryStatus.Supported);
        expect(c.getInsideSegments().get(0)).toBe(false);
        expect(c.getBoundaries().size()).toBe(4);
        for (let i = 0; i < 4; i++) {
            expectNear(expected[i]!, c.getBoundaries().get(i).getT(), EPS);
            expect(c.getInsideSegments().get(i + 1)).toBe(i % 2 === 0);
        }
    });

    it("given_tube_when_queryStartsInsideWall_then_startsInside", () => {
        // 1. Arrange
        const tube = new Tube(1, 2, 3);
        const c = new RaySolidClassification();

        // Action
        tube.classifyRay(ray(-5, 0, 1, 1, 0, 0), new RayCrossingQuery(3.5, 100), c);

        // Assert
        expect(c.getInsideSegments().get(0)).toBe(true);
        expect(c.getBoundaries().size()).toBe(3);
        expectNear(4, c.getBoundaries().get(0).getT(), EPS);
    });

    it("given_tube_when_pointsClassified_then_wallHoleAndCapsAreRespected", () => {
        // 1. Arrange
        const tube = new Tube(1, 2, 3);

        // Action
        const firstContainment = tube.doContainmentTest(new Vector3Dd(1.5, 0, 1), TOLERANCE);
        const secondContainment = tube.doContainmentTest(new Vector3Dd(0, 0.5, 1), TOLERANCE);
        const thirdContainment = tube.doContainmentTest(new Vector3Dd(0, 1.0, 1), TOLERANCE);
        const fourthContainment = tube.doContainmentTest(new Vector3Dd(2.0, 0, 1), TOLERANCE);
        const fifthContainment = tube.doContainmentTest(new Vector3Dd(1.5, 0, 3), TOLERANCE);
        const sixthContainment = tube.doContainmentTest(new Vector3Dd(2.5, 0, 1), TOLERANCE);
        const seventhContainment = tube.doContainmentTest(new Vector3Dd(1.5, 0, -0.5), TOLERANCE);

        // Assert
        expect(firstContainment).toBe(Geometry.INSIDE);
        expect(secondContainment).toBe(Geometry.OUTSIDE);
        expect(thirdContainment).toBe(Geometry.LIMIT);
        expect(fourthContainment).toBe(Geometry.LIMIT);
        expect(fifthContainment).toBe(Geometry.LIMIT);
        expect(sixthContainment).toBe(Geometry.OUTSIDE);
        expect(seventhContainment).toBe(Geometry.OUTSIDE);
    });

    it("given_washer_when_raysAndPointsTested_then_onlyTheAnnulusIsHit", () => {
        // 1. Arrange
        const washer = new Tube(1, 2, 0);
        const c = new RaySolidClassification();

        // Action
        const hit = fullHit();

        // Assert
        expect(washer.isWasher()).toBe(true);

        // Action
        const isFirstHit = washer.doIntersectionFirstHit(ray(1.5, 0, 5, 0, 0, -1), hit);

        // Assert
        expect(isFirstHit).toBe(true);
        expectNear(5, hit.getRay()!.getT(), EPS);
        expectNear(1, hit.getNormal().z(), EPS);

        // Action
        const isSecondHit = washer.doIntersectionFirstHit(ray(1.5, 0, -5, 0, 0, 1), hit);
        const isThirdHit = washer.doIntersectionFirstHit(ray(0.5, 0, 5, 0, 0, -1), fullHit());
        const firstContainment = washer.doContainmentTest(new Vector3Dd(1.5, 0, 0), TOLERANCE);
        const secondContainment = washer.doContainmentTest(new Vector3Dd(0.5, 0, 0), TOLERANCE);
        washer.classifyRay(ray(1.5, 0, 5, 0, 0, -1), new RayCrossingQuery(0, 100), c);

        // Assert
        expect(isSecondHit).toBe(true);
        expectNear(-1, hit.getNormal().z(), EPS);
        expect(isThirdHit).toBe(false);
        expect(firstContainment).toBe(Geometry.LIMIT);
        expect(secondContainment).toBe(Geometry.OUTSIDE);
        expect(c.getBoundaries().isEmpty()).toBe(true);
    });

    function assertValidBrep(
        solid: PolyhedralBoundedSolid,
        expectedVertices: number,
        expectedEdges: number,
        expectedFaces: number,
    ): void {
        const topology = PolyhedralBoundedSolidTopologySummary.from(solid);

        expect(topology.getVertexCount()).toBe(expectedVertices);
        expect(topology.getEdgeCount()).toBe(expectedEdges);
        expect(topology.getFaceCount()).toBe(expectedFaces);
        expect(topology.getShellCount()).toBe(1);
        const msg = new StringBuilder();
        expect(PolyhedralBoundedSolidValidationEngine.validateStrict(solid, msg), msg.toString()).toBe(true);
    }

    it("given_tube_when_exportedToBrep_then_isValidSolidOfGenusOne", () => {
        // 1. Arrange
        const n = 12;

        // Action
        const solid = new Tube(1, 2, 3).exportToPolyhedralBoundedSolid(n);

        // Assert
        // Top and bottom annuli (one face each, with a ring) plus n external
        // and n internal side faces; V - E + F - (L - F) = 2 (S - H) with
        // one ring in each cap and genus 1
        assertValidBrep(solid, 4 * n, 6 * n, 2 * n + 2);
        for (let i = 0; i < solid.getPolygonsList().size(); i++) {
            const face = solid.getPolygonsList().get(i)!;
            const normal = face.getContainingPlane()!.getNormal();
            const p = face.getBoundariesList().get(0)!.getBoundaryStartHalfEdge()!.getStartingVertex().getPosition();
            const centroid = faceCentroid(face);
            if (Math.abs(normal.z()) > 0.5) {
                // Caps: outward along Z
                expect(Math.sign(normal.z())).toBe(p.z() > 1.5 ? 1.0 : -1.0);
            } else {
                // Walls: away from the axis outside, towards it inside
                const radial = normal.x() * centroid.x() + normal.y() * centroid.y();
                const rho = Math.hypot(centroid.x(), centroid.y());
                expect(Math.sign(radial)).toBe(rho > 1.5 ? 1.0 : -1.0);
            }
        }
    });

    it("given_washer_when_exportedToBrep_then_isLaminaWithHole", () => {
        // 1. Arrange
        const n = 12;

        // Action
        const solid = new Tube(1, 2, 0).exportToPolyhedralBoundedSolid(n);
        const topology = PolyhedralBoundedSolidTopologySummary.from(solid);

        // Assert
        expect(topology.getVertexCount()).toBe(2 * n);
        expect(topology.getEdgeCount()).toBe(2 * n);
        expect(topology.getFaceCount()).toBe(2);
        for (let i = 0; i < solid.getPolygonsList().size(); i++) {
            expect(solid.getPolygonsList().get(i)!.getBoundariesList().size()).toBe(2);
        }
    });

    it("given_solidCylinderTube_when_exportedToBrep_then_isValid", () => {
        // 1. Arrange
        const n = 12;

        // Action
        const exported = new Tube(0, 2, 3).exportToPolyhedralBoundedSolid(n);

        // Assert
        assertValidBrep(exported, 2 * n, 3 * n, n + 2);
    });

    function faceCentroid(face: _PolyhedralBoundedSolidFace): Vector3Dd {
        const start = face.getBoundariesList().get(0)!.getBoundaryStartHalfEdge()!;
        let he = start;
        let sum = new Vector3Dd(0, 0, 0);
        let count = 0;
        do {
            sum = sum.add(he.getStartingVertex().getPosition());
            count++;
            he = he.next()!;
        } while (he !== start);
        return sum.multiply(1.0 / count);
    }
});
