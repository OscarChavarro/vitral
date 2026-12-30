// Port of cpp/base/src/test/vsdk/toolkit/environment/scene/csg/ConservativeBoundsTest.cpp
import { describe, it } from "vitest";
import { expectEq, expectFalse, expectGe, expectLe, expectLt, expectTrue } from "../../../GTestAssertions.js";
import { AffinePlacementStatus } from "vsdk/toolkit/environment/scene/AffinePlacementStatus.js";
import { Cone } from "vsdk/toolkit/environment/geometry/volume/Cone.js";
import { CsgBodyOperand } from "vsdk/toolkit/environment/scene/csg/CsgBodyOperand.js";
import { CsgOperation } from "vsdk/toolkit/environment/scene/csg/CsgOperation.js";
import { CsgPlacedExpression } from "vsdk/toolkit/environment/scene/csg/CsgPlacedExpression.js";
import { CsgPointClassification } from "vsdk/toolkit/environment/scene/csg/CsgPointClassification.js";
import { CsgSolidBounds } from "vsdk/toolkit/environment/scene/csg/CsgSolidBounds.js";
import { CsgTree } from "vsdk/toolkit/environment/scene/csg/CsgTree.js";
import { GeometryBounds } from "vsdk/toolkit/environment/geometry/element/GeometryBounds.js";
import { GeometryContainment } from "vsdk/toolkit/environment/geometry/element/GeometryContainment.js";
import { Matrix4x4d } from "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.js";
import { PlanarHalfSpace } from "vsdk/toolkit/environment/geometry/volume/PlanarHalfSpace.js";
import { SimpleBody } from "vsdk/toolkit/environment/scene/SimpleBody.js";
import { Sphere } from "vsdk/toolkit/environment/geometry/volume/Sphere.js";
import { TriangleMesh } from "vsdk/toolkit/environment/geometry/surface/TriangleMesh.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";

