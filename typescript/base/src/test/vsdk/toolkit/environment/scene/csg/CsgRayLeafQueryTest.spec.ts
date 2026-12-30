// Port of cpp/base/src/test/vsdk/toolkit/environment/scene/csg/CsgRayLeafQueryTest.cpp
import { describe, it } from "vitest";
import { expectDoubleEq, expectEq, expectFalse, expectNe, expectTrue } from "../../../GTestAssertions.js";
import { AffinePlacementStatus } from "vsdk/toolkit/environment/scene/AffinePlacementStatus.js";
import { Box } from "vsdk/toolkit/environment/geometry/volume/Box.js";
import { CsgBodyOperand } from "vsdk/toolkit/environment/scene/csg/CsgBodyOperand.js";
import { CsgOperation } from "vsdk/toolkit/environment/scene/csg/CsgOperation.js";
import { CsgPlacedExpression } from "vsdk/toolkit/environment/scene/csg/CsgPlacedExpression.js";
import { CsgRayLeafBatch } from "vsdk/toolkit/environment/scene/csg/CsgRayLeafBatch.js";
import { CsgRayLeafQuery } from "vsdk/toolkit/environment/scene/csg/CsgRayLeafQuery.js";
import { CsgTestOperand } from "./CsgTestOperand.js";
import { CsgTree } from "vsdk/toolkit/environment/scene/csg/CsgTree.js";
import { GeometryContainment } from "vsdk/toolkit/environment/geometry/element/GeometryContainment.js";
import { Matrix4x4d } from "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.js";
import { PlanarHalfSpace } from "vsdk/toolkit/environment/geometry/volume/PlanarHalfSpace.js";
import { QuadricSurface } from "vsdk/toolkit/environment/geometry/volume/QuadricSurface.js";
import { Ray } from "vsdk/toolkit/environment/geometry/element/Ray.js";
import { RayCrossingQuery } from "vsdk/toolkit/environment/geometry/element/RayCrossingQuery.js";
import { RaySolidQueryStatus } from "vsdk/toolkit/environment/geometry/element/RaySolidQueryStatus.js";
import { SimpleBody } from "vsdk/toolkit/environment/scene/SimpleBody.js";
import { Sphere } from "vsdk/toolkit/environment/geometry/volume/Sphere.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";

