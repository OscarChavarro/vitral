package vsdk.toolkit.environment.scene.csg;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.element.GeometryContainment;
import vsdk.toolkit.environment.geometry.volume.QuadricSurface;
import vsdk.toolkit.environment.geometry.volume.Sphere;
import vsdk.toolkit.environment.scene.AffinePlacementStatus;
import vsdk.toolkit.environment.scene.SimpleBody;

import static vsdk.toolkit.GTestAssertions.expectDoubleEq;
import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectFalse;
import static vsdk.toolkit.GTestAssertions.expectGt;
import static vsdk.toolkit.GTestAssertions.expectNear;
import static vsdk.toolkit.GTestAssertions.expectTrue;

/**
Port of
`cpp/base/src/test/vsdk/toolkit/environment/scene/csg/CsgPointProofTest.cpp`;
each test method has the name of its cpp test.
*/
class CsgPointProofTest
{
    @Test
    void RecordsConjunctiveLeafFactsAndBoundaryOrientation()
    {
        // 1. Arrange
        SimpleBody outer = new SimpleBody();
        SimpleBody inner = new SimpleBody();
        SimpleBody distant = new SimpleBody();
        outer.setGeometry(new Sphere(2));
        inner.setGeometry(new Sphere(1));
        distant.setGeometry(new Sphere(1));
        distant.setPosition(new Vector3Dd(10,0,0));
        CsgBodyOperand a = new CsgBodyOperand(outer);
        CsgBodyOperand b = new CsgBodyOperand(inner);
        CsgBodyOperand c = new CsgBodyOperand(distant);
        CsgTree united = new CsgTree(CsgOperation.UNION);
        CsgTree intersection = new CsgTree(CsgOperation.INTERSECTION);
        CsgTree difference = new CsgTree(CsgOperation.DIFFERENCE);
        boolean unitedAAdded = united.addOperand(a);
        boolean cAdded = united.addOperand(c);
        boolean intersectionAAdded = intersection.addOperand(a);
        boolean intersectionBAdded = intersection.addOperand(b);
        boolean differenceAAdded = difference.addOperand(a);
        boolean differenceBAdded = difference.addOperand(b);
        CsgPointProof proof = new CsgPointProof();

        // Action
        GeometryContainment firstContainment =
            CsgPointClassification.classifyWithProof(united,new Vector3Dd(5,0,0),0.1,proof);

        // Assert
        expectTrue(unitedAAdded);
        expectTrue(cAdded);
        expectTrue(intersectionAAdded);
        expectTrue(intersectionBAdded);
        expectTrue(differenceAAdded);
        expectTrue(differenceBAdded);
        expectEq(GeometryContainment.Outside, firstContainment);
        expectTrue(proof.isAvailable());
        expectEq(2, proof.getCount());
        expectEq(GeometryContainment.Outside, proof.getEvidence(0).getClassification());
        expectEq(GeometryContainment.Outside, proof.getEvidence(1).getClassification());
        expectEq(a, proof.getEvidence(0).getPath().getOperand(0));
        expectEq(c, proof.getEvidence(1).getPath().getOperand(0));
        expectDoubleEq(5, proof.getEvidence(0).getPoint().x());
        expectDoubleEq(0.1, proof.getEvidence(0).getTolerance());

        // Action
        GeometryContainment secondContainment =
            CsgPointClassification.classifyWithProof(intersection,new Vector3Dd(),0.1,proof);

        // Assert
        expectEq(GeometryContainment.Inside, secondContainment);
        expectEq(2, proof.getCount());
        expectEq(GeometryContainment.Inside, proof.getEvidence(0).getClassification());
        expectEq(GeometryContainment.Inside, proof.getEvidence(1).getClassification());

        // Action
        GeometryContainment thirdContainment =
            CsgPointClassification.classifyWithProof(difference,new Vector3Dd(1,0,0),0.01,proof);

        // Assert
        expectEq(GeometryContainment.Boundary, thirdContainment);
        expectEq(2, proof.getCount());
        expectEq(GeometryContainment.Boundary, proof.getEvidence(1).getClassification());
        expectTrue(proof.getEvidence(1).getPath().isReversed());
        expectEq(null, proof.getEvidence(2));

        // Action
        GeometryContainment fourthContainment =
            CsgPointClassification.classifyWithProof(difference,new Vector3Dd(),-1,proof);

        // Assert
        expectEq(GeometryContainment.InvalidInput, fourthContainment);
        expectFalse(proof.isAvailable());
    }

