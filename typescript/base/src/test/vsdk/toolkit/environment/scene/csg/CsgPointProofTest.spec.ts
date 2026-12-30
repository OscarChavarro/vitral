// Port of cpp/base/src/test/vsdk/toolkit/environment/scene/csg/CsgPointProofTest.cpp
import { describe, it } from "vitest";
import { expectDoubleEq, expectEq, expectFalse, expectGt, expectNear, expectTrue } from "../../../GTestAssertions.js";
import { AffinePlacementStatus } from "vsdk/toolkit/environment/scene/AffinePlacementStatus.js";
import { CsgBodyOperand } from "vsdk/toolkit/environment/scene/csg/CsgBodyOperand.js";
import { CsgOperation } from "vsdk/toolkit/environment/scene/csg/CsgOperation.js";
import { CsgPlacedExpression } from "vsdk/toolkit/environment/scene/csg/CsgPlacedExpression.js";
import { CsgPointAttribution } from "vsdk/toolkit/environment/scene/csg/CsgPointAttribution.js";
import { CsgPointClassification } from "vsdk/toolkit/environment/scene/csg/CsgPointClassification.js";
import { CsgPointProof } from "vsdk/toolkit/environment/scene/csg/CsgPointProof.js";
import { CsgPointWitness } from "vsdk/toolkit/environment/scene/csg/CsgPointWitness.js";
import { CsgTestOperand } from "./CsgTestOperand.js";
import { CsgTree } from "vsdk/toolkit/environment/scene/csg/CsgTree.js";
import { GeometryContainment } from "vsdk/toolkit/environment/geometry/element/GeometryContainment.js";
import { Matrix4x4d } from "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.js";
import { QuadricSurface } from "vsdk/toolkit/environment/geometry/volume/QuadricSurface.js";
import { SimpleBody } from "vsdk/toolkit/environment/scene/SimpleBody.js";
import { Sphere } from "vsdk/toolkit/environment/geometry/volume/Sphere.js";
import { UncertifiedTestBody } from "./UncertifiedTestBody.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";

