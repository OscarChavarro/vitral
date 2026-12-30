// Port of cpp/base/src/test/vsdk/toolkit/environment/scene/csg/CsgRothRayClassifierTest.cpp
import { describe, it } from "vitest";
import { expectDoubleEq, expectEq, expectFalse, expectGt, expectNe, expectTrue } from "../../../GTestAssertions.js";
import { AffinePlacementStatus } from "vsdk/toolkit/environment/scene/AffinePlacementStatus.js";
import { Box } from "vsdk/toolkit/environment/geometry/volume/Box.js";
import { CsgBodyOperand } from "vsdk/toolkit/environment/scene/csg/CsgBodyOperand.js";
import { CsgOperation } from "vsdk/toolkit/environment/scene/csg/CsgOperation.js";
import { CsgPlacedExpression } from "vsdk/toolkit/environment/scene/csg/CsgPlacedExpression.js";
import { CsgPointClassification } from "vsdk/toolkit/environment/scene/csg/CsgPointClassification.js";
import { CsgRayClassification } from "vsdk/toolkit/environment/scene/csg/CsgRayClassification.js";
import { CsgRothRayClassifier } from "vsdk/toolkit/environment/scene/csg/CsgRothRayClassifier.js";
import { CsgTestOperand } from "./CsgTestOperand.js";
import { CsgTree } from "vsdk/toolkit/environment/scene/csg/CsgTree.js";
import { GeometryContainment } from "vsdk/toolkit/environment/geometry/element/GeometryContainment.js";
import { Matrix4x4d } from "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.js";
import { PlanarHalfSpace } from "vsdk/toolkit/environment/geometry/volume/PlanarHalfSpace.js";
import { Ray } from "vsdk/toolkit/environment/geometry/element/Ray.js";
import { RayCrossingQuery } from "vsdk/toolkit/environment/geometry/element/RayCrossingQuery.js";
import { RaySolidQueryStatus } from "vsdk/toolkit/environment/geometry/element/RaySolidQueryStatus.js";
import { SimpleBody } from "vsdk/toolkit/environment/scene/SimpleBody.js";
import { Sphere } from "vsdk/toolkit/environment/geometry/volume/Sphere.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";

const alongX = Ray.fromAffine(new Vector3Dd(-3, 0, 0), new Vector3Dd(1, 0, 0));