    @Test
    void SimplifiesEqualSpheresButNotMerelyNearbySurfaces()
    {
        // 1. Arrange
        SimpleBody solid = new SimpleBody();
        SimpleBody equalButDistinct = new SimpleBody();
        SimpleBody almostEqual = new SimpleBody();
        solid.setGeometry(new Sphere(1));
        equalButDistinct.setGeometry(new Sphere(1));
        almostEqual.setGeometry(new Sphere(1));
        almostEqual.setPosition(new Vector3Dd(0.0001,0,0));
        CsgBodyOperand a = new CsgBodyOperand(solid);
        CsgBodyOperand alias = new CsgBodyOperand(solid);
        CsgBodyOperand other = new CsgBodyOperand(equalButDistinct);
        CsgBodyOperand nearOther = new CsgBodyOperand(almostEqual);
        CsgTree united = new CsgTree(CsgOperation.UNION);
        CsgTree intersection = new CsgTree(CsgOperation.INTERSECTION);
        CsgTree difference = new CsgTree(CsgOperation.DIFFERENCE);
        CsgTree unknown = new CsgTree(CsgOperation.DIFFERENCE);
        boolean unitedAAdded = united.addOperand(a);
        boolean unitedAliasAdded = united.addOperand(alias);
        boolean intersectionAAdded = intersection.addOperand(a);
        boolean intersectionAliasAdded = intersection.addOperand(alias);
        boolean differenceAAdded = difference.addOperand(a);
        boolean differenceAliasAdded = difference.addOperand(alias);
        boolean unknownAAdded = unknown.addOperand(a);
        boolean nearOtherAdded = unknown.addOperand(nearOther);
        CsgPointProof proof = new CsgPointProof();

        // Action
        GeometryContainment unitedContainment =
            CsgPointClassification.classifyWithProof(united,new Vector3Dd(1,0,0),0.01,proof);
        GeometryContainment intersectionContainment =
            CsgPointClassification.classify(intersection,new Vector3Dd(1,0,0),0.01);

        // Assert
        expectTrue(unitedAAdded);
        expectTrue(unitedAliasAdded);
        expectTrue(intersectionAAdded);
        expectTrue(intersectionAliasAdded);
        expectTrue(differenceAAdded);
        expectTrue(differenceAliasAdded);
        expectTrue(unknownAAdded);
        expectTrue(nearOtherAdded);
        expectEq(GeometryContainment.Boundary, unitedContainment);
        expectEq(2, proof.getCount());
        expectEq(GeometryContainment.Boundary, intersectionContainment);

        // Action
        GeometryContainment differenceContainment =
            CsgPointClassification.classifyWithProof(difference,new Vector3Dd(1,0,0),0.01,proof);
        CsgTree equalGeometry = new CsgTree(CsgOperation.DIFFERENCE);
        boolean equalGeometryAAdded = equalGeometry.addOperand(a);
        boolean otherAdded = equalGeometry.addOperand(other);

        // Assert
        expectEq(GeometryContainment.Outside, differenceContainment);
        expectEq(2, proof.getCount());
        expectTrue(proof.getEvidence(1).getPath().isReversed());
        expectTrue(equalGeometryAAdded);
        expectTrue(otherAdded);

        // Action
        GeometryContainment equalGeometryContainment =
            CsgPointClassification.classifyWithProof(equalGeometry,new Vector3Dd(1,0,0),0.01,proof);

        // Assert
        expectEq(GeometryContainment.Outside, equalGeometryContainment);
        expectEq(2, proof.getCount());

        // Action
        GeometryContainment unknownContainment =
            CsgPointClassification.classifyWithProof(unknown,new Vector3Dd(1,0,0),0.01,proof);
        CsgTestOperand uncertain = new CsgTestOperand(GeometryContainment.Indeterminate);
        CsgTree selfWithUnknown = new CsgTree(CsgOperation.DIFFERENCE);
        boolean selfWithUnknownAAdded = selfWithUnknown.addOperand(a);
        boolean selfWithUnknownAliasAdded = selfWithUnknown.addOperand(alias);
        boolean uncertainAdded = selfWithUnknown.addOperand(uncertain);

        // Assert
        expectEq(GeometryContainment.Indeterminate, unknownContainment);
        expectFalse(proof.isAvailable());
        expectTrue(selfWithUnknownAAdded);
        expectTrue(selfWithUnknownAliasAdded);
        expectTrue(uncertainAdded);

        // Action
        GeometryContainment selfWithUnknownContainment =
            CsgPointClassification.classifyWithProof(selfWithUnknown,new Vector3Dd(1,0,0),0.01,proof);

        // Assert
        expectEq(GeometryContainment.Outside, selfWithUnknownContainment);
        expectEq(2, proof.getCount());
    }

