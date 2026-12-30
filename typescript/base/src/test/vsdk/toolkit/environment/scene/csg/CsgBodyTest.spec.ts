// Port of cpp/base/src/test/vsdk/toolkit/environment/scene/csg/CsgBodyTest.cpp
import { describe, it } from "vitest";
import { expectEq, expectFalse, expectGe, expectLe, expectNear, expectTrue } from "../../../GTestAssertions.js";
import { CsgBody } from "vsdk/toolkit/environment/scene/csg/CsgBody.js";
import { CsgBodyEvaluator } from "vsdk/toolkit/environment/scene/csg/CsgBodyEvaluator.js";
import { CsgOperation } from "vsdk/toolkit/environment/scene/csg/CsgOperation.js";
import { GeometryBounds } from "vsdk/toolkit/environment/geometry/element/GeometryBounds.js";
import { GeometryContainment } from "vsdk/toolkit/environment/geometry/element/GeometryContainment.js";
import { Ray } from "vsdk/toolkit/environment/geometry/element/Ray.js";
import { RayCrossingQuery } from "vsdk/toolkit/environment/geometry/element/RayCrossingQuery.js";
import { RayHit } from "vsdk/toolkit/environment/geometry/element/RayHit.js";
import { RaySolidClassification } from "vsdk/toolkit/environment/geometry/element/RaySolidClassification.js";
import { RaySolidQueryStatus } from "vsdk/toolkit/environment/geometry/element/RaySolidQueryStatus.js";
import { SimpleBody } from "vsdk/toolkit/environment/scene/SimpleBody.js";
import { SimpleMaterial } from "vsdk/toolkit/environment/material/SimpleMaterial.js";
import { Sphere } from "vsdk/toolkit/environment/geometry/volume/Sphere.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";

