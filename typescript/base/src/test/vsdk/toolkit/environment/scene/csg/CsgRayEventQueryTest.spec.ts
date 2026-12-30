// Port of cpp/base/src/test/vsdk/toolkit/environment/scene/csg/CsgRayEventQueryTest.cpp
import { describe, it } from "vitest";
import { expectDoubleEq, expectEq, expectGt, expectTrue } from "../../../GTestAssertions.js";
import { CsgBodyOperand } from "vsdk/toolkit/environment/scene/csg/CsgBodyOperand.js";
import { CsgOperation } from "vsdk/toolkit/environment/scene/csg/CsgOperation.js";
import { CsgRayEventBatch } from "vsdk/toolkit/environment/scene/csg/CsgRayEventBatch.js";
import { CsgRayEventQuery } from "vsdk/toolkit/environment/scene/csg/CsgRayEventQuery.js";
import { CsgRayLeafBatch } from "vsdk/toolkit/environment/scene/csg/CsgRayLeafBatch.js";
import { CsgRayLeafQuery } from "vsdk/toolkit/environment/scene/csg/CsgRayLeafQuery.js";
import { CsgTree } from "vsdk/toolkit/environment/scene/csg/CsgTree.js";
import { Ray } from "vsdk/toolkit/environment/geometry/element/Ray.js";
import { RayCrossingQuery } from "vsdk/toolkit/environment/geometry/element/RayCrossingQuery.js";
import { RaySolidQueryStatus } from "vsdk/toolkit/environment/geometry/element/RaySolidQueryStatus.js";
import { SimpleBody } from "vsdk/toolkit/environment/scene/SimpleBody.js";
import { Sphere } from "vsdk/toolkit/environment/geometry/volume/Sphere.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";

describe("CsgRayEventQueryTest", () => {
    it("GroupsExactTiesWithoutMergingNearbyEvents", () => {
        // 1. Arrange
        const same = new SimpleBody();
        const shifted = new SimpleBody();
        same.setGeometry(new Sphere(1));
        shifted.setGeometry(new Sphere(1));
        shifted.setPosition(new Vector3Dd(0.000001, 0, 0));
        const a = new CsgBodyOperand(same);
        const alias = new CsgBodyOperand(same);
        const b = new CsgBodyOperand(shifted);
        const root = new CsgTree(CsgOperation.UNION);
        const isAAdded = root.addOperand(a);
        const isAliasAdded = root.addOperand(alias);
        const isBAdded = root.addOperand(b);
        const leaves = new CsgRayLeafBatch();
        const groups = new CsgRayEventBatch();

        // Action
        const rootSolidStatus = CsgRayLeafQuery.query(
            root,
            Ray.fromAffine(new Vector3Dd(-3, 0, 0), new Vector3Dd(1, 0, 0)),
            new RayCrossingQuery(0, 10),
            leaves,
        );
        const secondSolidStatus = CsgRayEventQuery.group(leaves, groups);
        leaves.get(2)!.getClassification().getInsideSegments().clear();

        // Assert
        expectTrue(isAAdded);
        expectTrue(isAliasAdded);
        expectTrue(isBAdded);
        expectEq(RaySolidQueryStatus.Supported, rootSolidStatus);
        expectEq(RaySolidQueryStatus.Supported, secondSolidStatus);
        expectEq(4, groups.size());
        expectDoubleEq(2, groups.get(0)!.getT());
        expectDoubleEq(4, groups.get(2)!.getT());
        expectEq(2, groups.get(0)!.size());
        expectEq(2, groups.get(2)!.size());
        expectEq(0, groups.get(0)!.get(0)!.getLeafIndex());
        expectEq(0, groups.get(0)!.get(0)!.getBoundaryIndex());
        expectEq(1, groups.get(0)!.get(1)!.getLeafIndex());
        expectEq(0, groups.get(0)!.get(1)!.getBoundaryIndex());
        expectEq(2, groups.get(1)!.get(0)!.getLeafIndex());
        expectGt(groups.get(1)!.getT(), groups.get(0)!.getT());
        expectGt(groups.get(3)!.getT(), groups.get(2)!.getT());

        // Action
        const thirdSolidStatus = CsgRayEventQuery.group(leaves, groups);

        // Assert
        expectEq(RaySolidQueryStatus.Indeterminate, thirdSolidStatus);
        expectEq(0, groups.size());
    });

    it("EmptyLeafBoundariesProduceEmptyEventBatch", () => {
        // 1. Arrange
        const solid = new SimpleBody();
        solid.setGeometry(new Sphere(1));
        const operand = new CsgBodyOperand(solid);
        const root = new CsgTree(CsgOperation.UNION);
        const isOperandAdded = root.addOperand(operand);
        const leaves = new CsgRayLeafBatch();
        const groups = new CsgRayEventBatch();

        // Action
        const rootSolidStatus = CsgRayLeafQuery.query(
            root,
            Ray.fromAffine(new Vector3Dd(0, 0, 0), new Vector3Dd(1, 0, 0)),
            new RayCrossingQuery(0, 0.5),
            leaves,
        );

        // Assert
        expectTrue(isOperandAdded);
        expectEq(RaySolidQueryStatus.Supported, rootSolidStatus);
        expectEq(1, leaves.size());
        expectTrue(leaves.get(0)!.getClassification().getInsideSegments().get(0));

        // Action
        const groupsSolidStatus = CsgRayEventQuery.group(leaves, groups);

        // Assert
        expectEq(RaySolidQueryStatus.Supported, groupsSolidStatus);
        expectEq(0, groups.size());
    });
});
