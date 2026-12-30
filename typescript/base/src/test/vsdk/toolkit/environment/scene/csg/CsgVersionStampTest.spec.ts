// Port of cpp/base/src/test/vsdk/toolkit/environment/scene/csg/CsgVersionStampTest.cpp
import { describe, it } from "vitest";
import { expectEq, expectFalse, expectTrue } from "../../../GTestAssertions.js";
import { AffinePlacementStatus } from "vsdk/toolkit/environment/scene/AffinePlacementStatus.js";
import { CsgBodyOperand } from "vsdk/toolkit/environment/scene/csg/CsgBodyOperand.js";
import { CsgCrossingMembershipFilter } from "vsdk/toolkit/environment/scene/csg/CsgCrossingMembershipFilter.js";
import { CsgOperation } from "vsdk/toolkit/environment/scene/csg/CsgOperation.js";
import { CsgPlacedExpression } from "vsdk/toolkit/environment/scene/csg/CsgPlacedExpression.js";
import { CsgPointClassification } from "vsdk/toolkit/environment/scene/csg/CsgPointClassification.js";
import { CsgPointProof } from "vsdk/toolkit/environment/scene/csg/CsgPointProof.js";
import { CsgRayClassification } from "vsdk/toolkit/environment/scene/csg/CsgRayClassification.js";
import { CsgRaySurfaceEvents } from "vsdk/toolkit/environment/scene/csg/CsgRaySurfaceEvents.js";
import { CsgRothRayClassifier } from "vsdk/toolkit/environment/scene/csg/CsgRothRayClassifier.js";
import { CsgTestOperand } from "./CsgTestOperand.js";
import { CsgTree } from "vsdk/toolkit/environment/scene/csg/CsgTree.js";
import { CsgVersionStamp } from "vsdk/toolkit/environment/scene/csg/CsgVersionStamp.js";
import { GeometryContainment } from "vsdk/toolkit/environment/geometry/element/GeometryContainment.js";
import { Matrix4x4d } from "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.js";
import { Ray } from "vsdk/toolkit/environment/geometry/element/Ray.js";
import { RayCrossingQuery } from "vsdk/toolkit/environment/geometry/element/RayCrossingQuery.js";
import { RaySolidQueryStatus } from "vsdk/toolkit/environment/geometry/element/RaySolidQueryStatus.js";
import { SimpleBody } from "vsdk/toolkit/environment/scene/SimpleBody.js";
import { Sphere } from "vsdk/toolkit/environment/geometry/volume/Sphere.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";

const alongX = Ray.fromAffine(new Vector3Dd(-3, 0, 0), new Vector3Dd(1, 0, 0));

describe("CsgVersionStampTest", () => {
    it("ResultsDetectEditsOfBorrowedOperands", () => {
        // 1. Arrange
        const left = new SimpleBody();
        const right = new SimpleBody();
        left.setGeometry(new Sphere(1));
        right.setGeometry(new Sphere(1));
        right.setPosition(new Vector3Dd(1.5, 0, 0));
        const a = new CsgBodyOperand(left);
        const b = new CsgBodyOperand(right);
        const inner = new CsgTree(CsgOperation.UNION);
        const isInnerAAdded = inner.addOperand(a);
        const isBAdded = inner.addOperand(b);
        const placed = new CsgPlacedExpression(inner);
        const root = new CsgTree(CsgOperation.UNION);
        const isPlacedAdded = root.addOperand(placed);
        const result = new CsgRayClassification();

        const proof = new CsgPointProof();

        const events = new CsgRaySurfaceEvents();

        // Action
        const firstSolidStatus = CsgRothRayClassifier.classify(root, alongX, new RayCrossingQuery(0, 20), result);
        const isFirstCurrent = result.getVersions().isCurrent();
        right.setPosition(new Vector3Dd(1.4, 0, 0));
        const isSecondCurrent = result.getVersions().isCurrent();

        // Assert
        expectTrue(isInnerAAdded);
        expectTrue(isBAdded);
        expectTrue(isPlacedAdded);
        expectEq(RaySolidQueryStatus.Supported, firstSolidStatus);
        expectTrue(result.getVersions().isComplete());
        expectTrue(isFirstCurrent);
        expectFalse(isSecondCurrent);

        // Action
        const secondSolidStatus = CsgRothRayClassifier.classify(root, alongX, new RayCrossingQuery(0, 20), result);
        const isThirdCurrent = result.getVersions().isCurrent();
        const placementStatus = placed.setAffinePlacement(
            new Matrix4x4d().translation(1, 0, 0),
            new Matrix4x4d().translation(-1, 0, 0),
        );
        const isFourthCurrent = result.getVersions().isCurrent();
        const thirdSolidStatus = CsgRothRayClassifier.classify(root, alongX, new RayCrossingQuery(0, 20), result);
        const extra = new SimpleBody();
        extra.setGeometry(new Sphere(0.5));
        const c = new CsgBodyOperand(extra);
        const isCAdded = inner.addOperand(c);
        const isFifthCurrent = result.getVersions().isCurrent();
        const containment = CsgPointClassification.classifyWithProof(root, new Vector3Dd(1, 0, 0), 0.01, proof);
        const isSixthCurrent = proof.getVersions().isCurrent();
        left.setPosition(new Vector3Dd(0, 0.1, 0));
        const isSeventhCurrent = proof.getVersions().isCurrent();
        const eventsSolidStatus = CsgCrossingMembershipFilter.select(
            root,
            alongX,
            new RayCrossingQuery(0, 20),
            1e-9,
            events,
        );
        const isEighthCurrent = events.getVersions().isCurrent();
        extra.setPosition(new Vector3Dd(0, 0.2, 0));
        const isNinthCurrent = events.getVersions().isCurrent();

        // A view that does not track its edits can never be proven current.
        const untracked = new CsgTestOperand(GeometryContainment.Inside);
        const opaque = new CsgTree(CsgOperation.UNION);
        const isOpaqueAAdded = opaque.addOperand(a);
        const isUntrackedAdded = opaque.addOperand(untracked);
        const stamp = new CsgVersionStamp();
        const isCaptured = stamp.capture(opaque);
        const isStampCurrent = stamp.isCurrent();

        // Assert
        expectEq(RaySolidQueryStatus.Supported, secondSolidStatus);
        expectTrue(isThirdCurrent);
        expectEq(AffinePlacementStatus.Valid, placementStatus);
        expectFalse(isFourthCurrent);
        expectEq(RaySolidQueryStatus.Supported, thirdSolidStatus);
        expectTrue(isCAdded);
        expectFalse(isFifthCurrent);
        expectEq(GeometryContainment.Inside, containment);
        expectTrue(proof.isAvailable());
        expectTrue(isSixthCurrent);
        expectFalse(isSeventhCurrent);
        expectEq(RaySolidQueryStatus.Supported, eventsSolidStatus);
        expectTrue(isEighthCurrent);
        expectFalse(isNinthCurrent);
        expectTrue(isOpaqueAAdded);
        expectTrue(isUntrackedAdded);
        expectTrue(isCaptured);
        expectTrue(stamp.isCaptured());
        expectFalse(stamp.isComplete());
        expectFalse(isStampCurrent);
    });
});
