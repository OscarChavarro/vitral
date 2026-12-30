// Port of cpp/base/src/test/vsdk/toolkit/environment/scene/csg/CsgCrossingMembershipFilterTest.cpp
import { describe, it } from "vitest";
import { expectDoubleEq, expectEq, expectTrue } from "../../../GTestAssertions.js";
import { Box } from "vsdk/toolkit/environment/geometry/volume/Box.js";
import { CsgBodyOperand } from "vsdk/toolkit/environment/scene/csg/CsgBodyOperand.js";
import { CsgCrossingMembershipFilter } from "vsdk/toolkit/environment/scene/csg/CsgCrossingMembershipFilter.js";
import { CsgMembershipTest } from "vsdk/toolkit/environment/scene/csg/CsgMembershipTest.js";
import { CsgOperation } from "vsdk/toolkit/environment/scene/csg/CsgOperation.js";
import { CsgRaySurfaceEvents } from "vsdk/toolkit/environment/scene/csg/CsgRaySurfaceEvents.js";
import { CsgTree } from "vsdk/toolkit/environment/scene/csg/CsgTree.js";
import { Ray } from "vsdk/toolkit/environment/geometry/element/Ray.js";
import { RayCrossingQuery } from "vsdk/toolkit/environment/geometry/element/RayCrossingQuery.js";
import { RaySolidQueryStatus } from "vsdk/toolkit/environment/geometry/element/RaySolidQueryStatus.js";
import { SimpleBody } from "vsdk/toolkit/environment/scene/SimpleBody.js";
import { Sphere } from "vsdk/toolkit/environment/geometry/volume/Sphere.js";
import { UncertifiedTestBody } from "./UncertifiedTestBody.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";

const alongX = Ray.fromAffine(new Vector3Dd(-3, 0, 0), new Vector3Dd(1, 0, 0));