    @Test
    void CarriesAllLeafFactsThroughPlacedNestedExpression()
    {
        // 1. Arrange
        SimpleBody left = new SimpleBody();
        SimpleBody right = new SimpleBody();
        left.setGeometry(new Sphere(1));
        right.setGeometry(new Sphere(1));
        right.setPosition(new Vector3Dd(10,0,0));
        CsgBodyOperand a = new CsgBodyOperand(left);
        CsgBodyOperand b = new CsgBodyOperand(right);
        CsgTree child = new CsgTree(CsgOperation.UNION);
        final boolean aAdded = child.addOperand(a);
        final boolean bAdded = child.addOperand(b);
        CsgPlacedExpression placed = new CsgPlacedExpression(child);
        final Matrix4x4d forward=new Matrix4x4d().translation(3,0,0).multiply(new Matrix4x4d().scale(2,1,1));
        final Matrix4x4d inverse=new Matrix4x4d().scale(0.5,1,1).multiply(new Matrix4x4d().translation(-3,0,0));
        final AffinePlacementStatus placementStatus = placed.setAffinePlacement(forward,inverse);
        CsgTree root = new CsgTree(CsgOperation.UNION);
        final boolean placedAdded = root.addOperand(placed);
        CsgPointProof proof = new CsgPointProof();

        // Action
        final GeometryContainment containment =
            CsgPointClassification.classifyWithProof(root,new Vector3Dd(13,0,0),0.1,proof);

        // Assert
        expectTrue(aAdded);
        expectTrue(bAdded);
        expectEq(AffinePlacementStatus.Valid, placementStatus);
        expectTrue(placedAdded);
        expectEq(GeometryContainment.Outside, containment);
        expectEq(2, proof.getCount());
        expectEq(placed, proof.getEvidence(0).getPath().getOperand(0));
        expectEq(a, proof.getEvidence(0).getPath().getOperand(1));
        expectEq(placed, proof.getEvidence(1).getPath().getOperand(0));
        expectEq(b, proof.getEvidence(1).getPath().getOperand(1));
        expectNear(5, proof.getEvidence(0).getPoint().x(), 1e-12);
        expectGt(proof.getEvidence(0).getTolerance(), 0.05);
    }

    @Test
    void EquivalentUnsupportedLeafUsesCertifiedSiblingInEitherOrder()
    {
        // 1. Arrange
        SimpleBody sphere = new SimpleBody();
        UncertifiedTestBody quadric = new UncertifiedTestBody();
        sphere.setGeometry(new Sphere(1));
        quadric.setGeometry(new QuadricSurface(new Vector3Dd(1,1,1),new Vector3Dd(),new Vector3Dd(),-1));
        CsgBodyOperand a = new CsgBodyOperand(sphere);
        CsgBodyOperand b = new CsgBodyOperand(quadric);
        CsgTree first = new CsgTree(CsgOperation.UNION);
        CsgTree second = new CsgTree(CsgOperation.UNION);
        CsgTree difference = new CsgTree(CsgOperation.DIFFERENCE);
        CsgPointAttribution owners = new CsgPointAttribution();
        CsgPointProof proof = new CsgPointProof();

        // Action
        boolean isSameSolid = a.isSameSolid(b);
        GeometryContainment firstContainment = b.classifyPointCertified(new Vector3Dd(1,0,0),0.01);
        boolean firstAAdded = first.addOperand(a);
        boolean firstBAdded = first.addOperand(b);
        boolean secondBAdded = second.addOperand(b);
        boolean secondAAdded = second.addOperand(a);
        boolean differenceBAdded = difference.addOperand(b);
        boolean differenceAAdded = difference.addOperand(a);
        GeometryContainment secondContainment =
            CsgPointClassification.classifyWithAttribution(first,new Vector3Dd(1,0,0),0.01,owners);

        // Assert
        expectTrue(isSameSolid);
        expectEq(GeometryContainment.Unsupported, firstContainment);
        expectTrue(firstAAdded);
        expectTrue(firstBAdded);
        expectTrue(secondBAdded);
        expectTrue(secondAAdded);
        expectTrue(differenceBAdded);
        expectTrue(differenceAAdded);
        expectEq(GeometryContainment.Boundary, secondContainment);
        expectEq(2, owners.getCount());
        expectEq(a, owners.getOwner(0).getOperand(0));
        expectEq(b, owners.getOwner(1).getOperand(0));

        // Action
        GeometryContainment thirdContainment =
            CsgPointClassification.classifyWithAttribution(second,new Vector3Dd(1,0,0),0.01,owners);

        // Assert
        expectEq(GeometryContainment.Boundary, thirdContainment);
        expectEq(2, owners.getCount());
        expectEq(b, owners.getOwner(0).getOperand(0));
        expectEq(a, owners.getOwner(1).getOperand(0));

        // Action
        GeometryContainment fourthContainment =
            CsgPointClassification.classifyWithProof(second,new Vector3Dd(1,0,0),0.01,proof);

        // Assert
        boolean found=false;
        expectEq(GeometryContainment.Boundary, fourthContainment);
        for (long i=0;i<proof.getCount();++i) if (proof.getEvidence(i).isEquivalence()) {
            found=true;
            expectEq(a, proof.getEvidence(i).getPath().getOperand(0));
            expectEq(b, proof.getEvidence(i).getEquivalentPath().getOperand(0));
        }
        expectTrue(found);

        // Action
        GeometryContainment fifthContainment =
            CsgPointClassification.classify(difference,new Vector3Dd(1,0,0),0.01);

        // Assert
        expectEq(GeometryContainment.Outside, fifthContainment);
    }

