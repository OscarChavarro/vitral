// Port of cpp/base/src/test/vsdk/toolkit/environment/scene/csg/CsgBodyOperandTest.cpp
import { describe, it } from "vitest";
import { expectFalse, expectTrue } from "../../../GTestAssertions.js";
import { CsgBody } from "vsdk/toolkit/environment/scene/csg/CsgBody.js";
import { CsgBodyEvaluator } from "vsdk/toolkit/environment/scene/csg/CsgBodyEvaluator.js";
import { CsgBodyOperand } from "vsdk/toolkit/environment/scene/csg/CsgBodyOperand.js";
import { CsgOperation } from "vsdk/toolkit/environment/scene/csg/CsgOperation.js";
import { SimpleBody } from "vsdk/toolkit/environment/scene/SimpleBody.js";
import { Sphere } from "vsdk/toolkit/environment/geometry/volume/Sphere.js";

describe("CsgBodyOperandTest", () => {
    it("StructuralTraversalFollowsThePlacedGeometryOptIn", () => {
        // 1. Arrange
        const plain = new SimpleBody();
        plain.setGeometry(new Sphere(1));
        const composed = new CsgBody(CsgOperation.UNION, CsgBodyEvaluator.ROTH);

        // Action
        const plainView = new CsgBodyOperand(plain);
        const composedView = new CsgBodyOperand(composed);

        // Assert
        expectTrue(plain.isStructuralTraversalSafe());
        expectTrue(plainView.isStructuralTraversalSafe());
        expectFalse(composedView.isStructuralTraversalSafe());
    });
});