describe("CsgRayLeafQueryTest", () => {
    it("CollectsPlacedDifferenceAndPreservesOrientation", () => {
        // 1. Arrange
        const outer = new SimpleBody();
        const inner = new SimpleBody();
        outer.setGeometry(new Sphere(2));
        inner.setGeometry(new Sphere(1));
        const a = new CsgBodyOperand(outer);
        const b = new CsgBodyOperand(inner);
        const difference = new CsgTree(CsgOperation.DIFFERENCE);
        const isAAdded = difference.addOperand(a);
        const isBAdded = difference.addOperand(b);
        const placed = new CsgPlacedExpression(difference);
        const forward = new Matrix4x4d().translation(3, 0, 0).multiply(new Matrix4x4d().scale(2, 1, 1));
        const inverse = new Matrix4x4d().scale(0.5, 1, 1).multiply(new Matrix4x4d().translation(-3, 0, 0));
        const placementStatus = placed.setAffinePlacement(forward, inverse);
        const root = new CsgTree(CsgOperation.UNION);
        const isPlacedAdded = root.addOperand(placed);
        const batch = new CsgRayLeafBatch();

        // Action
        const solidStatus = CsgRayLeafQuery.query(
            root,
            Ray.fromAffine(new Vector3Dd(-5, 0, 0), new Vector3Dd(1, 0, 0)),
            new RayCrossingQuery(0, 20),
            batch,
        );

        // Assert
        const first = batch.get(0)!;
        const second = batch.get(1)!;
        const out = first.getClassification();
        const inside = second.getClassification();
        const parent = first.getPlacement(0);
        expectTrue(isAAdded);
        expectTrue(isBAdded);
        expectEq(AffinePlacementStatus.Valid, placementStatus);
        expectTrue(isPlacedAdded);
        expectEq(RaySolidQueryStatus.Supported, solidStatus);
        expectEq(2, batch.size());
        expectEq(2, first.getPath().getLength());
        expectEq(2, second.getPath().getLength());
        expectEq(placed, first.getPath().getOperand(0));
        expectEq(a, first.getPath().getOperand(1));
        expectEq(b, second.getPath().getOperand(1));
        expectFalse(first.getPath().isReversed());
        expectTrue(second.getPath().isReversed());
        expectEq(2, out.getBoundaries().size());
        expectEq(2, inside.getBoundaries().size());
        expectEq(3, out.getInsideSegments().size());
        expectEq(3, inside.getInsideSegments().size());
        expectDoubleEq(4, out.getBoundaries().get(0)!.getT());
        expectDoubleEq(12, out.getBoundaries().get(1)!.getT());
        expectDoubleEq(6, inside.getBoundaries().get(0)!.getT());
        expectDoubleEq(10, inside.getBoundaries().get(1)!.getT());
        expectFalse(out.getInsideSegments().get(0));
        expectTrue(out.getInsideSegments().get(1));
        expectFalse(out.getInsideSegments().get(2));
        expectFalse(inside.getInsideSegments().get(0));
        expectTrue(inside.getInsideSegments().get(1));
        expectFalse(inside.getInsideSegments().get(2));
        expectFalse(out.getBoundaries().get(0)!.isNormalReversed());
        expectTrue(inside.getBoundaries().get(0)!.isNormalReversed());
        expectEq(1, out.getBoundaries().get(0)!.getInstanceCount());
        expectEq(1, first.getPlacementCount());
        expectNe(null, parent);
        expectEq(placed, parent!.getOperand());
        expectDoubleEq(3, parent!.getChildToParent().multiply(new Vector3Dd()).x());
    });

    it("KeepsCoincidentLeavesAndClearsResultsOnFailure", () => {
        // 1. Arrange
        const sphere = new SimpleBody();
        sphere.setGeometry(new Sphere(1));
        const a = new CsgBodyOperand(sphere);
        const alias = new CsgBodyOperand(sphere);
        const equal = new CsgTree(CsgOperation.DIFFERENCE);
        const isEqualAAdded = equal.addOperand(a);
        const isAliasAdded = equal.addOperand(alias);
        const batch = new CsgRayLeafBatch();
        const ray = Ray.fromAffine(new Vector3Dd(-3, 0, 0), new Vector3Dd(1, 0, 0));

        // Action
        const firstSolidStatus = CsgRayLeafQuery.query(equal, ray, new RayCrossingQuery(0, 10), batch);
        const unsupported = new CsgTestOperand(GeometryContainment.Indeterminate);
        const partial = new CsgTree(CsgOperation.UNION);
        const isPartialAAdded = partial.addOperand(a);
        const isUnsupportedAdded = partial.addOperand(unsupported);

        // Assert
        expectTrue(isEqualAAdded);
        expectTrue(isAliasAdded);
        expectEq(RaySolidQueryStatus.Supported, firstSolidStatus);
        expectEq(2, batch.size());
        expectDoubleEq(
            batch.get(0)!.getClassification().getBoundaries().get(0)!.getT(),
            batch.get(1)!.getClassification().getBoundaries().get(0)!.getT(),
        );
        expectFalse(batch.get(0)!.getPath().isReversed());
        expectTrue(batch.get(1)!.getPath().isReversed());
        expectTrue(isPartialAAdded);
        expectTrue(isUnsupportedAdded);

        // Action
        const secondSolidStatus = CsgRayLeafQuery.query(partial, ray, new RayCrossingQuery(0, 10), batch);
        unsupported.setMalformedRay(true);

        // Assert
        expectEq(RaySolidQueryStatus.Unsupported, secondSolidStatus);
        expectEq(0, batch.size());

        // Action
        const thirdSolidStatus = CsgRayLeafQuery.query(partial, ray, new RayCrossingQuery(0, 10), batch);

        // Assert
        expectEq(RaySolidQueryStatus.Indeterminate, thirdSolidStatus);
        expectEq(0, batch.size());

        // Action
        const fourthSolidStatus = CsgRayLeafQuery.query(equal, ray, new RayCrossingQuery(1, 1), batch);

        // Assert
        expectEq(RaySolidQueryStatus.InvalidInput, fourthSolidStatus);
        expectEq(0, batch.size());
    });

    it("NestedDifferencesPreserveParityAndLeafParameter", () => {
        // 1. Arrange
        const outer = new SimpleBody();
        const middle = new SimpleBody();
        const inner = new SimpleBody();
        outer.setGeometry(new Sphere(3));
        middle.setGeometry(new Sphere(2));
        inner.setGeometry(new Sphere(1));
        const a = new CsgBodyOperand(outer);
        const b = new CsgBodyOperand(middle);
        const c = new CsgBodyOperand(inner);
        const nested = new CsgTree(CsgOperation.DIFFERENCE);
        const root = new CsgTree(CsgOperation.DIFFERENCE);
        const isBAdded = nested.addOperand(b);
        const isCAdded = nested.addOperand(c);
        const isAAdded = root.addOperand(a);
        const isNestedAdded = root.addOperand(nested);
        const batch = new CsgRayLeafBatch();

        // Action
        const solidStatus = CsgRayLeafQuery.query(
            root,
            Ray.fromAffine(new Vector3Dd(-5, 0, 0), new Vector3Dd(2, 0, 0)),
            new RayCrossingQuery(0, 10),
            batch,
        );

        // Assert
        expectTrue(isBAdded);
        expectTrue(isCAdded);
        expectTrue(isAAdded);
        expectTrue(isNestedAdded);
        expectEq(RaySolidQueryStatus.Supported, solidStatus);
        expectEq(3, batch.size());
        expectFalse(batch.get(0)!.getPath().isReversed());
        expectTrue(batch.get(1)!.getPath().isReversed());
        expectFalse(batch.get(2)!.getPath().isReversed());
        expectTrue(batch.get(1)!.getClassification().getBoundaries().get(0)!.isNormalReversed());
        expectFalse(batch.get(2)!.getClassification().getBoundaries().get(0)!.isNormalReversed());
        expectDoubleEq(1, batch.get(0)!.getClassification().getBoundaries().get(0)!.getT());
        expectDoubleEq(1.5, batch.get(1)!.getClassification().getBoundaries().get(0)!.getT());
        expectDoubleEq(2, batch.get(2)!.getClassification().getBoundaries().get(0)!.getT());
    });

    it("CollectsBasicSolidFamiliesAndEndpointEvents", () => {
        // 1. Arrange
        const box = new SimpleBody();
        const halfspace = new SimpleBody();
        const quadric = new SimpleBody();
        box.setGeometry(new Box(2, 2, 2));
        halfspace.setGeometry(new PlanarHalfSpace(1, 0, 0, 0));
        quadric.setGeometry(new QuadricSurface(new Vector3Dd(1, 1, 1), new Vector3Dd(), new Vector3Dd(), -1));
        const a = new CsgBodyOperand(box);
        const b = new CsgBodyOperand(halfspace);
        const c = new CsgBodyOperand(quadric);
        const root = new CsgTree(CsgOperation.INTERSECTION);
        const isAAdded = root.addOperand(a);
        const isBAdded = root.addOperand(b);
        const isCAdded = root.addOperand(c);
        const batch = new CsgRayLeafBatch();

        // Action
        const solidStatus = CsgRayLeafQuery.query(
            root,
            Ray.fromAffine(new Vector3Dd(-3, 0, 0), new Vector3Dd(1, 0, 0)),
            new RayCrossingQuery(2, 4),
            batch,
        );

        // Assert
        expectTrue(isAAdded);
        expectTrue(isBAdded);
        expectTrue(isCAdded);
        expectEq(RaySolidQueryStatus.Supported, solidStatus);
        expectEq(3, batch.size());
        expectEq(2, batch.get(0)!.getClassification().getBoundaries().size());
        expectEq(1, batch.get(1)!.getClassification().getBoundaries().size());
        expectEq(2, batch.get(2)!.getClassification().getBoundaries().size());
        expectDoubleEq(2, batch.get(0)!.getClassification().getBoundaries().get(0)!.getT());
        expectDoubleEq(4, batch.get(0)!.getClassification().getBoundaries().get(1)!.getT());
        expectDoubleEq(3, batch.get(1)!.getClassification().getBoundaries().get(0)!.getT());
        expectDoubleEq(2, batch.get(2)!.getClassification().getBoundaries().get(0)!.getT());
        expectDoubleEq(4, batch.get(2)!.getClassification().getBoundaries().get(1)!.getT());
    });
});