describe("CsgCrossingMembershipFilterTest", () => {
    it("PovHeuristicKeepsUnionInternalSurfaces", () => {
        // 1. Arrange
        const left = new SimpleBody();
        const right = new SimpleBody();
        left.setGeometry(new Sphere(1));
        right.setGeometry(new Sphere(1));
        right.setPosition(new Vector3Dd(1.5, 0, 0));
        const a = new CsgBodyOperand(left);
        const b = new CsgBodyOperand(right);
        const unionTree = new CsgTree(CsgOperation.UNION);
        const intersection = new CsgTree(CsgOperation.INTERSECTION);
        const difference = new CsgTree(CsgOperation.DIFFERENCE);
        const isUnionTreeAAdded = unionTree.addOperand(a);
        const isUnionTreeBAdded = unionTree.addOperand(b);
        const isIntersectionAAdded = intersection.addOperand(a);
        const isIntersectionBAdded = intersection.addOperand(b);
        const isDifferenceAAdded = difference.addOperand(a);
        const isDifferenceBAdded = difference.addOperand(b);
        const events = new CsgRaySurfaceEvents();
        const unionT = [2, 3.5, 4, 5.5];

        // Action
        const unionTreeSolidStatus = CsgCrossingMembershipFilter.select(
            unionTree,
            alongX,
            new RayCrossingQuery(0, 20),
            1e-9,
            events,
        );

        // Assert
        expectTrue(isUnionTreeAAdded);
        expectTrue(isUnionTreeBAdded);
        expectTrue(isIntersectionAAdded);
        expectTrue(isIntersectionBAdded);
        expectTrue(isDifferenceAAdded);
        expectTrue(isDifferenceBAdded);

        // Union keeps every operand event; Roth reports only 2 and 5.5.
        expectEq(RaySolidQueryStatus.Supported, unionTreeSolidStatus);
        expectEq(4, events.size());
        for (let i = 0; i < 4; ++i) expectDoubleEq(unionT[i], events.getT(i));

        // Action
        const intersectionSolidStatus = CsgCrossingMembershipFilter.select(
            intersection,
            alongX,
            new RayCrossingQuery(0, 20),
            1e-9,
            events,
        );

        // Assert
        expectEq(RaySolidQueryStatus.Supported, intersectionSolidStatus);
        expectEq(2, events.size());
        expectDoubleEq(3.5, events.getT(0));
        expectDoubleEq(4, events.getT(1));
        expectEq(1, events.get(0)!.getLeafIndex());
        expectEq(0, events.get(1)!.getLeafIndex());

        // Action
        const differenceSolidStatus = CsgCrossingMembershipFilter.select(
            difference,
            alongX,
            new RayCrossingQuery(0, 20),
            1e-9,
            events,
        );

        // Assert
        const hole = events.get(1)!;
        expectEq(RaySolidQueryStatus.Supported, differenceSolidStatus);
        expectEq(2, events.size());
        expectDoubleEq(2, events.getT(0));
        expectDoubleEq(3.5, events.getT(1));
        expectTrue(
            events
                .getLeaves()
                .get(hole.getLeafIndex())!
                .getClassification()
                .getBoundaries()
                .get(hole.getBoundaryIndex())!
                .isNormalReversed(),
        );
    });

    it("BoundaryMembershipKeepsCoincidentFacesAndUncertaintyFails", () => {
        // 1. Arrange
        // An uncertified sibling only matters to the certified membership test.
        const previous = CsgCrossingMembershipFilter.getMembershipTest();
        CsgCrossingMembershipFilter.setMembershipTest(CsgMembershipTest.CERTIFIED_BALL);

        // Action / Assert
        try {
            const first = new SimpleBody();
            const same = new SimpleBody();
            first.setGeometry(new Box(2, 2, 2));
            same.setGeometry(new Box(2, 2, 2));
            const a = new CsgBodyOperand(first);
            const c = new CsgBodyOperand(same);
            const identical = new CsgTree(CsgOperation.INTERSECTION);
            expectTrue(identical.addOperand(a));
            expectTrue(identical.addOperand(c));
            const events = new CsgRaySurfaceEvents();
            // Both coincident faces satisfy the boundary-inclusive membership; Roth
            // reports a single boundary for each pair.
            expectEq(
                RaySolidQueryStatus.Supported,
                CsgCrossingMembershipFilter.select(identical, alongX, new RayCrossingQuery(0, 20), 1e-9, events),
            );
            expectEq(4, events.size());
            expectDoubleEq(2, events.getT(0));
            expectDoubleEq(2, events.getT(1));
            expectEq(0, events.get(0)!.getLeafIndex());
            expectEq(1, events.get(1)!.getLeafIndex());

            const opaque = new UncertifiedTestBody();
            opaque.setGeometry(new Sphere(1));
            opaque.setPosition(new Vector3Dd(0.5, 0, 0));
            const u = new CsgBodyOperand(opaque);
            const uncertain = new CsgTree(CsgOperation.INTERSECTION);
            expectTrue(uncertain.addOperand(a));
            expectTrue(uncertain.addOperand(u));
            expectEq(
                RaySolidQueryStatus.Unsupported,
                CsgCrossingMembershipFilter.select(uncertain, alongX, new RayCrossingQuery(0, 20), 1e-9, events),
            );
            expectEq(0, events.size());

            // A proven exclusion by another sibling makes the uncertain one irrelevant.
            const far = new SimpleBody();
            far.setGeometry(new Sphere(0.5));
            far.setPosition(new Vector3Dd(0, 5, 0));
            const f = new CsgBodyOperand(far);
            const excluded = new CsgTree(CsgOperation.INTERSECTION);
            expectTrue(excluded.addOperand(a));
            expectTrue(excluded.addOperand(u));
            expectTrue(excluded.addOperand(f));
            const probe = new CsgTree(CsgOperation.UNION);
            expectTrue(probe.addOperand(a));
            expectEq(
                RaySolidQueryStatus.Supported,
                CsgCrossingMembershipFilter.select(excluded, alongX, new RayCrossingQuery(0, 20), 1e-9, events),
            );
            expectEq(0, events.size());
            expectEq(
                RaySolidQueryStatus.InvalidInput,
                CsgCrossingMembershipFilter.select(probe, alongX, new RayCrossingQuery(0, 20), -1, events),
            );
        } finally {
            CsgCrossingMembershipFilter.setMembershipTest(previous);
        }
    });
});
