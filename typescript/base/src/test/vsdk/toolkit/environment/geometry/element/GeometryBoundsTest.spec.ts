// Port of cpp/base/src/test/vsdk/toolkit/environment/geometry/element/GeometryBoundsTest.cpp
import { describe, expect, it } from "vitest";
import { expectDoubleEq, expectEq, expectTrue } from "../../../GTestAssertions.js";
import { Box } from "vsdk/toolkit/environment/geometry/volume/Box.js";
import { Double } from "java/lang/Double.js";
import { GeometryBounds } from "vsdk/toolkit/environment/geometry/element/GeometryBounds.js";
import { Matrix4x4d } from "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.js";
import { SimpleBody } from "vsdk/toolkit/environment/scene/SimpleBody.js";
import { Sphere } from "vsdk/toolkit/environment/geometry/volume/Sphere.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";

describe("GeometryBoundsTest", () => {
    it("TransformsAllCornersAndReportsInvalidPlacement", () => {
        // 1. Arrange
        const local = new GeometryBounds();
        const isAccepted = local.setFinite(new Vector3Dd(1, 2, 3), new Vector3Dd(3, 4, 5));
        const placement = Matrix4x4d.identityMatrix().withVal(0, 0, -1).withVal(0, 1, 2).withVal(0, 3, 10);

        // Action
        const world = local.transformed(placement);

        // Assert
        expectTrue(isAccepted);
        expectEq(GeometryBounds.Kind.Finite, world.getKind());
        expectDoubleEq(11, world.getMinimum().x());
        expectDoubleEq(17, world.getMaximum().x());
        expectDoubleEq(2, world.getMinimum().y());
        expectDoubleEq(4, world.getMaximum().y());
        expectDoubleEq(3, world.getMinimum().z());
        expectDoubleEq(5, world.getMaximum().z());

        // Action
        const firstTransformedBounds = local.transformed(placement.withVal(3, 0, 1));
        const secondTransformedBounds = local.transformed(placement.withVal(0, 0, Double.POSITIVE_INFINITY));
        const empty = new GeometryBounds();
        empty.setEmpty();
        const emptyTransformedBounds = empty.transformed(placement);
        const unbounded = new GeometryBounds();
        unbounded.setUnbounded();
        const unboundedTransformedBounds = unbounded.transformed(placement);

        // Assert
        expectEq(GeometryBounds.Kind.Indeterminate, firstTransformedBounds.getKind());
        expectEq(GeometryBounds.Kind.Indeterminate, secondTransformedBounds.getKind());
        expectEq(GeometryBounds.Kind.Empty, emptyTransformedBounds.getKind());
        expectEq(GeometryBounds.Kind.Unbounded, unboundedTransformedBounds.getKind());
    });

    it("BodyUsesItsPlacementAndGeometry", () => {
        // 1. Arrange
        const body = new SimpleBody();
        body.setGeometry(new Sphere(2));
        body.setPosition(new Vector3Dd(5, 0, 0));
        body.setScale(new Vector3Dd(-2, 1, 1));
        const bounds = new GeometryBounds();
        const empty = new SimpleBody();

        // Action
        body.getWorldBounds(bounds);

        // Assert
        expectEq(GeometryBounds.Kind.Finite, bounds.getKind());
        expectDoubleEq(1, bounds.getMinimum().x());
        expectDoubleEq(9, bounds.getMaximum().x());
        expectDoubleEq(-2, bounds.getMinimum().y());
        expectDoubleEq(2, bounds.getMaximum().y());

        // Action
        empty.getWorldBounds(bounds);

        // Assert
        expectEq(GeometryBounds.Kind.Empty, bounds.getKind());
    });

    it("EnclosingPreservesUnknownAndUnboundedStates", () => {
        // 1. Arrange
        const first = new GeometryBounds();
        const second = new GeometryBounds();
        const empty = new GeometryBounds();
        const unknown = new GeometryBounds();
        const indeterminate = new GeometryBounds();
        const unbounded = new GeometryBounds();
        const isFirstAccepted = first.setFinite(new Vector3Dd(-2, 1, 3), new Vector3Dd(1, 4, 5));
        const isSecondAccepted = second.setFinite(new Vector3Dd(0, -3, 4), new Vector3Dd(5, 2, 7));
        empty.setEmpty();
        indeterminate.setIndeterminate();
        unbounded.setUnbounded();

        // Action
        const combined = first.enclosing(second);

        // Assert
        expectTrue(isFirstAccepted);
        expectTrue(isSecondAccepted);
        expectEq(GeometryBounds.Kind.Finite, combined.getKind());
        expectDoubleEq(-2, combined.getMinimum().x());
        expectDoubleEq(-3, combined.getMinimum().y());
        expectDoubleEq(7, combined.getMaximum().z());

        // Action
        const emptyEnclosingBounds = empty.enclosing(first);
        const secondEnclosingBounds = first.enclosing(unbounded);
        const thirdEnclosingBounds = unbounded.enclosing(unknown);
        const indeterminateEnclosingBounds = unknown.enclosing(indeterminate);

        // Assert
        expectEq(GeometryBounds.Kind.Finite, emptyEnclosingBounds.getKind());
        expectEq(GeometryBounds.Kind.Unbounded, secondEnclosingBounds.getKind());
        expectEq(GeometryBounds.Kind.Unsupported, thirdEnclosingBounds.getKind());
        expectEq(GeometryBounds.Kind.Indeterminate, indeterminateEnclosingBounds.getKind());
    });

    it("ExplicitStatesAndSphereBounds", () => {
        // 1. Arrange
        const sphere = new Sphere(2);
        const box = new Box(1, 1, 1);

        // Action
        const bounds = new GeometryBounds();

        // Assert
        expect(bounds.getKind()).toBe(GeometryBounds.Kind.Unsupported);

        // Action
        sphere.getBounds(bounds);

        // Assert
        expect(bounds.getKind()).toBe(GeometryBounds.Kind.Finite);
        expect(bounds.getMinimum().x()).toBe(-2);
        expect(bounds.getMaximum().z()).toBe(2);

        // Action
        box.getBounds(bounds);

        // Assert
        expect(bounds.getKind()).toBe(GeometryBounds.Kind.Finite);

        // Action
        bounds.setEmpty();

        // Assert
        expect(bounds.getKind()).toBe(GeometryBounds.Kind.Empty);

        // Action
        bounds.setUnbounded();

        // Assert
        expect(bounds.getKind()).toBe(GeometryBounds.Kind.Unbounded);

        // Action
        const isFirstAccepted = bounds.setFinite(new Vector3Dd(2, 0, 0), new Vector3Dd(1, 1, 1));

        // Assert
        expect(isFirstAccepted).toBe(false);
        expect(bounds.getKind()).toBe(GeometryBounds.Kind.Indeterminate);

        // Action
        const isSecondAccepted = bounds.setFinite(new Vector3Dd(), new Vector3Dd(Double.POSITIVE_INFINITY, 1, 1));

        // Assert
        expect(isSecondAccepted).toBe(false);
        expect(bounds.getKind()).toBe(GeometryBounds.Kind.Indeterminate);
    });
});
