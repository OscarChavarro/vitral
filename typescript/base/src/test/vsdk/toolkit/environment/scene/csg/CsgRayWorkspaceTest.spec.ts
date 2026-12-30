// Port of cpp/base/src/test/vsdk/toolkit/environment/scene/csg/CsgRayWorkspaceTest.cpp
import { describe, it } from "vitest";
import { expectEq, expectFalse, expectTrue } from "../../../GTestAssertions.js";
import { Box } from "vsdk/toolkit/environment/geometry/volume/Box.js";
import { CsgBodyOperand } from "vsdk/toolkit/environment/scene/csg/CsgBodyOperand.js";
import { CsgOperation } from "vsdk/toolkit/environment/scene/csg/CsgOperation.js";
import { CsgRayClassification } from "vsdk/toolkit/environment/scene/csg/CsgRayClassification.js";
import { CsgRayWorkspace } from "vsdk/toolkit/environment/scene/csg/CsgRayWorkspace.js";
import { CsgRothRayClassifier } from "vsdk/toolkit/environment/scene/csg/CsgRothRayClassifier.js";
import { CsgTestOperand } from "./CsgTestOperand.js";
import { CsgTree } from "vsdk/toolkit/environment/scene/csg/CsgTree.js";
import { GeometryContainment } from "vsdk/toolkit/environment/geometry/element/GeometryContainment.js";
import { Ray } from "vsdk/toolkit/environment/geometry/element/Ray.js";
import { RayCrossingQuery } from "vsdk/toolkit/environment/geometry/element/RayCrossingQuery.js";
import { RaySolidQueryStatus } from "vsdk/toolkit/environment/geometry/element/RaySolidQueryStatus.js";
import { SimpleBody } from "vsdk/toolkit/environment/scene/SimpleBody.js";
import { Sphere } from "vsdk/toolkit/environment/geometry/volume/Sphere.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";

const alongX = Ray.fromAffine(new Vector3Dd(-3, 0, 0), new Vector3Dd(1, 0, 0));

describe("CsgRayWorkspaceTest", () => {
    it("ReusedStorageGivesFreshResults", () => {
        // 1. Arrange
        const outer = new SimpleBody();
        const hole = new SimpleBody();
        const side = new SimpleBody();
        outer.setGeometry(new Sphere(2));
        hole.setGeometry(new Sphere(1));
        side.setGeometry(new Box(1, 1, 1));
        side.setPosition(new Vector3Dd(1.5, 0, 0));
        const a = new CsgBodyOperand(outer);
        const b = new CsgBodyOperand(hole);
        const c = new CsgBodyOperand(side);
        const shell = new CsgTree(CsgOperation.DIFFERENCE);
        const small = new CsgTree(CsgOperation.UNION);
        const isShellAAdded = shell.addOperand(a);
        const isShellBAdded = shell.addOperand(b);
        const isCAdded = shell.addOperand(c);
        const isSmallBAdded = small.addOperand(b);
        const reused = new CsgRayClassification();
        const order: CsgTree[] = [shell, small, shell, small, shell];

        // Action
        const workspace = new CsgRayWorkspace();

        // Assert
        expectTrue(isShellAAdded);
        expectTrue(isShellBAdded);
        expectTrue(isCAdded);
        expectTrue(isSmallBAdded);

        for (let i = 0; i < 5; ++i) {
            // 1. Arrange
            const fresh = new CsgRayClassification();
            const ray = Ray.fromAffine(new Vector3Dd(-5, 0.1 * i, 0), new Vector3Dd(1, 0, 0));

            // Action
            const freshSolidStatus = CsgRothRayClassifier.classify(order[i], ray, new RayCrossingQuery(0, 20), fresh);
            const reusedSolidStatus = CsgRothRayClassifier.classify(
                order[i],
                ray,
                new RayCrossingQuery(0, 20),
                workspace,
                reused,
            );

            // Assert
            expectEq(RaySolidQueryStatus.Supported, freshSolidStatus);
            expectEq(RaySolidQueryStatus.Supported, reusedSolidStatus);
            expectEq(fresh.getSolid().getBoundaries().size(), reused.getSolid().getBoundaries().size());
            expectEq(fresh.getSolid().getInsideSegments().size(), reused.getSolid().getInsideSegments().size());
            expectEq(fresh.getLeaves().size(), reused.getLeaves().size());
            for (let k = 0; k < fresh.getSolid().getBoundaries().size(); ++k) {
                expectEq(
                    fresh.getSolid().getBoundaries().get(k)!.getT(),
                    reused.getSolid().getBoundaries().get(k)!.getT(),
                );
                expectEq(
                    fresh.getSolid().getBoundaries().get(k)!.isNormalReversed(),
                    reused.getSolid().getBoundaries().get(k)!.isNormalReversed(),
                );
                expectEq(
                    fresh.getSolid().getBoundaries().get(k)!.getInstanceCount(),
                    reused.getSolid().getBoundaries().get(k)!.getInstanceCount(),
                );
                expectEq(fresh.getOwnerCount(k), reused.getOwnerCount(k));
                expectEq(fresh.getOwner(k, 0)!.getLeafIndex(), reused.getOwner(k, 0)!.getLeafIndex());
            }
            for (let k = 0; k < fresh.getLeaves().size(); ++k)
                expectEq(
                    fresh.getLeaves().get(k)!.getPath().getLength(),
                    reused.getLeaves().get(k)!.getPath().getLength(),
                );
        }

        // Action
        const uncertain = new CsgTestOperand(GeometryContainment.Indeterminate);
        const failing = new CsgTree(CsgOperation.UNION);
        const isFailingAAdded = failing.addOperand(a);
        const isUncertainAdded = failing.addOperand(uncertain);
        const solidStatus = CsgRothRayClassifier.classify(
            failing,
            alongX,
            new RayCrossingQuery(0, 20),
            workspace,
            reused,
        );

        // Assert
        expectTrue(isFailingAAdded);
        expectTrue(isUncertainAdded);
        expectEq(RaySolidQueryStatus.Unsupported, solidStatus);
        expectEq(0, reused.getLeaves().size());
        expectEq(0, reused.getSolid().getInsideSegments().size());
        expectFalse(reused.getVersions().isCaptured());
    });
});