describe("CsgBodyTest", () => {
    it("DifferenceHitsCarryLeafNormalsMaterialsAndPlacement", () => {
        // 1. Arrange
        const hit = new RayHit(RayHit.DETAIL_POINT | RayHit.DETAIL_NORMAL, false);
        const bounds = new GeometryBounds();
        const solid = new RaySolidClassification();

        // Action
        const body = new CsgBody(CsgOperation.DIFFERENCE, CsgBodyEvaluator.ROTH);
        const outer = new SimpleBody();
        outer.setGeometry(new Sphere(2));
        outer.setMaterial(new SimpleMaterial());
        const hole = new SimpleBody();
        hole.setGeometry(new Sphere(1));
        hole.setMaterial(new SimpleMaterial());
        hole.setPosition(new Vector3Dd(1.5, 0, 0));
        const isOuterLeafAdded = body.addLeaf(0, outer);
        const isHoleLeafAdded = body.addLeaf(0, hole);
        const isThirdLeafAdded = body.addLeaf(3, new SimpleBody());
        const nodeIndex = body.addNode(5, CsgOperation.UNION);

        // Assert
        expectTrue(isOuterLeafAdded);
        expectTrue(isHoleLeafAdded);
        expectFalse(isThirdLeafAdded);
        expectEq(-1, nodeIndex);
        expectEq(2, body.getLeafCount());

        // Action
        const isFirstHit = body.doIntersectionFirstHit(
            Ray.fromAffine(new Vector3Dd(-5, 0, 0), new Vector3Dd(1, 0, 0)),
            hit,
        );

        // Assert
        expectTrue(isFirstHit);
        expectNear(3, hit.getHitDistance(), 1e-12);
        expectNear(-1, hit.getNormal().x(), 1e-12);
        expectNear(-2, hit.getPoint().x(), 1e-12);
        expectEq(outer.getMaterial(), body.getAppearance(hit.getMaterialIndex()).getMaterial());

        // Action
        hit.reset(RayHit.DETAIL_POINT | RayHit.DETAIL_NORMAL);
        const isSecondHit = body.doIntersectionFirstHit(
            Ray.fromAffine(new Vector3Dd(5, 0, 0), new Vector3Dd(-1, 0, 0)),
            hit,
        );

        // Assert
        expectTrue(isSecondHit);
        expectNear(4.5, hit.getHitDistance(), 1e-12);
        expectNear(1, hit.getNormal().x(), 1e-12);
        expectEq(hole.getMaterial(), body.getAppearance(hit.getMaterialIndex()).getMaterial());

        // Action
        body.setPosition(new Vector3Dd(0, 0, 10));
        const isThirdHit = body.doIntersectionFirstHit(
            Ray.fromAffine(new Vector3Dd(-5, 0, 0), new Vector3Dd(1, 0, 0)),
            hit,
        );
        hit.reset(RayHit.DETAIL_POINT | RayHit.DETAIL_NORMAL);
        const isFourthHit = body.doIntersectionFirstHit(
            Ray.fromAffine(new Vector3Dd(-5, 0, 10), new Vector3Dd(1, 0, 0)),
            hit,
        );
        body.getWorldBounds(bounds);
        const firstContainment = body.classifyPointCertified(new Vector3Dd(-1, 0, 10), 1e-9);
        const secondContainment = body.classifyPointCertified(new Vector3Dd(1.5, 0, 10), 1e-9);
        const solidStatus = body.classifyRay(
            Ray.fromAffine(new Vector3Dd(-5, 0, 10), new Vector3Dd(1, 0, 0)),
            new RayCrossingQuery(0, 20),
            solid,
        );

        // Assert
        expectFalse(isThirdHit);
        expectTrue(isFourthHit);
        expectNear(3, hit.getHitDistance(), 1e-12);
        expectNear(10, hit.getPoint().z(), 1e-12);
        expectEq(GeometryBounds.Kind.Finite, bounds.getKind());
        expectLe(bounds.getMinimum().z(), 8);
        expectGe(bounds.getMaximum().z(), 12);
        expectEq(GeometryContainment.Inside, firstContainment);
        expectEq(GeometryContainment.Outside, secondContainment);
        expectEq(RaySolidQueryStatus.Supported, solidStatus);
        expectEq(2, solid.getBoundaries().size());
        expectNear(3, solid.getBoundaries().get(0)!.getT(), 1e-12);
        expectNear(5.5, solid.getBoundaries().get(1)!.getT(), 1e-12);
    });

    it("EvaluatorsDifferOnNestedUnionInternalSurfaces", () => {
        // 1. Arrange
        const bodies: CsgBody[] = [
            new CsgBody(CsgOperation.DIFFERENCE, CsgBodyEvaluator.ROTH),
            new CsgBody(CsgOperation.DIFFERENCE, CsgBodyEvaluator.CROSSING_MEMBERSHIP),
        ];
        const roth = new RayHit(RayHit.DETAIL_POINT | RayHit.DETAIL_NORMAL, false);
        const pov = new RayHit(RayHit.DETAIL_POINT | RayHit.DETAIL_NORMAL, false);
        const fromHole = Ray.fromAffine(new Vector3Dd(0, 0, 0), new Vector3Dd(1, 0, 0));

        for (let i = 0; i < 2; ++i) {
            const outer = new SimpleBody();
            outer.setGeometry(new Sphere(5));
            const left = new SimpleBody();
            left.setGeometry(new Sphere(2));
            left.setPosition(new Vector3Dd(-1, 0, 0));
            const right = new SimpleBody();
            right.setGeometry(new Sphere(2));
            right.setPosition(new Vector3Dd(1, 0, 0));
            const isOuterLeafAdded = bodies[i].addLeaf(0, outer);
            const holes = bodies[i].addNode(0, CsgOperation.UNION);
            const isLeftLeafAdded = bodies[i].addLeaf(holes, left);
            const isRightLeafAdded = bodies[i].addLeaf(holes, right);
            const outside = new RayHit(RayHit.DETAIL_NONE, false);

            // Action
            const isHit = bodies[i].doIntersectionFirstHit(
                Ray.fromAffine(new Vector3Dd(-10, 0, 0), new Vector3Dd(1, 0, 0)),
                outside,
            );

            // Assert
            expectTrue(isOuterLeafAdded);
            expectEq(1, holes);
            expectTrue(isLeftLeafAdded);
            expectTrue(isRightLeafAdded);
            expectTrue(isHit);
            expectNear(5, outside.getHitDistance(), 1e-12);
        }

        // Action
        const isRothHit = bodies[0].doIntersectionFirstHit(fromHole, roth);
        const isPovHit = bodies[1].doIntersectionFirstHit(fromHole, pov);

        // Assert
        expectTrue(isRothHit);
        expectTrue(isPovHit);
        expectNear(3, roth.getHitDistance(), 1e-12);
        expectNear(1, pov.getHitDistance(), 1e-12);
        expectNear(-1, roth.getNormal().x(), 1e-12);
        expectNear(-1, pov.getNormal().x(), 1e-12);
    });
});