describe("CsgRothRayClassifierTest", () => {
    it("CombinesTableThreeOperatorsWithOwners", () => {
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
        const result = new CsgRayClassification();

        // Action
        const unionTreeSolidStatus = CsgRothRayClassifier.classify(
            unionTree,
            alongX,
            new RayCrossingQuery(0, 20),
            result,
        );

        // Assert
        const u = result.getSolid();
        expectTrue(isUnionTreeAAdded);
        expectTrue(isUnionTreeBAdded);
        expectTrue(isIntersectionAAdded);
        expectTrue(isIntersectionBAdded);
        expectTrue(isDifferenceAAdded);
        expectTrue(isDifferenceBAdded);

        expectEq(RaySolidQueryStatus.Supported, unionTreeSolidStatus);
        expectEq(2, u.getBoundaries().size());
        expectEq(3, u.getInsideSegments().size());
        expectDoubleEq(2, u.getBoundaries().get(0)!.getT());
        expectDoubleEq(5.5, u.getBoundaries().get(1)!.getT());
        expectFalse(u.getInsideSegments().get(0));
        expectTrue(u.getInsideSegments().get(1));
        expectFalse(u.getInsideSegments().get(2));
        expectEq(2, result.getOwnerGroupCount());
        expectEq(1, result.getOwnerCount(0));
        expectEq(0, result.getOwner(0, 0)!.getLeafIndex());
        expectEq(1, result.getOwnerCount(1));
        expectEq(1, result.getOwner(1, 0)!.getLeafIndex());
        expectEq(a, result.getLeaves().get(0)!.getPath().getOperand(0));

        // Action
        const intersectionSolidStatus = CsgRothRayClassifier.classify(
            intersection,
            alongX,
            new RayCrossingQuery(0, 20),
            result,
        );

        // Assert
        expectEq(RaySolidQueryStatus.Supported, intersectionSolidStatus);
        expectEq(2, result.getSolid().getBoundaries().size());
        expectDoubleEq(3.5, result.getSolid().getBoundaries().get(0)!.getT());
        expectDoubleEq(4, result.getSolid().getBoundaries().get(1)!.getT());
        expectEq(1, result.getOwner(0, 0)!.getLeafIndex());
        expectEq(0, result.getOwner(1, 0)!.getLeafIndex());

        // Action
        const differenceSolidStatus = CsgRothRayClassifier.classify(
            difference,
            alongX,
            new RayCrossingQuery(0, 20),
            result,
        );

        // Assert
        const d = result.getSolid();
        expectEq(RaySolidQueryStatus.Supported, differenceSolidStatus);
        expectEq(2, d.getBoundaries().size());
        expectDoubleEq(2, d.getBoundaries().get(0)!.getT());
        expectDoubleEq(3.5, d.getBoundaries().get(1)!.getT());
        expectFalse(d.getBoundaries().get(0)!.isNormalReversed());
        expectTrue(d.getBoundaries().get(1)!.isNormalReversed());
        expectEq(1, result.getOwner(1, 0)!.getLeafIndex());
        expectTrue(result.getLeaves().get(1)!.getPath().isReversed());
    });

    it("CoincidentEventsGiveRegularizedResult", () => {
        // 1. Arrange
        const first = new SimpleBody();
        const second = new SimpleBody();
        const same = new SimpleBody();
        first.setGeometry(new Box(2, 2, 2));
        second.setGeometry(new Box(2, 2, 2));
        same.setGeometry(new Box(2, 2, 2));
        second.setPosition(new Vector3Dd(2, 0, 0));
        const a = new CsgBodyOperand(first);
        const b = new CsgBodyOperand(second);
        const c = new CsgBodyOperand(same);
        const result = new CsgRayClassification();

        const touching = new CsgTree(CsgOperation.UNION);
        const isTouchingAAdded = touching.addOperand(a);
        const isTouchingBAdded = touching.addOperand(b);

        // Action
        const touchingSolidStatus = CsgRothRayClassifier.classify(
            touching,
            alongX,
            new RayCrossingQuery(0, 20),
            result,
        );

        const faceContact = new CsgTree(CsgOperation.INTERSECTION);
        const isFaceContactAAdded = faceContact.addOperand(a);
        const isFaceContactBAdded = faceContact.addOperand(b);

        // Assert
        expectTrue(isTouchingAAdded);
        expectTrue(isTouchingBAdded);
        expectEq(RaySolidQueryStatus.Supported, touchingSolidStatus);
        expectEq(4.0, result.getLeaves().get(0)!.getClassification().getBoundaries().get(1)!.getT());
        expectEq(4.0, result.getLeaves().get(1)!.getClassification().getBoundaries().get(0)!.getT());
        expectEq(2, result.getSolid().getBoundaries().size());
        expectDoubleEq(2, result.getSolid().getBoundaries().get(0)!.getT());
        expectDoubleEq(6, result.getSolid().getBoundaries().get(1)!.getT());
        expectTrue(isFaceContactAAdded);
        expectTrue(isFaceContactBAdded);

        // Action
        const faceContactSolidStatus = CsgRothRayClassifier.classify(
            faceContact,
            alongX,
            new RayCrossingQuery(0, 20),
            result,
        );

        const identical = new CsgTree(CsgOperation.INTERSECTION);
        const isIdenticalAAdded = identical.addOperand(a);
        const isIdenticalCAdded = identical.addOperand(c);

        // Assert
        expectEq(RaySolidQueryStatus.Supported, faceContactSolidStatus);
        expectEq(0, result.getSolid().getBoundaries().size());
        expectEq(1, result.getSolid().getInsideSegments().size());
        expectFalse(result.getSolid().getInsideSegments().get(0));
        expectTrue(isIdenticalAAdded);
        expectTrue(isIdenticalCAdded);

        // Action
        const identicalSolidStatus = CsgRothRayClassifier.classify(
            identical,
            alongX,
            new RayCrossingQuery(0, 20),
            result,
        );

        const emptyDifference = new CsgTree(CsgOperation.DIFFERENCE);
        const isEmptyDifferenceAAdded = emptyDifference.addOperand(a);
        const isEmptyDifferenceCAdded = emptyDifference.addOperand(c);

        // Assert
        expectEq(RaySolidQueryStatus.Supported, identicalSolidStatus);
        expectEq(2, result.getSolid().getBoundaries().size());
        // No single face changes the intersection; both are joint owners.
        expectEq(2, result.getOwnerCount(0));
        expectEq(2, result.getOwnerCount(1));
        expectTrue(isEmptyDifferenceAAdded);
        expectTrue(isEmptyDifferenceCAdded);

        // Action
        const emptyDifferenceSolidStatus = CsgRothRayClassifier.classify(
            emptyDifference,
            alongX,
            new RayCrossingQuery(0, 20),
            result,
        );

        // Assert
        expectEq(RaySolidQueryStatus.Supported, emptyDifferenceSolidStatus);
        expectEq(0, result.getSolid().getBoundaries().size());
        expectFalse(result.getSolid().getInsideSegments().get(0));
    });

    it("InteriorStartUnboundedOperandAndFailures", () => {
        // 1. Arrange
        const ball = new SimpleBody();
        const half = new SimpleBody();
        ball.setGeometry(new Sphere(1));
        half.setGeometry(new PlanarHalfSpace(1, 0, 0, 0));
        const a = new CsgBodyOperand(ball);
        const h = new CsgBodyOperand(half);
        const result = new CsgRayClassification();
        const inside = new CsgTree(CsgOperation.UNION);
        const isInsideAAdded = inside.addOperand(a);

        // Action
        const firstSolidStatus = CsgRothRayClassifier.classify(
            inside,
            Ray.fromAffine(new Vector3Dd(0, 0, 0), new Vector3Dd(1, 0, 0)),
            new RayCrossingQuery(0, 5),
            result,
        );

        const cut = new CsgTree(CsgOperation.DIFFERENCE);
        const isHAdded = cut.addOperand(h);
        const isCutAAdded = cut.addOperand(a);

        // Assert
        expectTrue(isInsideAAdded);
        expectEq(RaySolidQueryStatus.Supported, firstSolidStatus);
        expectEq(1, result.getSolid().getBoundaries().size());
        expectTrue(result.getSolid().getInsideSegments().get(0));
        expectDoubleEq(1, result.getSolid().getBoundaries().get(0)!.getT());
        expectTrue(isHAdded);
        expectTrue(isCutAAdded);

        // Action
        const cutSolidStatus = CsgRothRayClassifier.classify(cut, alongX, new RayCrossingQuery(0, 20), result);
        const halfStartsInside = result.getLeaves().get(0)!.getClassification().getInsideSegments().get(0);

        const uncertain = new CsgTestOperand(GeometryContainment.Indeterminate);
        const partial = new CsgTree(CsgOperation.UNION);
        const isPartialAAdded = partial.addOperand(a);
        const isUncertainAdded = partial.addOperand(uncertain);

        // Assert
        expectEq(RaySolidQueryStatus.Supported, cutSolidStatus);
        expectEq(halfStartsInside, result.getSolid().getInsideSegments().get(0));
        for (let i = 0; i + 1 < result.getSolid().getInsideSegments().size(); ++i)
            expectNe(
                result.getSolid().getInsideSegments().get(i),
                result
                    .getSolid()
                    .getInsideSegments()
                    .get(i + 1),
            );
        expectTrue(isPartialAAdded);
        expectTrue(isUncertainAdded);

        // Action
        const partialSolidStatus = CsgRothRayClassifier.classify(partial, alongX, new RayCrossingQuery(0, 20), result);

        // Assert
        expectEq(RaySolidQueryStatus.Unsupported, partialSolidStatus);
        expectEq(0, result.getSolid().getInsideSegments().size());
        expectEq(0, result.getLeaves().size());

        // Action
        const fourthSolidStatus = CsgRothRayClassifier.classify(inside, alongX, new RayCrossingQuery(2, 2), result);

        // Assert
        expectEq(RaySolidQueryStatus.InvalidInput, fourthSolidStatus);
    });

    it("PlacedNestedDifferenceKeepsLeafProvenance", () => {
        // 1. Arrange
        const outer = new SimpleBody();
        const hole = new SimpleBody();
        outer.setGeometry(new Sphere(2));
        hole.setGeometry(new Sphere(1));
        const a = new CsgBodyOperand(outer);
        const b = new CsgBodyOperand(hole);
        const shell = new CsgTree(CsgOperation.DIFFERENCE);
        const isAAdded = shell.addOperand(a);
        const isBAdded = shell.addOperand(b);
        const placed = new CsgPlacedExpression(shell);
        const placementStatus = placed.setAffinePlacement(
            new Matrix4x4d().translation(3, 0, 0).multiply(new Matrix4x4d().scale(2, 1, 1)),
            new Matrix4x4d().scale(0.5, 1, 1).multiply(new Matrix4x4d().translation(-3, 0, 0)),
        );
        const root = new CsgTree(CsgOperation.UNION);
        const isPlacedAdded = root.addOperand(placed);
        const result = new CsgRayClassification();
        const expected = [4, 6, 10, 12];

        // Action
        const solidStatus = CsgRothRayClassifier.classify(
            root,
            Ray.fromAffine(new Vector3Dd(-5, 0, 0), new Vector3Dd(1, 0, 0)),
            new RayCrossingQuery(0, 20),
            result,
        );

        // Assert
        const s = result.getSolid();
        const holeLeaf = result.getLeaves().get(result.getOwner(1, 0)!.getLeafIndex())!;
        expectTrue(isAAdded);
        expectTrue(isBAdded);
        expectEq(AffinePlacementStatus.Valid, placementStatus);
        expectTrue(isPlacedAdded);
        expectEq(RaySolidQueryStatus.Supported, solidStatus);
        expectEq(4, s.getBoundaries().size());
        for (let i = 0; i < 4; ++i) expectDoubleEq(expected[i], s.getBoundaries().get(i)!.getT());
        expectFalse(s.getBoundaries().get(0)!.isNormalReversed());
        expectTrue(s.getBoundaries().get(1)!.isNormalReversed());
        expectTrue(s.getBoundaries().get(2)!.isNormalReversed());
        expectFalse(s.getBoundaries().get(3)!.isNormalReversed());
        expectEq(2, holeLeaf.getPath().getLength());
        expectEq(placed, holeLeaf.getPath().getOperand(0));
        expectEq(b, holeLeaf.getPath().getOperand(1));
        expectEq(1, holeLeaf.getPlacementCount());
    });

    // Independent check: each segment's membership must match the certified point
    // classification of the expression at the segment midpoint.
    it("SegmentsMatchPointClassificationOnRandomTrees", () => {
        // 1. Arrange
        let seed = 12345;
        const bodyCount = 6;
        const bodies: SimpleBody[] = Array.from({ length: bodyCount }, () => new SimpleBody());
        for (let i = 0; i < bodyCount; ++i) {
            if (i % 2 === 0) bodies[i].setGeometry(new Sphere(0.6 + 0.1 * i));
            else bodies[i].setGeometry(new Box(1.0 + 0.2 * i, 1.4, 0.9 + 0.1 * i));
        }
        let checked = 0;

        // Action / Assert
        for (let trial = 0; trial < 200; ++trial) {
            for (let i = 0; i < bodyCount; ++i) {
                seed = (Math.imul(seed, 1103515245) + 12345) >>> 0;
                const x = ((seed >>> 8) % 2000) / 1000.0 - 1.0;
                seed = (Math.imul(seed, 1103515245) + 12345) >>> 0;
                const y = ((seed >>> 8) % 2000) / 2000.0 - 0.5;
                bodies[i].setPosition(new Vector3Dd(x, y, 0.1 * i - 0.25));
            }
            const o0 = new CsgBodyOperand(bodies[0]);
            const o1 = new CsgBodyOperand(bodies[1]);
            const o2 = new CsgBodyOperand(bodies[2]);
            const o3 = new CsgBodyOperand(bodies[3]);
            const o4 = new CsgBodyOperand(bodies[4]);
            const o5 = new CsgBodyOperand(bodies[5]);
            const ops: CsgOperation[] = [CsgOperation.UNION, CsgOperation.INTERSECTION, CsgOperation.DIFFERENCE];
            const inner = new CsgTree(ops[trial % 3]);
            const middle = new CsgTree(ops[Math.trunc(trial / 3) % 3]);
            const root = new CsgTree(ops[Math.trunc(trial / 9) % 3]);
            expectTrue(inner.addOperand(o0));
            expectTrue(inner.addOperand(o1));
            expectTrue(inner.addOperand(o2));
            expectTrue(middle.addOperand(o3));
            expectTrue(middle.addOperand(inner));
            expectTrue(root.addOperand(middle));
            expectTrue(root.addOperand(o4));
            expectTrue(root.addOperand(o5));
            seed = (Math.imul(seed, 1103515245) + 12345) >>> 0;
            const oy = ((seed >>> 8) % 1000) / 1000.0 - 0.5;
            const ray = Ray.fromAffine(new Vector3Dd(-4, oy, 0.05), new Vector3Dd(1, 0.03, -0.02));
            const minT = 0;
            const maxT = 8;
            const result = new CsgRayClassification();
            expectEq(
                RaySolidQueryStatus.Supported,
                CsgRothRayClassifier.classify(root, ray, new RayCrossingQuery(minT, maxT), result),
            );
            const s = result.getSolid();
            expectEq(s.getBoundaries().size() + 1, s.getInsideSegments().size());
            for (let i = 0; i < s.getInsideSegments().size(); ++i) {
                const a =
                    i === 0
                        ? minT
                        : s
                              .getBoundaries()
                              .get(i - 1)!
                              .getT();
                const b = i === s.getBoundaries().size() ? maxT : s.getBoundaries().get(i)!.getT();
                if (b - a < 1e-6) continue;
                const t = 0.5 * (a + b);
                const p = ray.getOrigin().add(ray.getDirection().multiply(t));
                const c = CsgPointClassification.classify(root, p, 0);
                if (c !== GeometryContainment.Inside && c !== GeometryContainment.Outside) continue;
                expectEq(c === GeometryContainment.Inside, s.getInsideSegments().get(i));
                ++checked;
            }
            for (let i = 0; i < s.getBoundaries().size(); ++i) {
                expectGt(result.getOwnerCount(i), 0);
            }
        }

        // Assert
        expectGt(checked, 400);
    });
});
