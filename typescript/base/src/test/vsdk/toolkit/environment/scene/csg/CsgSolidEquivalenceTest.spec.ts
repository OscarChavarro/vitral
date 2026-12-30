// Port of cpp/base/src/test/vsdk/toolkit/environment/scene/csg/CsgSolidEquivalenceTest.cpp
import { describe, it } from "vitest";
import { expectDoubleEq, expectEq, expectFalse, expectTrue } from "../../../GTestAssertions.js";
import { AffinePlacementStatus } from "vsdk/toolkit/environment/scene/AffinePlacementStatus.js";
import { Box } from "vsdk/toolkit/environment/geometry/volume/Box.js";
import { CsgBodyOperand } from "vsdk/toolkit/environment/scene/csg/CsgBodyOperand.js";
import { CsgCycleTestOperand } from "./CsgCycleTestOperand.js";
import { CsgOpaqueTestExpression } from "./CsgOpaqueTestExpression.js";
import { CsgOperation } from "vsdk/toolkit/environment/scene/csg/CsgOperation.js";
import { CsgPlacedExpression } from "vsdk/toolkit/environment/scene/csg/CsgPlacedExpression.js";
import { CsgPointAttribution } from "vsdk/toolkit/environment/scene/csg/CsgPointAttribution.js";
import { CsgPointClassification } from "vsdk/toolkit/environment/scene/csg/CsgPointClassification.js";
import { CsgPolicyTestOperand } from "./CsgPolicyTestOperand.js";
import { CsgPolicyTestTree } from "./CsgPolicyTestTree.js";
import { CsgRayLeafBatch } from "vsdk/toolkit/environment/scene/csg/CsgRayLeafBatch.js";
import { CsgRayLeafQuery } from "vsdk/toolkit/environment/scene/csg/CsgRayLeafQuery.js";
import { CsgTree } from "vsdk/toolkit/environment/scene/csg/CsgTree.js";
import { GeometryContainment } from "vsdk/toolkit/environment/geometry/element/GeometryContainment.js";
import { Math as JavaMath } from "java/lang/Math.js";
import { Matrix4x4d } from "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.js";
import { PlanarHalfSpace } from "vsdk/toolkit/environment/geometry/volume/PlanarHalfSpace.js";
import { QuadricSurface } from "vsdk/toolkit/environment/geometry/volume/QuadricSurface.js";
import { Ray } from "vsdk/toolkit/environment/geometry/element/Ray.js";
import { RayCrossingQuery } from "vsdk/toolkit/environment/geometry/element/RayCrossingQuery.js";
import { RaySolidQueryStatus } from "vsdk/toolkit/environment/geometry/element/RaySolidQueryStatus.js";
import { SimpleBody } from "vsdk/toolkit/environment/scene/SimpleBody.js";
import { Sphere } from "vsdk/toolkit/environment/geometry/volume/Sphere.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";