describe("CsgPointProofTest", () => {
    it("RecordsConjunctiveLeafFactsAndBoundaryOrientation", () => {
        // 1. Arrange
        const outer = new SimpleBody();
        const inner = new SimpleBody();
        const distant = new SimpleBody();
        outer.setGeometry(new Sphere(2));
        inner.setGeometry(new Sphere(1));
        distant.setGeometry(new Sphere(1));
        distant.setPosition(new Vector3Dd(10, 0, 0));
        const a = new CsgBodyOperand(outer);
        const b = new CsgBodyOperand(inner);
        const c = new CsgBodyOperand(distant);
        const united = new CsgTree(CsgOperation.UNION);
        const intersection = new CsgTree(CsgOperation.INTERSECTION);
        const difference = new CsgTree(CsgOperation.DIFFERENCE);
        const isUnitedAAdded = united.addOperand(a);
        const isCAdded = united.addOperand(c);
        const isIntersectionAAdded = intersection.addOperand(a);
        const isIntersectionBAdded = intersection.addOperand(b);
        const isDifferenceAAdded = difference.addOperand(a);
        const isDifferenceBAdded = difference.addOperand(b);
        const proof = new CsgPointProof();

        // Action
        const unitedContainment = CsgPointClassification.classifyWithProof(united, new Vector3Dd(5, 0, 0), 0.1, proof);

        // Assert
        expectTrue(isUnitedAAdded);
        expectTrue(isCAdded);
        expectTrue(isIntersectionAAdded);
        expectTrue(isIntersectionBAdded);
        expectTrue(isDifferenceAAdded);
        expectTrue(isDifferenceBAdded);
        expectEq(GeometryContainment.Outside, unitedContainment);
        expectTrue(proof.isAvailable());
        expectEq(2, proof.getCount());
        expectEq(GeometryContainment.Outside, proof.getEvidence(0)!.getClassification());
        expectEq(GeometryContainment.Outside, proof.getEvidence(1)!.getClassification());
        expectEq(a, proof.getEvidence(0)!.getPath().getOperand(0));
        expectEq(c, proof.getEvidence(1)!.getPath().getOperand(0));
        expectDoubleEq(5, proof.getEvidence(0)!.getPoint().x());
        expectDoubleEq(0.1, proof.getEvidence(0)!.getTolerance());

        // Action
        const intersectionContainment = CsgPointClassification.classifyWithProof(
            intersection,
            new Vector3Dd(),
            0.1,
            proof,
        );

        // Assert
        expectEq(GeometryContainment.Inside, intersectionContainment);
        expectEq(2, proof.getCount());
        expectEq(GeometryContainment.Inside, proof.getEvidence(0)!.getClassification());
        expectEq(GeometryContainment.Inside, proof.getEvidence(1)!.getClassification());

        // Action
        const thirdContainment = CsgPointClassification.classifyWithProof(
            difference,
            new Vector3Dd(1, 0, 0),
            0.01,
            proof,
        );

        // Assert
        expectEq(GeometryContainment.Boundary, thirdContainment);
        expectEq(2, proof.getCount());
        expectEq(GeometryContainment.Boundary, proof.getEvidence(1)!.getClassification());
        expectTrue(proof.getEvidence(1)!.getPath().isReversed());
        expectEq(null, proof.getEvidence(2));

        // Action
        const fourthContainment = CsgPointClassification.classifyWithProof(difference, new Vector3Dd(), -1, proof);

        // Assert
        expectEq(GeometryContainment.InvalidInput, fourthContainment);
        expectFalse(proof.isAvailable());
    });

    it("SimplifiesEqualSpheresButNotMerelyNearbySurfaces", () => {
        // 1. Arrange
        const solid = new SimpleBody();
        const equalButDistinct = new SimpleBody();
        const almostEqual = new SimpleBody();
        solid.setGeometry(new Sphere(1));
        equalButDistinct.setGeometry(new Sphere(1));
        almostEqual.setGeometry(new Sphere(1));
        almostEqual.setPosition(new Vector3Dd(0.0001, 0, 0));
        const a = new CsgBodyOperand(solid);
        const alias = new CsgBodyOperand(solid);
        const other = new CsgBodyOperand(equalButDistinct);
        const nearOther = new CsgBodyOperand(almostEqual);
        const united = new CsgTree(CsgOperation.UNION);
        const intersection = new CsgTree(CsgOperation.INTERSECTION);
        const difference = new CsgTree(CsgOperation.DIFFERENCE);
        const unknown = new CsgTree(CsgOperation.DIFFERENCE);
        const isUnitedAAdded = united.addOperand(a);
        const isUnitedAliasAdded = united.addOperand(alias);
        const isIntersectionAAdded = intersection.addOperand(a);
        const isIntersectionAliasAdded = intersection.addOperand(alias);
        const isDifferenceAAdded = difference.addOperand(a);
        const isDifferenceAliasAdded = difference.addOperand(alias);
        const isUnknownAAdded = unknown.addOperand(a);
        const isNearOtherAdded = unknown.addOperand(nearOther);
        const proof = new CsgPointProof();

        // Action
        const unitedContainment = CsgPointClassification.classifyWithProof(united, new Vector3Dd(1, 0, 0), 0.01, proof);
        const intersectionContainment = CsgPointClassification.classify(intersection, new Vector3Dd(1, 0, 0), 0.01);

        // Assert
        expectTrue(isUnitedAAdded);
        expectTrue(isUnitedAliasAdded);
        expectTrue(isIntersectionAAdded);
        expectTrue(isIntersectionAliasAdded);
        expectTrue(isDifferenceAAdded);
        expectTrue(isDifferenceAliasAdded);
        expectTrue(isUnknownAAdded);
        expectTrue(isNearOtherAdded);
        expectEq(GeometryContainment.Boundary, unitedContainment);
        expectEq(2, proof.getCount());
        expectEq(GeometryContainment.Boundary, intersectionContainment);

        // Action
        const differenceContainment = CsgPointClassification.classifyWithProof(
            difference,
            new Vector3Dd(1, 0, 0),
            0.01,
            proof,
        );
        const equalGeometry = new CsgTree(CsgOperation.DIFFERENCE);
        const isEqualGeometryAAdded = equalGeometry.addOperand(a);
        const isOtherAdded = equalGeometry.addOperand(other);

        // Assert
        expectEq(GeometryContainment.Outside, differenceContainment);
        expectEq(2, proof.getCount());
        expectTrue(proof.getEvidence(1)!.getPath().isReversed());
        expectTrue(isEqualGeometryAAdded);
        expectTrue(isOtherAdded);

        // Action
        const equalGeometryContainment = CsgPointClassification.classifyWithProof(
            equalGeometry,
            new Vector3Dd(1, 0, 0),
            0.01,
            proof,
        );

        // Assert
        expectEq(GeometryContainment.Outside, equalGeometryContainment);
        expectEq(2, proof.getCount());

        // Action
        const unknownContainment = CsgPointClassification.classifyWithProof(
            unknown,
            new Vector3Dd(1, 0, 0),
            0.01,
            proof,
        );
        const uncertain = new CsgTestOperand(GeometryContainment.Indeterminate);
        const selfWithUnknown = new CsgTree(CsgOperation.DIFFERENCE);
        const isSelfWithUnknownAAdded = selfWithUnknown.addOperand(a);
        const isSelfWithUnknownAliasAdded = selfWithUnknown.addOperand(alias);
        const isUncertainAdded = selfWithUnknown.addOperand(uncertain);

        // Assert
        expectEq(GeometryContainment.Indeterminate, unknownContainment);
        expectFalse(proof.isAvailable());
        expectTrue(isSelfWithUnknownAAdded);
        expectTrue(isSelfWithUnknownAliasAdded);
        expectTrue(isUncertainAdded);

        // Action
        const selfWithUnknownContainment = CsgPointClassification.classifyWithProof(
            selfWithUnknown,
            new Vector3Dd(1, 0, 0),
            0.01,
            proof,
        );

        // Assert
        expectEq(GeometryContainment.Outside, selfWithUnknownContainment);
        expectEq(2, proof.getCount());
    });

    it("CarriesAllLeafFactsThroughPlacedNestedExpression", () => {
        // 1. Arrange
        const left = new SimpleBody();
        const right = new SimpleBody();
        left.setGeometry(new Sphere(1));
        right.setGeometry(new Sphere(1));
        right.setPosition(new Vector3Dd(10, 0, 0));
        const a = new CsgBodyOperand(left);
        const b = new CsgBodyOperand(right);
        const child = new CsgTree(CsgOperation.UNION);
        const isAAdded = child.addOperand(a);
        const isBAdded = child.addOperand(b);
        const placed = new CsgPlacedExpression(child);
        const forward = new Matrix4x4d().translation(3, 0, 0).multiply(new Matrix4x4d().scale(2, 1, 1));
        const inverse = new Matrix4x4d().scale(0.5, 1, 1).multiply(new Matrix4x4d().translation(-3, 0, 0));
        const placementStatus = placed.setAffinePlacement(forward, inverse);
        const root = new CsgTree(CsgOperation.UNION);
        const isPlacedAdded = root.addOperand(placed);
        const proof = new CsgPointProof();

        // Action
        const containment = CsgPointClassification.classifyWithProof(root, new Vector3Dd(13, 0, 0), 0.1, proof);

        // Assert
        expectTrue(isAAdded);
        expectTrue(isBAdded);
        expectEq(AffinePlacementStatus.Valid, placementStatus);
        expectTrue(isPlacedAdded);
        expectEq(GeometryContainment.Outside, containment);
        expectEq(2, proof.getCount());
        expectEq(placed, proof.getEvidence(0)!.getPath().getOperand(0));
        expectEq(a, proof.getEvidence(0)!.getPath().getOperand(1));
        expectEq(placed, proof.getEvidence(1)!.getPath().getOperand(0));
        expectEq(b, proof.getEvidence(1)!.getPath().getOperand(1));
        expectNear(5, proof.getEvidence(0)!.getPoint().x(), 1e-12);
        expectGt(proof.getEvidence(0)!.getTolerance(), 0.05);
    });

    it("EquivalentUnsupportedLeafUsesCertifiedSiblingInEitherOrder", () => {
        // 1. Arrange
        const sphere = new SimpleBody();
        const quadric = new UncertifiedTestBody();
        sphere.setGeometry(new Sphere(1));
        quadric.setGeometry(new QuadricSurface(new Vector3Dd(1, 1, 1), new Vector3Dd(), new Vector3Dd(), -1));
        const a = new CsgBodyOperand(sphere);
        const b = new CsgBodyOperand(quadric);
        const owners = new CsgPointAttribution();
        let found = false;

        // Action
        const isSameSolid = a.isSameSolid(b);
        const firstContainment = b.classifyPointCertified(new Vector3Dd(1, 0, 0), 0.01);
        const first = new CsgTree(CsgOperation.UNION);
        const second = new CsgTree(CsgOperation.UNION);
        const difference = new CsgTree(CsgOperation.DIFFERENCE);
        const isFirstAAdded = first.addOperand(a);
        const isFirstBAdded = first.addOperand(b);
        const isSecondBAdded = second.addOperand(b);
        const isSecondAAdded = second.addOperand(a);
        const isDifferenceBAdded = difference.addOperand(b);
        const isDifferenceAAdded = difference.addOperand(a);
        const firstContainment2 = CsgPointClassification.classifyWithAttribution(
            first,
            new Vector3Dd(1, 0, 0),
            0.01,
            owners,
        );

        // Assert
        expectTrue(isSameSolid);
        expectEq(GeometryContainment.Unsupported, firstContainment);
        expectTrue(isFirstAAdded);
        expectTrue(isFirstBAdded);
        expectTrue(isSecondBAdded);
        expectTrue(isSecondAAdded);
        expectTrue(isDifferenceBAdded);
        expectTrue(isDifferenceAAdded);
        expectEq(GeometryContainment.Boundary, firstContainment2);
        expectEq(2, owners.getCount());
        expectEq(a, owners.getOwner(0)!.getOperand(0));
        expectEq(b, owners.getOwner(1)!.getOperand(0));

        // Action
        const thirdContainment = CsgPointClassification.classifyWithAttribution(
            second,
            new Vector3Dd(1, 0, 0),
            0.01,
            owners,
        );
        const proof = new CsgPointProof();
        const proofContainment = CsgPointClassification.classifyWithProof(second, new Vector3Dd(1, 0, 0), 0.01, proof);

        // Assert
        expectEq(GeometryContainment.Boundary, thirdContainment);
        expectEq(2, owners.getCount());
        expectEq(b, owners.getOwner(0)!.getOperand(0));
        expectEq(a, owners.getOwner(1)!.getOperand(0));
        expectEq(GeometryContainment.Boundary, proofContainment);
        for (let i = 0; i < proof.getCount(); ++i)
            if (proof.getEvidence(i)!.isEquivalence()) {
                found = true;
                expectEq(a, proof.getEvidence(i)!.getPath().getOperand(0));
                expectEq(b, proof.getEvidence(i)!.getEquivalentPath().getOperand(0));
            }
        expectTrue(found);

        // Action
        const differenceContainment = CsgPointClassification.classify(difference, new Vector3Dd(1, 0, 0), 0.01);

        // Assert
        expectEq(GeometryContainment.Outside, differenceContainment);
    });

    it("DoesNotTransferAcrossDistinctOrUncertainShapes", () => {
        // 1. Arrange
        const sphere = new SimpleBody();
        const quadric = new UncertifiedTestBody();
        const opposite = new UncertifiedTestBody();
        sphere.setGeometry(new Sphere(1));
        quadric.setGeometry(new QuadricSurface(new Vector3Dd(1, 1, 1), new Vector3Dd(), new Vector3Dd(), -1.000001));
        opposite.setGeometry(new QuadricSurface(new Vector3Dd(-1, -1, -1), new Vector3Dd(), new Vector3Dd(), 1));
        const a = new CsgBodyOperand(sphere);
        const b = new CsgBodyOperand(quadric);
        const c = new CsgBodyOperand(opposite);
        const first = new CsgTree(CsgOperation.UNION);
        const second = new CsgTree(CsgOperation.INTERSECTION);
        const isFirstAAdded = first.addOperand(a);
        const isBAdded = first.addOperand(b);
        const isSecondAAdded = second.addOperand(a);
        const isCAdded = second.addOperand(c);

        // Action
        const firstContainment = CsgPointClassification.classify(first, new Vector3Dd(1, 0, 0), 0.01);
        const secondContainment = CsgPointClassification.classify(second, new Vector3Dd(1, 0, 0), 0.01);
        const equal = new CsgTree(CsgOperation.UNION);
        const same = new UncertifiedTestBody();
        same.setGeometry(new QuadricSurface(new Vector3Dd(1, 1, 1), new Vector3Dd(), new Vector3Dd(), -1));
        const sameOperand = new CsgBodyOperand(same);
        const isEqualAAdded = equal.addOperand(a);
        const isSameOperandAdded = equal.addOperand(sameOperand);
        const equalContainment = CsgPointClassification.classify(equal, new Vector3Dd(1, 0, 0), 0);

        // Assert
        expectTrue(isFirstAAdded);
        expectTrue(isBAdded);
        expectTrue(isSecondAAdded);
        expectTrue(isCAdded);
        expectEq(GeometryContainment.Unsupported, firstContainment);
        expectEq(GeometryContainment.Unsupported, secondContainment);
        expectTrue(isEqualAAdded);
        expectTrue(isSameOperandAdded);
        expectEq(GeometryContainment.Indeterminate, equalContainment);
    });

    it("EquivalentLeafRelationKeepsNestedPlacementAndDifferenceParity", () => {
        // 1. Arrange
        const outer = new SimpleBody();
        const sphere = new SimpleBody();
        const quadric = new UncertifiedTestBody();
        outer.setGeometry(new Sphere(2));
        sphere.setGeometry(new Sphere(1));
        quadric.setGeometry(new QuadricSurface(new Vector3Dd(1, 1, 1), new Vector3Dd(), new Vector3Dd(), -1));
        const a = new CsgBodyOperand(outer);
        const b = new CsgBodyOperand(sphere);
        const c = new CsgBodyOperand(quadric);
        const child = new CsgTree(CsgOperation.DIFFERENCE);
        const isAAdded = child.addOperand(a);
        const isBAdded = child.addOperand(b);
        const isCAdded = child.addOperand(c);
        const placed = new CsgPlacedExpression(child);
        const placementStatus = placed.setAffinePlacement(
            new Matrix4x4d().translation(3, 0, 0).multiply(new Matrix4x4d().scale(2, 1, 1)),
            new Matrix4x4d().scale(0.5, 1, 1).multiply(new Matrix4x4d().translation(-3, 0, 0)),
        );
        const root = new CsgTree(CsgOperation.UNION);
        const isPlacedAdded = root.addOperand(placed);
        const proof = new CsgPointProof();
        let found = false;
        const owners = new CsgPointAttribution();

        // Action
        const proofContainment = CsgPointClassification.classifyWithProof(root, new Vector3Dd(5, 0, 0), 0.1, proof);

        // Assert
        expectTrue(isAAdded);
        expectTrue(isBAdded);
        expectTrue(isCAdded);
        expectEq(AffinePlacementStatus.Valid, placementStatus);
        expectTrue(isPlacedAdded);
        expectEq(GeometryContainment.Boundary, proofContainment);
        for (let i = 0; i < proof.getCount(); ++i)
            if (proof.getEvidence(i)!.isEquivalence()) {
                found = true;
                const source = proof.getEvidence(i)!.getPath();
                const recipient = proof.getEvidence(i)!.getEquivalentPath();
                expectEq(2, source.getLength());
                expectEq(2, recipient.getLength());
                expectEq(placed, source.getOperand(0));
                expectEq(b, source.getOperand(1));
                expectEq(placed, recipient.getOperand(0));
                expectEq(c, recipient.getOperand(1));
                expectTrue(source.isReversed());
                expectTrue(recipient.isReversed());
            }
        expectTrue(found);

        // Action
        const ownersContainment = CsgPointClassification.classifyWithAttribution(
            root,
            new Vector3Dd(5, 0, 0),
            0.1,
            owners,
        );

        // Assert
        expectEq(GeometryContainment.Boundary, ownersContainment);
        expectEq(2, owners.getCount());
        expectTrue(owners.getOwner(0)!.isReversed());
        expectTrue(owners.getOwner(1)!.isReversed());
    });

    it("EquivalentCompositeCanReuseProofWithoutInventingOwners", () => {
        // 1. Arrange
        const sphere = new SimpleBody();
        const quadric = new UncertifiedTestBody();
        sphere.setGeometry(new Sphere(1));
        quadric.setGeometry(new QuadricSurface(new Vector3Dd(1, 1, 1), new Vector3Dd(), new Vector3Dd(), -1));
        const a = new CsgBodyOperand(sphere);
        const b = new CsgBodyOperand(quadric);
        const known = new CsgTree(CsgOperation.UNION);
        const unknown = new CsgTree(CsgOperation.UNION);
        const root = new CsgTree(CsgOperation.UNION);
        const isAAdded = known.addOperand(a);
        const isBAdded = unknown.addOperand(b);
        const isUnknownAdded = root.addOperand(unknown);
        const isKnownAdded = root.addOperand(known);
        let relation = false;
        const owners = new CsgPointAttribution();
        const witness = new CsgPointWitness();

        // Action
        const isSameSolid = known.isSameSolid(unknown);
        const proof = new CsgPointProof();
        const proofContainment = CsgPointClassification.classifyWithProof(root, new Vector3Dd(1, 0, 0), 0.01, proof);
        for (let i = 0; i < proof.getCount(); ++i)
            if (proof.getEvidence(i)!.isEquivalence()) {
                const fact = proof.getEvidence(i)!;
                if (fact.getPath().getOperand(0) === known && fact.getEquivalentPath().getOperand(0) === unknown)
                    relation = true;
            }
        const ownersContainment = CsgPointClassification.classifyWithAttribution(
            root,
            new Vector3Dd(1, 0, 0),
            0.01,
            owners,
        );
        const witnessContainment = CsgPointClassification.classifyWithWitness(
            root,
            new Vector3Dd(1, 0, 0),
            0.01,
            witness,
        );

        // Assert
        expectTrue(isAAdded);
        expectTrue(isBAdded);
        expectTrue(isUnknownAdded);
        expectTrue(isKnownAdded);
        expectTrue(isSameSolid);
        expectEq(GeometryContainment.Boundary, proofContainment);
        expectTrue(proof.isAvailable());
        expectTrue(relation);
        expectEq(GeometryContainment.Boundary, ownersContainment);
        expectFalse(owners.isComplete());
        expectEq(GeometryContainment.Boundary, witnessContainment);
        expectEq(2, witness.getLength());
        expectEq(known, witness.getOperand(0));
        expectEq(a, witness.getOperand(1));
    });
});