describe("ConservativeBoundsTest", () => {
    it("PlacedBoundsEncloseExactCornersAndStayExactWhenRepresentable", () => {
        // 1. Arrange
        const local = new GeometryBounds();
        const isLocalAccepted = local.setFinite(new Vector3Dd(-0.1, -0.3, 0.7), new Vector3Dd(0.2, 0.9, 1.3));
        const placement = new Matrix4x4d()
            .translation(0.1, -0.7, 0.3)
            .multiply(Matrix4x4d.identityMatrix().withVal(0, 1, 0.3).withVal(1, 2, -0.7).withVal(2, 0, 0.1));
        const unit = new GeometryBounds();
        const isUnitAccepted = unit.setFinite(new Vector3Dd(-1, -1, -1), new Vector3Dd(1, 1, 1));

        // Action
        const placed = local.transformed(placement);
        const lo = [placed.getMinimum().x(), placed.getMinimum().y(), placed.getMinimum().z()];
        const hi = [placed.getMaximum().x(), placed.getMaximum().y(), placed.getMaximum().z()];
        const shifted = unit.transformed(
            new Matrix4x4d().translation(10, 0, 0).multiply(new Matrix4x4d().scale(2, 3, 1)),
        );

        // Assert
        expectTrue(isLocalAccepted);
        expectEq(GeometryBounds.Kind.Finite, placed.getKind());
        for (let corner = 0; corner < 8; ++corner) {
            const p = [corner & 1 ? 0.2 : -0.1, corner & 2 ? 0.9 : -0.3, corner & 4 ? 1.3 : 0.7];
            for (let row = 0; row < 3; ++row) {
                // The C++ test accumulates in long double; binary64 is used here.
                let value = placement.get(row, 3);
                for (let column = 0; column < 3; ++column) value += placement.get(row, column) * p[column]!;
                expectLe(lo[row]!, value);
                expectGe(hi[row]!, value);
            }
        }
        expectTrue(isUnitAccepted);
        expectEq(8, shifted.getMinimum().x());
        expectEq(12, shifted.getMaximum().x());
        expectEq(-3, shifted.getMinimum().y());
        expectEq(3, shifted.getMaximum().y());
    });

    it("IntersectionInflationAndBallExclusionStayConservative", () => {
        // 1. Arrange
        const a = new GeometryBounds();
        const b = new GeometryBounds();
        const unknown = new GeometryBounds();
        const unbounded = new GeometryBounds();
        const empty = new GeometryBounds();
        const isFirstAccepted = a.setFinite(new Vector3Dd(0, 0, 0), new Vector3Dd(2, 2, 2));
        const isSecondAccepted = b.setFinite(new Vector3Dd(1, 1, 1), new Vector3Dd(3, 3, 3));
        unbounded.setUnbounded();
        empty.setEmpty();
        const far = new GeometryBounds();

        // Action
        const both = a.intersecting(b);

        // Assert
        expectTrue(isFirstAccepted);
        expectTrue(isSecondAccepted);
        expectEq(1, both.getMinimum().x());
        expectEq(2, both.getMaximum().x());

        // Action
        const firstResultBounds = a.intersecting(unknown);
        const unboundedResultBounds = unbounded.intersecting(a);
        const thirdResultBounds = unknown.intersecting(unknown);
        const isFarAccepted = far.setFinite(new Vector3Dd(5, 5, 5), new Vector3Dd(6, 6, 6));
        const farResultBounds = a.intersecting(far);
        const grown = a.inflated(0.1);

        // Assert
        expectEq(GeometryBounds.Kind.Finite, firstResultBounds.getKind());
        expectEq(GeometryBounds.Kind.Finite, unboundedResultBounds.getKind());
        expectEq(GeometryBounds.Kind.Unsupported, thirdResultBounds.getKind());
        expectTrue(isFarAccepted);
        expectEq(GeometryBounds.Kind.Empty, farResultBounds.getKind());
        expectLe(grown.getMinimum().x(), -0.1);
        expectGe(grown.getMaximum().x(), 2.1);

        // Action
        const firstExcludesBall = a.excludesBall(new Vector3Dd(2.2, 1, 1), 0.1);
        const secondExcludesBall = a.excludesBall(new Vector3Dd(2.05, 1, 1), 0.1);
        const thirdExcludesBall = a.excludesBall(new Vector3Dd(1, 1, 1), 0.1);
        const fourthExcludesBall = a.excludesBall(new Vector3Dd(2.08, 2.08, 1), 0.1);
        const emptyExcludesBall = empty.excludesBall(new Vector3Dd(), 1);
        const unboundedExcludesBall = unbounded.excludesBall(new Vector3Dd(100, 0, 0), 0.1);
        const unknownExcludesBall = unknown.excludesBall(new Vector3Dd(100, 0, 0), 0.1);

        // Assert
        expectTrue(firstExcludesBall);
        expectFalse(secondExcludesBall);
        expectFalse(thirdExcludesBall);
        // Corner distance sqrt(2)*0.08 = 0.113 exceeds 0.1; per-axis checks would not.
        expectTrue(fourthExcludesBall);
        expectTrue(emptyExcludesBall);
        expectFalse(unboundedExcludesBall);
        expectFalse(unknownExcludesBall);
    });

    it("CsgBoundsFollowBooleanOperationsAndPlacement", () => {
        // 1. Arrange
        const left = new SimpleBody();
        const right = new SimpleBody();
        const plane = new SimpleBody();
        const mesh = new SimpleBody();
        left.setGeometry(new Sphere(1));
        right.setGeometry(new Sphere(1));
        right.setPosition(new Vector3Dd(1.5, 0, 0));
        plane.setGeometry(new PlanarHalfSpace(1, 0, 0, 0));
        mesh.setGeometry(new TriangleMesh());
        const a = new CsgBodyOperand(left);
        const b = new CsgBodyOperand(right);
        const c = new CsgBodyOperand(plane);
        const m = new CsgBodyOperand(mesh);
        const bounds = new GeometryBounds();
        const join = new CsgTree(CsgOperation.UNION);
        const meet = new CsgTree(CsgOperation.INTERSECTION);
        const cut = new CsgTree(CsgOperation.DIFFERENCE);
        const isJoinAAdded = join.addOperand(a);
        const isJoinBAdded = join.addOperand(b);
        const isMeetAAdded = meet.addOperand(a);
        const isMeetBAdded = meet.addOperand(b);
        const isMeetCAdded = meet.addOperand(c);
        const isCutBAdded = cut.addOperand(b);
        const isCutCAdded = cut.addOperand(c);

        // Action
        CsgSolidBounds.query(join, bounds);

        // Assert
        expectTrue(isJoinAAdded);
        expectTrue(isJoinBAdded);
        expectTrue(isMeetAAdded);
        expectTrue(isMeetBAdded);
        expectTrue(isMeetCAdded);
        expectTrue(isCutBAdded);
        expectTrue(isCutCAdded);
        expectEq(GeometryBounds.Kind.Finite, bounds.getKind());
        expectLe(bounds.getMinimum().x(), -1);
        expectGe(bounds.getMaximum().x(), 2.5);

        // Action
        CsgSolidBounds.query(meet, bounds);

        // Assert
        expectEq(GeometryBounds.Kind.Finite, bounds.getKind());
        expectLe(bounds.getMinimum().x(), 0.5);
        expectGe(bounds.getMaximum().x(), 1);
        expectLt(bounds.getMaximum().x(), 1.01);

        // Action
        CsgSolidBounds.query(cut, bounds);
        const placed = new CsgPlacedExpression(join);
        const forward = new Matrix4x4d().translation(0, 10, 0).multiply(new Matrix4x4d().scale(1, 2, 1));
        const placementStatus = placed.setAffinePlacement(forward, forward.inverse());
        const root = new CsgTree(CsgOperation.UNION);
        const isPlacedAdded = root.addOperand(placed);

        // Assert
        expectLe(bounds.getMinimum().x(), 0.5);
        expectGe(bounds.getMaximum().x(), 2.5);
        expectEq(AffinePlacementStatus.Valid, placementStatus);
        expectTrue(isPlacedAdded);

        // Action
        CsgSolidBounds.query(root, bounds);
        // A surface has no solid bounds; a union with it stays unknown.
        const withSurface = new CsgTree(CsgOperation.UNION);
        const isWithSurfaceAAdded = withSurface.addOperand(a);
        const isMAdded = withSurface.addOperand(m);

        // Assert
        expectLe(bounds.getMinimum().y(), 8);
        expectGe(bounds.getMaximum().y(), 12);
        expectTrue(isWithSurfaceAAdded);
        expectTrue(isMAdded);

        // Action
        CsgSolidBounds.query(withSurface, bounds);

        // Assert
        expectEq(GeometryBounds.Kind.Unsupported, bounds.getKind());
    });

    it("LeafCullingDecidesOnlyProvenDisjointSolids", () => {
        // 1. Arrange
        const cone = new SimpleBody();
        const mesh = new SimpleBody();
        cone.setGeometry(new Cone(1, 1, 1));
        mesh.setGeometry(new TriangleMesh());
        const c = new CsgBodyOperand(cone);
        const m = new CsgBodyOperand(mesh);
        const solid = new CsgTree(CsgOperation.UNION);
        const surface = new CsgTree(CsgOperation.UNION);
        const isCAdded = solid.addOperand(c);
        const isMAdded = surface.addOperand(m);

        // Action
        const firstContainment = CsgPointClassification.classify(solid, new Vector3Dd(10, 0, 0), 0.1);
        const secondContainment = CsgPointClassification.classify(solid, new Vector3Dd(0, 0, 0.5), 0.1);
        const surfaceContainment = CsgPointClassification.classify(surface, new Vector3Dd(10, 0, 0), 0.1);

        // Assert
        expectTrue(isCAdded);
        expectTrue(isMAdded);
        // The cone has no certified containment, but its certified bounds prove
        // that a distant ball is outside.
        expectEq(GeometryContainment.Outside, firstContainment);
        expectEq(GeometryContainment.Unsupported, secondContainment);
        // An open surface never acquires an exterior from its bounds.
        expectEq(GeometryContainment.Unsupported, surfaceContainment);
    });
});