describe("CsgSolidEquivalenceTest", () => {
    it("SpheresSupportPermutationsReflectionsAndRadiusScale", () => {
        // 1. Arrange
        const a = new SimpleBody();
        const b = new SimpleBody();
        const nearby = new SimpleBody();
        a.setGeometry(new Sphere(2));
        b.setGeometry(new Sphere(1));
        nearby.setGeometry(new Sphere(1));
        const rotation = Matrix4x4d.identityMatrix()
            .withVal(0, 0, 0)
            .withVal(0, 1, -1)
            .withVal(1, 0, 1)
            .withVal(1, 1, 0);
        const placement = new Matrix4x4d()
            .translation(3, 0, 0)
            .multiply(rotation)
            .multiply(new Matrix4x4d().scale(2, 2, 2));
        const inverse = new Matrix4x4d()
            .scale(0.5, 0.5, 0.5)
            .multiply(rotation.transpose())
            .multiply(new Matrix4x4d().translation(-3, 0, 0));
        a.setPosition(new Vector3Dd(3, 0, 0));
        const placementStatus = b.setAffinePlacement(placement, inverse);
        nearby.setPosition(new Vector3Dd(3.00000001, 0, 0));
        nearby.setScale(new Vector3Dd(2, 2, 2));
        const aa = new CsgBodyOperand(a);
        const bb = new CsgBodyOperand(b);
        const cc = new CsgBodyOperand(nearby);

        // Action
        const isFirstSameSolid = aa.isSameSolid(bb);
        const isSecondSameSolid = bb.isSameSolid(aa);
        const isThirdSameSolid = aa.isSameSolid(cc);
        const difference = new CsgTree(CsgOperation.DIFFERENCE);
        const isAaAdded = difference.addOperand(aa);
        const isBbAdded = difference.addOperand(bb);
        const containment = CsgPointClassification.classify(difference, new Vector3Dd(5, 0, 0), 0.1);

        // Assert
        expectEq(AffinePlacementStatus.Valid, placementStatus);
        expectTrue(isFirstSameSolid);
        expectTrue(isSecondSameSolid);
        expectFalse(isThirdSameSolid);
        expectTrue(isAaAdded);
        expectTrue(isBbAdded);
        expectEq(GeometryContainment.Outside, containment);
    });

    it("BoxesSupportTranslatedBoundsAndAffineEdgeReparameterization", () => {
        // 1. Arrange
        const a = new SimpleBody();
        const b = new SimpleBody();
        const c = new SimpleBody();
        const shearA = new SimpleBody();
        const shearB = new SimpleBody();
        a.setGeometry(new Box(new Vector3Dd(-1, -1, -1), new Vector3Dd(1, 1, 1)));
        b.setGeometry(new Box(new Vector3Dd(0, 0, 0), new Vector3Dd(4, 4, 4)));
        b.setPosition(new Vector3Dd(-1, -1, -1));
        b.setScale(new Vector3Dd(0.5, 0.5, 0.5));
        c.setGeometry(new Box(new Vector3Dd(0, 0, 0), new Vector3Dd(4, 4, 4)));
        c.setPosition(new Vector3Dd(-1 + 1e-12, -1, -1));
        c.setScale(new Vector3Dd(0.5, 0.5, 0.5));
        const aa = new CsgBodyOperand(a);
        const bb = new CsgBodyOperand(b);
        const cc = new CsgBodyOperand(c);
        const shear = Matrix4x4d.identityMatrix().withVal(0, 1, 0.5);
        const unshear = Matrix4x4d.identityMatrix().withVal(0, 1, -0.5);

        // Action
        const isFirstSameSolid = aa.isSameSolid(bb);
        const isSecondSameSolid = bb.isSameSolid(aa);
        const isThirdSameSolid = aa.isSameSolid(cc);
        shearA.setGeometry(new Box(new Vector3Dd(-1, -2, -3), new Vector3Dd(1, 2, 3)));
        shearB.setGeometry(new Box(new Vector3Dd(-0.5, -2, -3), new Vector3Dd(0.5, 2, 3)));
        const shearAPlacementStatus = shearA.setAffinePlacement(shear, unshear);
        const shearBPlacementStatus = shearB.setAffinePlacement(
            shear.multiply(new Matrix4x4d().scale(2, 1, 1)),
            new Matrix4x4d().scale(0.5, 1, 1).multiply(unshear),
        );
        const sa = new CsgBodyOperand(shearA);
        const sb = new CsgBodyOperand(shearB);
        const isFourthSameSolid = sa.isSameSolid(sb);
        const isFifthSameSolid = sb.isSameSolid(sa);

        // Assert
        expectTrue(isFirstSameSolid);
        expectTrue(isSecondSameSolid);
        expectFalse(isThirdSameSolid);
        expectEq(AffinePlacementStatus.Valid, shearAPlacementStatus);
        expectEq(AffinePlacementStatus.Valid, shearBPlacementStatus);
        expectTrue(isFourthSameSolid);
        expectTrue(isFifthSameSolid);
    });

    it("HalfSpacesAndQuadricsPreserveSignAndAxisMappings", () => {
        // 1. Arrange
        const ha = new SimpleBody();
        const hb = new SimpleBody();
        const hc = new SimpleBody();
        const qa = new SimpleBody();
        const qb = new SimpleBody();
        const qc = new SimpleBody();
        ha.setGeometry(new PlanarHalfSpace(1, 2, 0, -3));
        hb.setGeometry(new PlanarHalfSpace(2, -1, 0, -3));
        hc.setGeometry(new PlanarHalfSpace(-1, -2, 0, 3));
        const rotation = Matrix4x4d.identityMatrix()
            .withVal(0, 0, 0)
            .withVal(0, 1, -1)
            .withVal(1, 0, 1)
            .withVal(1, 1, 0);
        const firstPlacementStatus = hb.setAffinePlacement(rotation, rotation.transpose());
        const a = new CsgBodyOperand(ha);
        const b = new CsgBodyOperand(hb);
        const c = new CsgBodyOperand(hc);

        // Action
        const isFirstSameSolid = a.isSameSolid(b);
        const isSecondSameSolid = b.isSameSolid(a);
        const isThirdSameSolid = a.isSameSolid(c);
        qa.setGeometry(new QuadricSurface(new Vector3Dd(1, 2, 3), new Vector3Dd(), new Vector3Dd(), -1));
        qb.setGeometry(new QuadricSurface(new Vector3Dd(6, 3, 9), new Vector3Dd(), new Vector3Dd(), -3));
        qc.setGeometry(new QuadricSurface(new Vector3Dd(-1, -2, -3), new Vector3Dd(), new Vector3Dd(), 1));
        const secondPlacementStatus = qb.setAffinePlacement(rotation, rotation.transpose());
        const x = new CsgBodyOperand(qa);
        const y = new CsgBodyOperand(qb);
        const z = new CsgBodyOperand(qc);
        const isFourthSameSolid = x.isSameSolid(y);
        const isFifthSameSolid = y.isSameSolid(x);
        const isSixthSameSolid = x.isSameSolid(z);

        // Assert
        expectEq(AffinePlacementStatus.Valid, firstPlacementStatus);
        expectTrue(isFirstSameSolid);
        expectTrue(isSecondSameSolid);
        expectFalse(isThirdSameSolid);
        expectEq(AffinePlacementStatus.Valid, secondPlacementStatus);
        expectTrue(isFourthSameSolid);
        expectTrue(isFifthSameSolid);
        expectFalse(isSixthSameSolid);
    });

    it("PlacedViewsOfSameExpressionMustHaveSamePlacement", () => {
        // 1. Arrange
        const a = new SimpleBody();
        a.setGeometry(new Sphere(1));
        const leaf = new CsgBodyOperand(a);
        const child = new CsgTree(CsgOperation.UNION);
        const isLeafAdded = child.addOperand(leaf);
        const first = new CsgPlacedExpression(child);
        const second = new CsgPlacedExpression(child);
        const shifted = new CsgPlacedExpression(child);
        const firstPlacementStatus = first.setAffinePlacement(
            new Matrix4x4d().translation(3, 0, 0),
            new Matrix4x4d().translation(-3, 0, 0),
        );
        const secondPlacementStatus = second.setAffinePlacement(
            new Matrix4x4d().translation(3, 0, 0),
            new Matrix4x4d().translation(-3, 0, 0),
        );
        const shiftedPlacementStatus = shifted.setAffinePlacement(
            new Matrix4x4d().translation(4, 0, 0),
            new Matrix4x4d().translation(-4, 0, 0),
        );

        // Action
        const isFirstSameSolid = first.isSameSolid(second);
        const isSecondSameSolid = second.isSameSolid(first);
        const isShiftedSameSolid = first.isSameSolid(shifted);
        const difference = new CsgTree(CsgOperation.DIFFERENCE);
        const isFirstAdded = difference.addOperand(first);
        const isSecondAdded = difference.addOperand(second);
        const containment = CsgPointClassification.classify(difference, new Vector3Dd(4, 0, 0), 0.1);

        // Assert
        expectTrue(isLeafAdded);
        expectEq(AffinePlacementStatus.Valid, firstPlacementStatus);
        expectEq(AffinePlacementStatus.Valid, secondPlacementStatus);
        expectEq(AffinePlacementStatus.Valid, shiftedPlacementStatus);
        expectTrue(isFirstSameSolid);
        expectTrue(isSecondSameSolid);
        expectFalse(isShiftedSameSolid);
        expectTrue(isFirstAdded);
        expectTrue(isSecondAdded);
        expectEq(GeometryContainment.Outside, containment);
    });

    it("RecognizesEquivalentCrossFamilySolids", () => {
        // 1. Arrange
        const sphere = new SimpleBody();
        const sphericalQuadric = new SimpleBody();
        const complement = new SimpleBody();
        const halfspace = new SimpleBody();
        const linearQuadric = new SimpleBody();
        const wrongHalfspace = new SimpleBody();
        sphere.setGeometry(new Sphere(2));
        sphericalQuadric.setGeometry(new QuadricSurface(new Vector3Dd(3, 3, 3), new Vector3Dd(), new Vector3Dd(), -12));
        complement.setGeometry(new QuadricSurface(new Vector3Dd(-3, -3, -3), new Vector3Dd(), new Vector3Dd(), 12));
        halfspace.setGeometry(new PlanarHalfSpace(1, 2, 0, -3));
        linearQuadric.setGeometry(new QuadricSurface(new Vector3Dd(), new Vector3Dd(), new Vector3Dd(2, 4, 0), -6));
        wrongHalfspace.setGeometry(new QuadricSurface(new Vector3Dd(), new Vector3Dd(), new Vector3Dd(-2, -4, 0), 6));
        const a = new CsgBodyOperand(sphere);
        const b = new CsgBodyOperand(sphericalQuadric);
        const c = new CsgBodyOperand(complement);
        const d = new CsgBodyOperand(halfspace);
        const e = new CsgBodyOperand(linearQuadric);
        const f = new CsgBodyOperand(wrongHalfspace);

        // Action
        const isFirstSameSolid = a.isSameSolid(b);
        const isSecondSameSolid = b.isSameSolid(a);
        const isThirdSameSolid = a.isSameSolid(c);
        const isFourthSameSolid = d.isSameSolid(e);
        const isFifthSameSolid = e.isSameSolid(d);
        const isSixthSameSolid = d.isSameSolid(f);

        // Assert
        expectTrue(isFirstSameSolid);
        expectTrue(isSecondSameSolid);
        expectFalse(isThirdSameSolid);
        expectTrue(isFourthSameSolid);
        expectTrue(isFifthSameSolid);
        expectFalse(isSixthSameSolid);
    });

    it("DoesNotEquateRoundedCoincidentBoxEndpoints", () => {
        // 1. Arrange
        const a = new SimpleBody();
        const b = new SimpleBody();
        a.setGeometry(new Box(new Vector3Dd(0, 0, 0), new Vector3Dd(1, 1, 1)));
        b.setGeometry(new Box(new Vector3Dd(0, 0, 0), new Vector3Dd(0.5, 1, 1)));
        const translation = JavaMath.scalb(1.0, 53);
        a.setPosition(new Vector3Dd(translation, 0, 0));
        b.setPosition(new Vector3Dd(translation, 0, 0));
        const aa = new CsgBodyOperand(a);
        const bb = new CsgBodyOperand(b);

        // Action
        const isFirstSameSolid = aa.isSameSolid(bb);
        const isSecondSameSolid = bb.isSameSolid(aa);

        // Assert
        expectDoubleEq(translation + 1, translation + 0.5); // Binary64 endpoints round together.
        expectFalse(isFirstSameSolid);
        expectFalse(isSecondSameSolid);
    });

    it("AxisHalfSpacesAllowDifferentTranslationsAndScales", () => {
        // 1. Arrange
        const a = new SimpleBody();
        const b = new SimpleBody();
        const c = new SimpleBody();
        const d = new SimpleBody();
        a.setGeometry(new PlanarHalfSpace(1, 0, 0, -2));
        b.setGeometry(new PlanarHalfSpace(2, 0, 0, -2));
        c.setGeometry(new PlanarHalfSpace(-2, 0, 0, 2));
        d.setGeometry(new QuadricSurface(new Vector3Dd(), new Vector3Dd(), new Vector3Dd(2, 0, 0), -2));
        b.setPosition(new Vector3Dd(1, 9, -4));
        c.setPosition(new Vector3Dd(1, 9, -4));
        d.setPosition(new Vector3Dd(1, -3, 4));
        const aa = new CsgBodyOperand(a);
        const bb = new CsgBodyOperand(b);
        const cc = new CsgBodyOperand(c);
        const dd = new CsgBodyOperand(d);

        // Action
        const isFirstSameSolid = aa.isSameSolid(bb);
        const isSecondSameSolid = bb.isSameSolid(aa);
        const isThirdSameSolid = aa.isSameSolid(dd);
        const isFourthSameSolid = dd.isSameSolid(aa);
        const isFifthSameSolid = aa.isSameSolid(cc);
        b.setPosition(new Vector3Dd(1 + 1e-12, 9, -4));
        const isSixthSameSolid = aa.isSameSolid(bb);

        // Assert
        expectTrue(isFirstSameSolid);
        expectTrue(isSecondSameSolid);
        expectTrue(isThirdSameSolid);
        expectTrue(isFourthSameSolid);
        expectFalse(isFifthSameSolid);
        expectFalse(isSixthSameSolid);
    });

    it("QuadricMixedTermsAndLinearSignsTransformExactly", () => {
        // 1. Arrange
        const a = new SimpleBody();
        const b = new SimpleBody();
        const c = new SimpleBody();
        a.setGeometry(new QuadricSurface(new Vector3Dd(1, 2, 3), new Vector3Dd(4, 5, 6), new Vector3Dd(7, 8, 9), -10));
        b.setGeometry(
            new QuadricSurface(new Vector3Dd(6, 3, 9), new Vector3Dd(-12, 18, -15), new Vector3Dd(24, -21, 27), -30),
        );
        c.setGeometry(
            new QuadricSurface(new Vector3Dd(6, 3, 9), new Vector3Dd(12, 18, -15), new Vector3Dd(24, -21, 27), -30),
        );
        const rotation = Matrix4x4d.identityMatrix()
            .withVal(0, 0, 0)
            .withVal(0, 1, -1)
            .withVal(1, 0, 1)
            .withVal(1, 1, 0);
        const firstPlacementStatus = b.setAffinePlacement(rotation, rotation.transpose());
        const secondPlacementStatus = c.setAffinePlacement(rotation, rotation.transpose());
        const aa = new CsgBodyOperand(a);
        const bb = new CsgBodyOperand(b);
        const cc = new CsgBodyOperand(c);

        // Action
        const isFirstSameSolid = aa.isSameSolid(bb);
        const isSecondSameSolid = bb.isSameSolid(aa);
        const isThirdSameSolid = aa.isSameSolid(cc);

        // Assert
        expectEq(AffinePlacementStatus.Valid, firstPlacementStatus);
        expectEq(AffinePlacementStatus.Valid, secondPlacementStatus);
        expectTrue(isFirstSameSolid);
        expectTrue(isSecondSameSolid);
        expectFalse(isThirdSameSolid);
    });

    it("EllipsoidsSupportExactNonPermutationReparameterization", () => {
        // 1. Arrange
        const a = new SimpleBody();
        const b = new SimpleBody();
        const quadric = new SimpleBody();
        const nearby = new SimpleBody();
        a.setGeometry(new Sphere(1));
        b.setGeometry(new Sphere(1));
        nearby.setGeometry(new Sphere(1));
        quadric.setGeometry(new QuadricSurface(new Vector3Dd(1, 1, 1), new Vector3Dd(), new Vector3Dd(), -1));
        const forwardA = new Matrix4x4d().scale(5, 5, 5);
        const inverseA = new Matrix4x4d().scale(0.2, 0.2, 0.2);
        const forwardB = Matrix4x4d.identityMatrix()
            .withVal(0, 0, 3)
            .withVal(0, 1, -4)
            .withVal(1, 0, 4)
            .withVal(1, 1, 3)
            .withVal(2, 2, 5);
        const inverseB = Matrix4x4d.identityMatrix()
            .withVal(0, 0, 0.12)
            .withVal(0, 1, 0.16)
            .withVal(1, 0, -0.16)
            .withVal(1, 1, 0.12)
            .withVal(2, 2, 0.2);
        const inverseAPlacementStatus = a.setAffinePlacement(forwardA, inverseA);
        const secondPlacementStatus = b.setAffinePlacement(forwardB, inverseB);
        const quadricPlacementStatus = quadric.setAffinePlacement(forwardB, inverseB);
        nearby.setScale(new Vector3Dd(5, 5, 4.999999));
        const aa = new CsgBodyOperand(a);
        const bb = new CsgBodyOperand(b);
        const qq = new CsgBodyOperand(quadric);
        const cc = new CsgBodyOperand(nearby);

        // Action
        const isFirstSameSolid = aa.isSameSolid(bb);
        const isSecondSameSolid = bb.isSameSolid(aa);
        const isThirdSameSolid = aa.isSameSolid(qq);
        const isFourthSameSolid = qq.isSameSolid(aa);
        const isFifthSameSolid = aa.isSameSolid(cc);

        // Assert
        expectEq(AffinePlacementStatus.Valid, inverseAPlacementStatus);
        expectEq(AffinePlacementStatus.Valid, secondPlacementStatus);
        expectEq(AffinePlacementStatus.Valid, quadricPlacementStatus);
        expectTrue(isFirstSameSolid);
        expectTrue(isSecondSameSolid);
        expectTrue(isThirdSameSolid);
        expectTrue(isFourthSameSolid);
        expectFalse(isFifthSameSolid);
    });

    it("AffineBoxesSupportTranslatedLocalOrigins", () => {
        // 1. Arrange
        const a = new SimpleBody();
        const b = new SimpleBody();
        const nearby = new SimpleBody();
        a.setGeometry(new Box(new Vector3Dd(-1, -1, -1), new Vector3Dd(1, 1, 1)));
        b.setGeometry(new Box(new Vector3Dd(0, 0, 0), new Vector3Dd(2, 2, 2)));
        nearby.setGeometry(new Box(new Vector3Dd(0, 0, 0), new Vector3Dd(2, 2, 2)));
        const shear = Matrix4x4d.identityMatrix().withVal(0, 1, 0.5);
        const unshear = Matrix4x4d.identityMatrix().withVal(0, 1, -0.5);
        const shifted = new Matrix4x4d().translation(-1.5, -1, -1).multiply(shear);
        const shiftedInverse = unshear.multiply(new Matrix4x4d().translation(1.5, 1, 1));
        const unshearPlacementStatus = a.setAffinePlacement(shear, unshear);
        const shiftedInversePlacementStatus = b.setAffinePlacement(shifted, shiftedInverse);
        const nearbyPlacementStatus = nearby.setAffinePlacement(
            new Matrix4x4d().translation(-1.500001, -1, -1).multiply(shear),
            unshear.multiply(new Matrix4x4d().translation(1.500001, 1, 1)),
        );
        const aa = new CsgBodyOperand(a);
        const bb = new CsgBodyOperand(b);
        const cc = new CsgBodyOperand(nearby);

        // Action
        const isFirstSameSolid = aa.isSameSolid(bb);
        const isSecondSameSolid = bb.isSameSolid(aa);
        const isThirdSameSolid = aa.isSameSolid(cc);

        // Assert
        expectEq(AffinePlacementStatus.Valid, unshearPlacementStatus);
        expectEq(AffinePlacementStatus.Valid, shiftedInversePlacementStatus);
        expectEq(AffinePlacementStatus.Valid, nearbyPlacementStatus);
        expectTrue(isFirstSameSolid);
        expectTrue(isSecondSameSolid);
        expectFalse(isThirdSameSolid);
    });

    it("ObliquePlanesSupportTranslatedReflectedAndShearedFrames", () => {
        // 1. Arrange
        const a = new SimpleBody();
        const b = new SimpleBody();
        const quadric = new SimpleBody();
        const opposite = new SimpleBody();
        a.setGeometry(new PlanarHalfSpace(1, 2, 0, -3));
        b.setGeometry(new PlanarHalfSpace(-1, 2.5, 0, -2));
        quadric.setGeometry(new QuadricSurface(new Vector3Dd(), new Vector3Dd(), new Vector3Dd(-2, 5, 0), -4));
        opposite.setGeometry(new PlanarHalfSpace(1, -2.5, 0, 2));
        const linear = Matrix4x4d.identityMatrix().withVal(0, 0, -1).withVal(0, 1, 0.5);
        const forward = new Matrix4x4d().translation(1, 0, 0).multiply(linear);
        const inverse = linear.multiply(new Matrix4x4d().translation(-1, 0, 0));
        const firstPlacementStatus = b.setAffinePlacement(forward, inverse);
        const quadricPlacementStatus = quadric.setAffinePlacement(forward, inverse);
        const oppositePlacementStatus = opposite.setAffinePlacement(forward, inverse);
        const aa = new CsgBodyOperand(a);
        const bb = new CsgBodyOperand(b);
        const qq = new CsgBodyOperand(quadric);
        const cc = new CsgBodyOperand(opposite);

        // Action
        const isFirstSameSolid = aa.isSameSolid(bb);
        const isSecondSameSolid = bb.isSameSolid(aa);
        const isThirdSameSolid = aa.isSameSolid(qq);
        const isFourthSameSolid = qq.isSameSolid(aa);
        const isFifthSameSolid = aa.isSameSolid(cc);

        // Assert
        expectEq(AffinePlacementStatus.Valid, firstPlacementStatus);
        expectEq(AffinePlacementStatus.Valid, quadricPlacementStatus);
        expectEq(AffinePlacementStatus.Valid, oppositePlacementStatus);
        expectTrue(isFirstSameSolid);
        expectTrue(isSecondSameSolid);
        expectTrue(isThirdSameSolid);
        expectTrue(isFourthSameSolid);
        expectFalse(isFifthSameSolid);
    });

    it("QuadricsAllowGeneralExactAffineReparameterization", () => {
        // 1. Arrange
        const a = new SimpleBody();
        const b = new SimpleBody();
        const c = new SimpleBody();
        const sphere = new SimpleBody();
        const shiftedQuadric = new SimpleBody();
        a.setGeometry(new QuadricSurface(new Vector3Dd(1, 2, 3), new Vector3Dd(4, 5, 6), new Vector3Dd(7, 8, 9), -10));
        // new F(-u_x + 0.5 u_y + 1,u_y,u_z) in the reflected/sheared frame.
        b.setGeometry(
            new QuadricSurface(new Vector3Dd(1, 4.25, 3), new Vector3Dd(-5, -5, 8.5), new Vector3Dd(-9, 16.5, 14), -2),
        );
        c.setGeometry(
            new QuadricSurface(
                new Vector3Dd(1, 4.25, 3),
                new Vector3Dd(-5, -5, 8.500001),
                new Vector3Dd(-9, 16.5, 14),
                -2,
            ),
        );
        const linear = Matrix4x4d.identityMatrix().withVal(0, 0, -1).withVal(0, 1, 0.5);
        const forward = new Matrix4x4d().translation(1, 0, 0).multiply(linear);
        const inverse = linear.multiply(new Matrix4x4d().translation(-1, 0, 0));
        const firstPlacementStatus = b.setAffinePlacement(forward, inverse);
        const secondPlacementStatus = c.setAffinePlacement(forward, inverse);
        const aa = new CsgBodyOperand(a);
        const bb = new CsgBodyOperand(b);
        const cc = new CsgBodyOperand(c);

        // Action
        const isFirstSameSolid = aa.isSameSolid(bb);
        const isSecondSameSolid = bb.isSameSolid(aa);
        const isThirdSameSolid = aa.isSameSolid(cc);
        sphere.setGeometry(new Sphere(1));
        sphere.setPosition(new Vector3Dd(1, 0, 0));
        shiftedQuadric.setGeometry(
            new QuadricSurface(new Vector3Dd(1, 1, 1), new Vector3Dd(), new Vector3Dd(-2, 0, 0), 0),
        );
        const ss = new CsgBodyOperand(sphere);
        const qq = new CsgBodyOperand(shiftedQuadric);
        const isFourthSameSolid = ss.isSameSolid(qq);
        const isFifthSameSolid = qq.isSameSolid(ss);

        // Assert
        expectEq(AffinePlacementStatus.Valid, firstPlacementStatus);
        expectEq(AffinePlacementStatus.Valid, secondPlacementStatus);
        expectTrue(isFirstSameSolid);
        expectTrue(isSecondSameSolid);
        expectFalse(isThirdSameSolid);
        expectTrue(isFourthSameSolid);
        expectTrue(isFifthSameSolid);
    });

    it("IndependentlyBuiltCompositionsPreserveBooleanSemantics", () => {
        // 1. Arrange
        const first = new SimpleBody();
        const second = new SimpleBody();
        const third = new SimpleBody();
        first.setGeometry(new Sphere(1));
        second.setGeometry(new Sphere(1));
        third.setGeometry(new Sphere(1));
        second.setPosition(new Vector3Dd(4, 0, 0));
        third.setPosition(new Vector3Dd(8, 0, 0));
        const a = new CsgBodyOperand(first);
        const b = new CsgBodyOperand(second);
        const c = new CsgBodyOperand(third);
        const left = new CsgTree(CsgOperation.UNION);
        const right = new CsgTree(CsgOperation.UNION);
        const wrong = new CsgTree(CsgOperation.UNION);
        const isLeftAAdded = left.addOperand(a);
        const isLeftBAdded = left.addOperand(b);
        const isRightBAdded = right.addOperand(b);
        const isRightAAdded = right.addOperand(a);
        const isWrongAAdded = wrong.addOperand(a);
        const isWrongCAdded = wrong.addOperand(c);
        const p = new Matrix4x4d().translation(2, 0, 0);
        const inv = new Matrix4x4d().translation(-2, 0, 0);
        const owners = new CsgPointAttribution();

        // Action
        const isFirstSameSolid = left.isSameSolid(right);
        const isSecondSameSolid = right.isSameSolid(left);
        const isWrongSameSolid = left.isSameSolid(wrong);
        const minusA = new CsgTree(CsgOperation.DIFFERENCE);
        const minusB = new CsgTree(CsgOperation.DIFFERENCE);
        const minusWrong = new CsgTree(CsgOperation.DIFFERENCE);
        const isMinusAAdded = minusA.addOperand(a);
        const isMinusABAdded = minusA.addOperand(b);
        const isMinusACAdded = minusA.addOperand(c);
        const isMinusBAAdded = minusB.addOperand(a);
        const isMinusBCAdded = minusB.addOperand(c);
        const isMinusBAdded = minusB.addOperand(b);
        const isMinusWrongBAdded = minusWrong.addOperand(b);
        const isMinusWrongAAdded = minusWrong.addOperand(a);
        const isMinusWrongCAdded = minusWrong.addOperand(c);
        const isMinusBSameSolid = minusA.isSameSolid(minusB);
        const isMinusWrongSameSolid = minusA.isSameSolid(minusWrong);
        const placedA = new CsgPlacedExpression(left);
        const placedB = new CsgPlacedExpression(right);
        const shifted = new CsgPlacedExpression(right);
        const placedAPlacementStatus = placedA.setAffinePlacement(p, inv);
        const placedBPlacementStatus = placedB.setAffinePlacement(p, inv);
        const shiftedPlacementStatus = shifted.setAffinePlacement(
            new Matrix4x4d().translation(3, 0, 0),
            new Matrix4x4d().translation(-3, 0, 0),
        );
        const isPlacedBSameSolid = placedA.isSameSolid(placedB);
        const isShiftedSameSolid = placedA.isSameSolid(shifted);
        const composed = new CsgTree(CsgOperation.UNION);
        const isLeftAdded = composed.addOperand(left);
        const isRightAdded = composed.addOperand(right);
        const containment = CsgPointClassification.classifyWithAttribution(
            composed,
            new Vector3Dd(1, 0, 0),
            0.01,
            owners,
        );

        // Assert
        expectTrue(isLeftAAdded);
        expectTrue(isLeftBAdded);
        expectTrue(isRightBAdded);
        expectTrue(isRightAAdded);
        expectTrue(isWrongAAdded);
        expectTrue(isWrongCAdded);
        expectTrue(isFirstSameSolid);
        expectTrue(isSecondSameSolid);
        expectFalse(isWrongSameSolid);
        expectTrue(isMinusAAdded);
        expectTrue(isMinusABAdded);
        expectTrue(isMinusACAdded);
        expectTrue(isMinusBAAdded);
        expectTrue(isMinusBCAdded);
        expectTrue(isMinusBAdded);
        expectTrue(isMinusWrongBAdded);
        expectTrue(isMinusWrongAAdded);
        expectTrue(isMinusWrongCAdded);
        expectTrue(isMinusBSameSolid);
        expectFalse(isMinusWrongSameSolid);
        expectEq(AffinePlacementStatus.Valid, placedAPlacementStatus);
        expectEq(AffinePlacementStatus.Valid, placedBPlacementStatus);
        expectEq(AffinePlacementStatus.Valid, shiftedPlacementStatus);
        expectTrue(isPlacedBSameSolid);
        expectFalse(isShiftedSameSolid);
        expectTrue(isLeftAdded);
        expectTrue(isRightAdded);
        expectEq(GeometryContainment.Boundary, containment);
        expectEq(2, owners.getCount());
        expectEq(left, owners.getOwner(0)!.getOperand(0));
        expectEq(a, owners.getOwner(0)!.getOperand(1));
        expectEq(right, owners.getOwner(1)!.getOperand(0));
        expectEq(a, owners.getOwner(1)!.getOperand(1));
    });

    it("DoesNotDeclareCyclicExpressionsEquivalent", () => {
        // 1. Arrange
        const a = new CsgCycleTestOperand();
        const b = new CsgCycleTestOperand();
        const first = new CsgPlacedExpression(a);
        const second = new CsgPlacedExpression(b);

        // Action
        const isFirstSameSolid = first.isSameSolid(second);
        const isSecondSameSolid = second.isSameSolid(first);
        const root = new CsgTree(CsgOperation.UNION);
        const isFirstAdded = root.addOperand(first);
        const containment = CsgPointClassification.classify(root, new Vector3Dd(), 0.1);

        // Assert
        expectFalse(isFirstSameSolid);
        expectFalse(isSecondSameSolid);
        expectTrue(isFirstAdded);
        expectEq(GeometryContainment.InvalidInput, containment);
    });

    it("DoesNotIgnoreUnknownScenePolicy", () => {
        // 1. Arrange
        const sphere = new SimpleBody();
        sphere.setGeometry(new Sphere(1));
        const leaf = new CsgBodyOperand(sphere);
        const child = new CsgTree(CsgOperation.UNION);
        const isLeafAdded = child.addOperand(leaf);
        const normal = new CsgPolicyTestOperand(child, false);
        const inverted = new CsgPolicyTestOperand(child, true);
        const first = new CsgTree(CsgOperation.UNION);
        const second = new CsgTree(CsgOperation.UNION);
        const isNormalAdded = first.addOperand(normal);
        const isInvertedAdded = second.addOperand(inverted);
        const leaves = new CsgRayLeafBatch();

        // Action
        const isFirstSameSolid = first.isSameSolid(second);
        const isSecondSameSolid = second.isSameSolid(first);
        const containment = CsgPointClassification.classify(first, new Vector3Dd(), 0.1);
        const solidStatus = CsgRayLeafQuery.query(
            first,
            Ray.fromAffine(new Vector3Dd(-3, 0, 0), new Vector3Dd(1, 0, 0)),
            new RayCrossingQuery(0, 10),
            leaves,
        );

        // Assert
        expectTrue(isLeafAdded);
        expectTrue(isNormalAdded);
        expectTrue(isInvertedAdded);
        expectFalse(isFirstSameSolid);
        expectFalse(isSecondSameSolid);
        expectEq(GeometryContainment.Unsupported, containment);
        expectEq(RaySolidQueryStatus.Unsupported, solidStatus);
        expectEq(0, leaves.size());
    });

    it("SceneSubclassMustOptIntoStructuralTraversal", () => {
        // 1. Arrange
        const sphere = new SimpleBody();
        sphere.setGeometry(new Sphere(1));
        const leaf = new CsgBodyOperand(sphere);
        const custom = new CsgPolicyTestTree();
        const leaves = new CsgRayLeafBatch();

        // Action
        const isLeafAdded = custom.addOperand(leaf);
        const root = new CsgTree(CsgOperation.UNION);
        const isCustomAdded = root.addOperand(custom);

        // Assert
        expectTrue(isLeafAdded);
        expectTrue(isCustomAdded);
        expectFalse(custom.isStructuralTraversalSafe());

        // Action
        const containment = CsgPointClassification.classify(root, new Vector3Dd(), 0.1);
        const solidStatus = CsgRayLeafQuery.query(
            root,
            Ray.fromAffine(new Vector3Dd(-3, 0, 0), new Vector3Dd(1, 0, 0)),
            new RayCrossingQuery(0, 10),
            leaves,
        );

        // Assert
        expectEq(GeometryContainment.Unsupported, containment);
        expectEq(RaySolidQueryStatus.Unsupported, solidStatus);
    });

    it("OpaqueExpressionMustOptIntoTraversal", () => {
        // 1. Arrange
        const sphere = new SimpleBody();
        sphere.setGeometry(new Sphere(1));
        const leaf = new CsgBodyOperand(sphere);
        const opaque = new CsgOpaqueTestExpression(leaf);
        const wrapped = new CsgPlacedExpression(opaque);
        const root = new CsgTree(CsgOperation.UNION);
        const isWrappedAdded = root.addOperand(wrapped);
        const leaves = new CsgRayLeafBatch();

        // Action
        const containment = CsgPointClassification.classify(root, new Vector3Dd(), 0.1);
        const solidStatus = CsgRayLeafQuery.query(
            root,
            Ray.fromAffine(new Vector3Dd(-3, 0, 0), new Vector3Dd(1, 0, 0)),
            new RayCrossingQuery(0, 10),
            leaves,
        );

        // Assert
        expectTrue(isWrappedAdded);
        expectEq(GeometryContainment.Unsupported, containment);
        expectEq(RaySolidQueryStatus.Unsupported, solidStatus);
        expectEq(0, leaves.size());
    });

    it("AssociatesAndDeduplicatesBooleanSolidSets", () => {
        // 1. Arrange
        const one = new SimpleBody();
        const two = new SimpleBody();
        const three = new SimpleBody();
        one.setGeometry(new Sphere(1));
        two.setGeometry(new Sphere(1));
        three.setGeometry(new Sphere(1));
        two.setPosition(new Vector3Dd(4, 0, 0));
        three.setPosition(new Vector3Dd(8, 0, 0));
        const a = new CsgBodyOperand(one);
        const b = new CsgBodyOperand(two);
        const c = new CsgBodyOperand(three);
        const inner = new CsgTree(CsgOperation.UNION);
        const flat = new CsgTree(CsgOperation.UNION);
        const nested = new CsgTree(CsgOperation.UNION);
        const isInnerCAdded = inner.addOperand(c);
        const isInnerBAdded = inner.addOperand(b);
        const isFlatAAdded = flat.addOperand(a);
        const isFlatBAdded = flat.addOperand(b);
        const isFlatCAdded = flat.addOperand(c);
        const isNestedInnerAdded = nested.addOperand(inner);
        const isSecondAAdded = nested.addOperand(a);
        const isThirdAAdded = nested.addOperand(a);

        // Action
        const isFirstSameSolid = flat.isSameSolid(nested);
        const isSecondSameSolid = nested.isSameSolid(flat);
        const innerI = new CsgTree(CsgOperation.INTERSECTION);
        const flatI = new CsgTree(CsgOperation.INTERSECTION);
        const nestedI = new CsgTree(CsgOperation.INTERSECTION);
        const isInnerICAdded = innerI.addOperand(c);
        const isInnerIBAdded = innerI.addOperand(b);
        const isFlatIAAdded = flatI.addOperand(a);
        const isFlatIBAdded = flatI.addOperand(b);
        const isFlatICAdded = flatI.addOperand(c);
        const isInnerIAdded = nestedI.addOperand(innerI);
        const isFifthAAdded = nestedI.addOperand(a);
        const isSixthAAdded = nestedI.addOperand(a);
        const isFlatISameSolid = flatI.isSameSolid(nestedI);
        const minusFlat = new CsgTree(CsgOperation.DIFFERENCE);
        const minusUnion = new CsgTree(CsgOperation.DIFFERENCE);
        const wrong = new CsgTree(CsgOperation.DIFFERENCE);
        const isMinusFlatAAdded = minusFlat.addOperand(a);
        const isMinusFlatBAdded = minusFlat.addOperand(b);
        const isMinusFlatCAdded = minusFlat.addOperand(c);
        const isMinusUnionAAdded = minusUnion.addOperand(a);
        const isMinusUnionInnerAdded = minusUnion.addOperand(inner);
        const isWrongBAdded = wrong.addOperand(b);
        const isWrongAAdded = wrong.addOperand(a);
        const isWrongCAdded = wrong.addOperand(c);
        const isMinusUnionSameSolid = minusFlat.isSameSolid(minusUnion);
        const isWrongSameSolid = minusFlat.isSameSolid(wrong);
        const translated = new CsgPlacedExpression(inner);
        const placementStatus = translated.setAffinePlacement(
            new Matrix4x4d().translation(1, 0, 0),
            new Matrix4x4d().translation(-1, 0, 0),
        );
        const different = new CsgTree(CsgOperation.UNION);
        const isDifferentAAdded = different.addOperand(a);
        const isTranslatedAdded = different.addOperand(translated);
        const isDifferentSameSolid = flat.isSameSolid(different);

        // Assert
        expectTrue(isInnerCAdded);
        expectTrue(isInnerBAdded);
        expectTrue(isFlatAAdded);
        expectTrue(isFlatBAdded);
        expectTrue(isFlatCAdded);
        expectTrue(isNestedInnerAdded);
        expectTrue(isSecondAAdded);
        expectTrue(isThirdAAdded);
        expectTrue(isFirstSameSolid);
        expectTrue(isSecondSameSolid);
        expectTrue(isInnerICAdded);
        expectTrue(isInnerIBAdded);
        expectTrue(isFlatIAAdded);
        expectTrue(isFlatIBAdded);
        expectTrue(isFlatICAdded);
        expectTrue(isInnerIAdded);
        expectTrue(isFifthAAdded);
        expectTrue(isSixthAAdded);
        expectTrue(isFlatISameSolid);
        expectTrue(isMinusFlatAAdded);
        expectTrue(isMinusFlatBAdded);
        expectTrue(isMinusFlatCAdded);
        expectTrue(isMinusUnionAAdded);
        expectTrue(isMinusUnionInnerAdded);
        expectTrue(isWrongBAdded);
        expectTrue(isWrongAAdded);
        expectTrue(isWrongCAdded);
        expectTrue(isMinusUnionSameSolid);
        expectFalse(isWrongSameSolid);
        expectEq(AffinePlacementStatus.Valid, placementStatus);
        expectTrue(isDifferentAAdded);
        expectTrue(isTranslatedAdded);
        expectFalse(isDifferentSameSolid);
    });

    it("DyadicCertificatesHandleUnrepresentableAffineIntermediates", () => {
        // 1. Arrange
        const planeA = new SimpleBody();
        const planeB = new SimpleBody();
        const quadricA = new SimpleBody();
        const quadricB = new SimpleBody();
        const sphere = new SimpleBody();
        const translatedQuadric = new SimpleBody();
        const nearby = new SimpleBody();
        const nearbyQuadric = new SimpleBody();
        planeA.setGeometry(new PlanarHalfSpace(0, 1, 0, -1));
        planeB.setGeometry(new PlanarHalfSpace(0, 1, 0.1, -1));
        quadricA.setGeometry(new QuadricSurface(new Vector3Dd(), new Vector3Dd(0, 0, 1), new Vector3Dd(), 0));
        quadricB.setGeometry(new QuadricSurface(new Vector3Dd(0, 0, 0.1), new Vector3Dd(0, 0, 1), new Vector3Dd(), 0));
        nearbyQuadric.setGeometry(
            new QuadricSurface(
                new Vector3Dd(0, 0, JavaMath.nextAfter(0.1, 1)),
                new Vector3Dd(0, 0, 1),
                new Vector3Dd(),
                0,
            ),
        );
        sphere.setGeometry(new Sphere(1));
        translatedQuadric.setGeometry(
            new QuadricSurface(new Vector3Dd(1, 1, 1), new Vector3Dd(), new Vector3Dd(0, 0, 2), 0),
        );
        nearby.setGeometry(new PlanarHalfSpace(0, 1, JavaMath.nextAfter(0.1, 1), -1));
        const linear = Matrix4x4d.identityMatrix().withVal(0, 1, 0.1).withVal(1, 2, 0.1);
        const inverse = Matrix4x4d.identityMatrix().withVal(0, 1, -0.1).withVal(0, 2, 0.01).withVal(1, 2, -0.1);
        const planeBPlacementStatus = planeB.setAffinePlacement(linear, inverse);
        const quadricBPlacementStatus = quadricB.setAffinePlacement(linear, inverse);
        const nearbyQuadricPlacementStatus = nearbyQuadric.setAffinePlacement(linear, inverse);
        const nearbyPlacementStatus = nearby.setAffinePlacement(linear, inverse);
        const spherePlacementStatus = sphere.setAffinePlacement(linear, inverse);
        const shifted = new Matrix4x4d().translation(0, 0.1, 1).multiply(linear);
        const shiftedInverse = inverse.multiply(new Matrix4x4d().translation(0, -0.1, -1));
        const translatedQuadricPlacementStatus = translatedQuadric.setAffinePlacement(shifted, shiftedInverse);
        const pa = new CsgBodyOperand(planeA);
        const pb = new CsgBodyOperand(planeB);
        const qa = new CsgBodyOperand(quadricA);
        const qb = new CsgBodyOperand(quadricB);
        const s = new CsgBodyOperand(sphere);
        const q = new CsgBodyOperand(translatedQuadric);
        const n = new CsgBodyOperand(nearby);
        const nq = new CsgBodyOperand(nearbyQuadric);

        // Action
        const isFirstSameSolid = pa.isSameSolid(pb);
        const isSecondSameSolid = pb.isSameSolid(pa);
        const isThirdSameSolid = pa.isSameSolid(n);
        const isFourthSameSolid = qa.isSameSolid(qb);
        const isFifthSameSolid = qb.isSameSolid(qa);
        const isSixthSameSolid = qa.isSameSolid(nq);
        const isSeventhSameSolid = s.isSameSolid(q);
        const isEighthSameSolid = q.isSameSolid(s);

        // Assert
        expectEq(AffinePlacementStatus.Valid, planeBPlacementStatus);
        expectEq(AffinePlacementStatus.Valid, quadricBPlacementStatus);
        expectEq(AffinePlacementStatus.Valid, nearbyQuadricPlacementStatus);
        expectEq(AffinePlacementStatus.Valid, nearbyPlacementStatus);
        expectEq(AffinePlacementStatus.Valid, spherePlacementStatus);
        expectEq(AffinePlacementStatus.Valid, translatedQuadricPlacementStatus);
        expectTrue(isFirstSameSolid);
        expectTrue(isSecondSameSolid);
        expectFalse(isThirdSameSolid);
        expectTrue(isFourthSameSolid);
        expectTrue(isFifthSameSolid);
        expectFalse(isSixthSameSolid);
        expectTrue(isSeventhSameSolid);
        expectTrue(isEighthSameSolid);
    });

    it("DyadicGramHandlesRoundedRadiusProducts", () => {
        // 1. Arrange
        const a = new SimpleBody();
        const b = new SimpleBody();
        const nearby = new SimpleBody();
        a.setGeometry(new Sphere(0.1));
        b.setGeometry(new Sphere(0.1));
        nearby.setGeometry(new Sphere(JavaMath.nextAfter(0.1, 1)));
        const forwardA = new Matrix4x4d().scale(5, 5, 5);
        const inverseA = new Matrix4x4d().scale(0.2, 0.2, 0.2);
        const forwardB = Matrix4x4d.identityMatrix()
            .withVal(0, 0, 3)
            .withVal(0, 1, -4)
            .withVal(1, 0, 4)
            .withVal(1, 1, 3)
            .withVal(2, 2, 5);
        const inverseB = Matrix4x4d.identityMatrix()
            .withVal(0, 0, 0.12)
            .withVal(0, 1, 0.16)
            .withVal(1, 0, -0.16)
            .withVal(1, 1, 0.12)
            .withVal(2, 2, 0.2);
        const inverseAPlacementStatus = a.setAffinePlacement(forwardA, inverseA);
        const secondPlacementStatus = b.setAffinePlacement(forwardB, inverseB);
        const nearbyPlacementStatus = nearby.setAffinePlacement(forwardB, inverseB);
        const aa = new CsgBodyOperand(a);
        const bb = new CsgBodyOperand(b);
        const cc = new CsgBodyOperand(nearby);

        // Action
        const isFirstSameSolid = aa.isSameSolid(bb);
        const isSecondSameSolid = bb.isSameSolid(aa);
        const isThirdSameSolid = aa.isSameSolid(cc);

        // Assert
        expectEq(AffinePlacementStatus.Valid, inverseAPlacementStatus);
        expectEq(AffinePlacementStatus.Valid, secondPlacementStatus);
        expectEq(AffinePlacementStatus.Valid, nearbyPlacementStatus);
        expectTrue(isFirstSameSolid);
        expectTrue(isSecondSameSolid);
        expectFalse(isThirdSameSolid);
    });
});