    @Test
    void DoesNotTransferAcrossDistinctOrUncertainShapes()
    {
        // 1. Arrange
        SimpleBody sphere = new SimpleBody();
        UncertifiedTestBody quadric = new UncertifiedTestBody();
        UncertifiedTestBody opposite = new UncertifiedTestBody();
        sphere.setGeometry(new Sphere(1));
        quadric.setGeometry(new QuadricSurface(new Vector3Dd(1,1,1),new Vector3Dd(),new Vector3Dd(),-1.000001));
        opposite.setGeometry(new QuadricSurface(new Vector3Dd(-1,-1,-1),new Vector3Dd(),new Vector3Dd(),1));
        CsgBodyOperand a = new CsgBodyOperand(sphere);
        CsgBodyOperand b = new CsgBodyOperand(quadric);
        CsgBodyOperand c = new CsgBodyOperand(opposite);
        CsgTree first = new CsgTree(CsgOperation.UNION);
        CsgTree second = new CsgTree(CsgOperation.INTERSECTION);
        boolean firstAAdded = first.addOperand(a);
        boolean bAdded = first.addOperand(b);
        boolean secondAAdded = second.addOperand(a);
        boolean cAdded = second.addOperand(c);
        CsgTree equal = new CsgTree(CsgOperation.UNION);
        UncertifiedTestBody same = new UncertifiedTestBody();

        // Action
        GeometryContainment firstContainment =
            CsgPointClassification.classify(first,new Vector3Dd(1,0,0),0.01);
        GeometryContainment secondContainment =
            CsgPointClassification.classify(second,new Vector3Dd(1,0,0),0.01);

        // Assert
        expectTrue(firstAAdded);
        expectTrue(bAdded);
        expectTrue(secondAAdded);
        expectTrue(cAdded);
        expectEq(GeometryContainment.Unsupported, firstContainment);
        expectEq(GeometryContainment.Unsupported, secondContainment);

        // Action
        same.setGeometry(new QuadricSurface(new Vector3Dd(1,1,1),new Vector3Dd(),new Vector3Dd(),-1));
        CsgBodyOperand sameOperand = new CsgBodyOperand(same);
        boolean equalAAdded = equal.addOperand(a);
        boolean sameOperandAdded = equal.addOperand(sameOperand);
        GeometryContainment equalContainment =
            CsgPointClassification.classify(equal,new Vector3Dd(1,0,0),0);

        // Assert
        expectTrue(equalAAdded);
        expectTrue(sameOperandAdded);
        expectEq(GeometryContainment.Indeterminate, equalContainment);
    }

    @Test
    void EquivalentLeafRelationKeepsNestedPlacementAndDifferenceParity()
    {
        // 1. Arrange
        SimpleBody outer = new SimpleBody();
        SimpleBody sphere = new SimpleBody();
        UncertifiedTestBody quadric = new UncertifiedTestBody();
        outer.setGeometry(new Sphere(2));
        sphere.setGeometry(new Sphere(1));
        quadric.setGeometry(new QuadricSurface(new Vector3Dd(1,1,1),new Vector3Dd(),new Vector3Dd(),-1));
        CsgBodyOperand a = new CsgBodyOperand(outer);
        CsgBodyOperand b = new CsgBodyOperand(sphere);
        CsgBodyOperand c = new CsgBodyOperand(quadric);
        CsgTree child = new CsgTree(CsgOperation.DIFFERENCE);
        final boolean aAdded = child.addOperand(a);
        final boolean bAdded = child.addOperand(b);
        final boolean cAdded = child.addOperand(c);
        CsgPlacedExpression placed = new CsgPlacedExpression(child);
        final AffinePlacementStatus placementStatus = placed.setAffinePlacement(
            new Matrix4x4d().translation(3,0,0).multiply(new Matrix4x4d().scale(2,1,1)),
            new Matrix4x4d().scale(0.5,1,1).multiply(new Matrix4x4d().translation(-3,0,0)));
        CsgTree root = new CsgTree(CsgOperation.UNION);
        final boolean placedAdded = root.addOperand(placed);
        CsgPointProof proof = new CsgPointProof();
        boolean found=false;

        // Action
        final GeometryContainment proofContainment =
            CsgPointClassification.classifyWithProof(root,new Vector3Dd(5,0,0),0.1,proof);

        // Assert
        expectTrue(aAdded);
        expectTrue(bAdded);
        expectTrue(cAdded);
        expectEq(AffinePlacementStatus.Valid, placementStatus);
        expectTrue(placedAdded);
        expectEq(GeometryContainment.Boundary, proofContainment);
        for (long i=0;i<proof.getCount();++i) if (proof.getEvidence(i).isEquivalence()) {
            found=true;
            final CsgPointWitness source =proof.getEvidence(i).getPath();
            final CsgPointWitness recipient =proof.getEvidence(i).getEquivalentPath();
            expectEq(2, source.getLength()); expectEq(2, recipient.getLength());
            expectEq(placed, source.getOperand(0)); expectEq(b, source.getOperand(1));
            expectEq(placed, recipient.getOperand(0)); expectEq(c, recipient.getOperand(1));
            expectTrue(source.isReversed()); expectTrue(recipient.isReversed());
        }
        expectTrue(found);

        // Action
        CsgPointAttribution owners = new CsgPointAttribution();
        final GeometryContainment ownersContainment =
            CsgPointClassification.classifyWithAttribution(root,new Vector3Dd(5,0,0),0.1,owners);

        // Assert
        expectEq(GeometryContainment.Boundary, ownersContainment);
        expectEq(2, owners.getCount());
        expectTrue(owners.getOwner(0).isReversed());
        expectTrue(owners.getOwner(1).isReversed());
    }

    @Test
    void EquivalentCompositeCanReuseProofWithoutInventingOwners()
    {
        // 1. Arrange
        SimpleBody sphere = new SimpleBody();
        UncertifiedTestBody quadric = new UncertifiedTestBody();
        sphere.setGeometry(new Sphere(1));
        quadric.setGeometry(new QuadricSurface(new Vector3Dd(1,1,1),new Vector3Dd(),new Vector3Dd(),-1));
        CsgBodyOperand a = new CsgBodyOperand(sphere);
        CsgBodyOperand b = new CsgBodyOperand(quadric);
        CsgTree known = new CsgTree(CsgOperation.UNION);
        CsgTree unknown = new CsgTree(CsgOperation.UNION);
        CsgTree root = new CsgTree(CsgOperation.UNION);
        final boolean aAdded = known.addOperand(a);
        final boolean bAdded = unknown.addOperand(b);
        final boolean unknownAdded = root.addOperand(unknown);
        final boolean knownAdded = root.addOperand(known);
        CsgPointProof proof = new CsgPointProof();
        boolean relation=false;
        CsgPointAttribution owners = new CsgPointAttribution();
        CsgPointWitness witness = new CsgPointWitness();

        // Action
        final boolean isSameSolid = known.isSameSolid(unknown);
        final GeometryContainment proofContainment =
            CsgPointClassification.classifyWithProof(root,new Vector3Dd(1,0,0),0.01,proof);
        for (long i=0;i<proof.getCount();++i) if (proof.getEvidence(i).isEquivalence()) {
            final CsgPointEvidence fact=proof.getEvidence(i);
            if (fact.getPath().getOperand(0)==known && fact.getEquivalentPath().getOperand(0)==unknown) relation=true;
        }
        final GeometryContainment ownersContainment =
            CsgPointClassification.classifyWithAttribution(root,new Vector3Dd(1,0,0),0.01,owners);
        final GeometryContainment witnessContainment =
            CsgPointClassification.classifyWithWitness(root,new Vector3Dd(1,0,0),0.01,witness);

        // Assert
        expectTrue(aAdded);
        expectTrue(bAdded);
        expectTrue(unknownAdded);
        expectTrue(knownAdded);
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
    }
}
