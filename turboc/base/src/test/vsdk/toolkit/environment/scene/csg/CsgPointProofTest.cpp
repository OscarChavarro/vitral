#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/element/GeometryContainment.h"
#include "vsdk/toolkit/environment/geometry/volume/QuadricSurface.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/environment/scene/AffinePlacementStatus.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/scene/csg/CsgBodyOperand.h"
#include "vsdk/toolkit/environment/scene/csg/CsgOperation.h"
#include "vsdk/toolkit/environment/scene/csg/CsgPlacedExpression.h"
#include "vsdk/toolkit/environment/scene/csg/CsgPointAttribution.h"
#include "vsdk/toolkit/environment/scene/csg/CsgPointClassification.h"
#include "vsdk/toolkit/environment/scene/csg/CsgPointEvidence.h"
#include "vsdk/toolkit/environment/scene/csg/CsgPointProof.h"
#include "vsdk/toolkit/environment/scene/csg/CsgPointWitness.h"
#include "vsdk/toolkit/environment/scene/csg/CsgTestOperand.h"
#include "vsdk/toolkit/environment/scene/csg/CsgTree.h"
#include "vsdk/toolkit/environment/scene/csg/UncertifiedTestBody.h"

TEST(CsgPointProofTest, RecordsConjunctiveLeafFactsAndBoundaryOrientation) {
    // 1. Arrange
    SimpleBody outer, inner, distant;
    outer.setGeometry(new Sphere(2));
    inner.setGeometry(new Sphere(1));
    distant.setGeometry(new Sphere(1));
    distant.setPosition(Vector3Dd(10,0,0));
    CsgBodyOperand a(outer), b(inner), c(distant);
    CsgTree united(CsgOperation::UNION), intersection(CsgOperation::INTERSECTION), difference(CsgOperation::DIFFERENCE);
    ASSERT_TRUE(united.addOperand(a));
    ASSERT_TRUE(united.addOperand(c));
    ASSERT_TRUE(intersection.addOperand(a));
    ASSERT_TRUE(intersection.addOperand(b));
    ASSERT_TRUE(difference.addOperand(a));
    ASSERT_TRUE(difference.addOperand(b));
    CsgPointProof proof;

    // Action
    const GeometryContainment::Value unitedStatus = CsgPointClassification::classifyWithProof(united,Vector3Dd(5,0,0),0.1,proof);

    // Assert
    EXPECT_EQ(GeometryContainment::Outside,unitedStatus);
    ASSERT_TRUE(proof.isAvailable());
    ASSERT_EQ(2,proof.getCount());
    EXPECT_EQ(GeometryContainment::Outside,proof.getEvidence(0)->getClassification());
    EXPECT_EQ(GeometryContainment::Outside,proof.getEvidence(1)->getClassification());
    EXPECT_EQ(&a,proof.getEvidence(0)->getPath().getOperand(0));
    EXPECT_EQ(&c,proof.getEvidence(1)->getPath().getOperand(0));
    EXPECT_DOUBLE_EQ(5,proof.getEvidence(0)->getPoint().x());
    EXPECT_DOUBLE_EQ(0.1,proof.getEvidence(0)->getTolerance());

    // Action
    const GeometryContainment::Value intersectionStatus = CsgPointClassification::classifyWithProof(intersection,Vector3Dd(),0.1,proof);

    // Assert
    EXPECT_EQ(GeometryContainment::Inside,intersectionStatus);
    ASSERT_EQ(2,proof.getCount());
    EXPECT_EQ(GeometryContainment::Inside,proof.getEvidence(0)->getClassification());
    EXPECT_EQ(GeometryContainment::Inside,proof.getEvidence(1)->getClassification());

    // Action
    const GeometryContainment::Value differenceStatus = CsgPointClassification::classifyWithProof(difference,Vector3Dd(1,0,0),0.01,proof);

    // Assert
    EXPECT_EQ(GeometryContainment::Boundary,differenceStatus);
    ASSERT_EQ(2,proof.getCount());
    EXPECT_EQ(GeometryContainment::Boundary,proof.getEvidence(1)->getClassification());
    EXPECT_TRUE(proof.getEvidence(1)->getPath().isReversed());
    EXPECT_EQ(NULL,proof.getEvidence(2));

    // Action
    const GeometryContainment::Value negativeToleranceStatus = CsgPointClassification::classifyWithProof(difference,Vector3Dd(),-1,proof);

    // Assert
    EXPECT_EQ(GeometryContainment::InvalidInput,negativeToleranceStatus);
    EXPECT_FALSE(proof.isAvailable());
}

TEST(CsgPointProofTest, SimplifiesEqualSpheresButNotMerelyNearbySurfaces) {
    // 1. Arrange
    SimpleBody solid, equalButDistinct, almostEqual;
    solid.setGeometry(new Sphere(1));
    equalButDistinct.setGeometry(new Sphere(1));
    almostEqual.setGeometry(new Sphere(1));
    almostEqual.setPosition(Vector3Dd(0.0001,0,0));
    CsgBodyOperand a(solid), alias(solid), other(equalButDistinct), nearOther(almostEqual);
    CsgTree united(CsgOperation::UNION), intersection(CsgOperation::INTERSECTION), difference(CsgOperation::DIFFERENCE), unknown(CsgOperation::DIFFERENCE);
    ASSERT_TRUE(united.addOperand(a));
    ASSERT_TRUE(united.addOperand(alias));
    ASSERT_TRUE(intersection.addOperand(a));
    ASSERT_TRUE(intersection.addOperand(alias));
    ASSERT_TRUE(difference.addOperand(a));
    ASSERT_TRUE(difference.addOperand(alias));
    ASSERT_TRUE(unknown.addOperand(a));
    ASSERT_TRUE(unknown.addOperand(nearOther));
    CsgPointProof proof;
    CsgTree equalGeometry(CsgOperation::DIFFERENCE);
    ASSERT_TRUE(equalGeometry.addOperand(a));
    ASSERT_TRUE(equalGeometry.addOperand(other));
    CsgTestOperand uncertain(GeometryContainment::Indeterminate);
    CsgTree selfWithUnknown(CsgOperation::DIFFERENCE);
    ASSERT_TRUE(selfWithUnknown.addOperand(a));
    ASSERT_TRUE(selfWithUnknown.addOperand(alias));
    ASSERT_TRUE(selfWithUnknown.addOperand(uncertain));

    // Action
    const GeometryContainment::Value unitedStatus = CsgPointClassification::classifyWithProof(united,Vector3Dd(1,0,0),0.01,proof);
    const GeometryContainment::Value intersectionStatus = CsgPointClassification::classify(intersection,Vector3Dd(1,0,0),0.01);

    // Assert
    EXPECT_EQ(GeometryContainment::Boundary,unitedStatus);
    ASSERT_EQ(2,proof.getCount());
    EXPECT_EQ(GeometryContainment::Boundary,intersectionStatus);

    // Action
    const GeometryContainment::Value differenceStatus = CsgPointClassification::classifyWithProof(difference,Vector3Dd(1,0,0),0.01,proof);

    // Assert
    EXPECT_EQ(GeometryContainment::Outside,differenceStatus);
    ASSERT_EQ(2,proof.getCount());
    EXPECT_TRUE(proof.getEvidence(1)->getPath().isReversed());

    // Action
    const GeometryContainment::Value equalGeometryStatus = CsgPointClassification::classifyWithProof(equalGeometry,Vector3Dd(1,0,0),0.01,proof);

    // Assert
    EXPECT_EQ(GeometryContainment::Outside,equalGeometryStatus);
    ASSERT_EQ(2,proof.getCount());

    // Action
    const GeometryContainment::Value nearlyEqualStatus = CsgPointClassification::classifyWithProof(unknown,Vector3Dd(1,0,0),0.01,proof);

    // Assert
    EXPECT_EQ(GeometryContainment::Indeterminate,nearlyEqualStatus);
    EXPECT_FALSE(proof.isAvailable());

    // Action
    const GeometryContainment::Value selfWithUnknownStatus = CsgPointClassification::classifyWithProof(selfWithUnknown,Vector3Dd(1,0,0),0.01,proof);

    // Assert
    EXPECT_EQ(GeometryContainment::Outside,selfWithUnknownStatus);
    ASSERT_EQ(2,proof.getCount());
}

TEST(CsgPointProofTest, CarriesAllLeafFactsThroughPlacedNestedExpression) {
    // 1. Arrange
    SimpleBody left, right;
    left.setGeometry(new Sphere(1));
    right.setGeometry(new Sphere(1));
    right.setPosition(Vector3Dd(10,0,0));
    CsgBodyOperand a(left), b(right);
    CsgTree child(CsgOperation::UNION);
    ASSERT_TRUE(child.addOperand(a));
    ASSERT_TRUE(child.addOperand(b));
    CsgPlacedExpression placed(child);
    const Matrix4x4d forward=Matrix4x4d().translation(3,0,0).multiply(Matrix4x4d().scale(2,1,1));
    const Matrix4x4d inverse=Matrix4x4d().scale(0.5,1,1).multiply(Matrix4x4d().translation(-3,0,0));
    ASSERT_EQ(AffinePlacementStatus::Valid,placed.setAffinePlacement(forward,inverse));
    CsgTree root(CsgOperation::UNION);
    ASSERT_TRUE(root.addOperand(placed));
    CsgPointProof proof;

    // Action
    const GeometryContainment::Value status = CsgPointClassification::classifyWithProof(root,Vector3Dd(13,0,0),0.1,proof);

    // Assert
    EXPECT_EQ(GeometryContainment::Outside,status);
    ASSERT_EQ(2,proof.getCount());
    EXPECT_EQ(&placed,proof.getEvidence(0)->getPath().getOperand(0));
    EXPECT_EQ(&a,proof.getEvidence(0)->getPath().getOperand(1));
    EXPECT_EQ(&placed,proof.getEvidence(1)->getPath().getOperand(0));
    EXPECT_EQ(&b,proof.getEvidence(1)->getPath().getOperand(1));
    EXPECT_NEAR(5,proof.getEvidence(0)->getPoint().x(),1e-12);
    EXPECT_GT(proof.getEvidence(0)->getTolerance(),0.05);
}

TEST(CsgPointProofTest, EquivalentUnsupportedLeafUsesCertifiedSiblingInEitherOrder) {
    // 1. Arrange
    SimpleBody sphere;
    UncertifiedTestBody quadric;
    sphere.setGeometry(new Sphere(1));
    quadric.setGeometry(new QuadricSurface(Vector3Dd(1,1,1),Vector3Dd(),Vector3Dd(),-1));
    CsgBodyOperand a(sphere),b(quadric);
    ASSERT_TRUE(a.isSameSolid(b));
    ASSERT_EQ(GeometryContainment::Unsupported,b.classifyPointCertified(Vector3Dd(1,0,0),0.01));
    CsgTree first(CsgOperation::UNION), second(CsgOperation::UNION), difference(CsgOperation::DIFFERENCE);
    ASSERT_TRUE(first.addOperand(a));
    ASSERT_TRUE(first.addOperand(b));
    ASSERT_TRUE(second.addOperand(b));
    ASSERT_TRUE(second.addOperand(a));
    ASSERT_TRUE(difference.addOperand(b));
    ASSERT_TRUE(difference.addOperand(a));
    CsgPointAttribution owners;
    CsgPointProof proof;

    // Action
    const GeometryContainment::Value firstStatus = CsgPointClassification::classifyWithAttribution(first,Vector3Dd(1,0,0),0.01,owners);

    // Assert
    EXPECT_EQ(GeometryContainment::Boundary,firstStatus);
    ASSERT_EQ(2,owners.getCount());
    EXPECT_EQ(&a,owners.getOwner(0)->getOperand(0));
    EXPECT_EQ(&b,owners.getOwner(1)->getOperand(0));

    // Action
    const GeometryContainment::Value secondStatus = CsgPointClassification::classifyWithAttribution(second,Vector3Dd(1,0,0),0.01,owners);

    // Assert
    EXPECT_EQ(GeometryContainment::Boundary,secondStatus);
    ASSERT_EQ(2,owners.getCount());
    EXPECT_EQ(&b,owners.getOwner(0)->getOperand(0));
    EXPECT_EQ(&a,owners.getOwner(1)->getOperand(0));

    // Action
    const GeometryContainment::Value proofStatus = CsgPointClassification::classifyWithProof(second,Vector3Dd(1,0,0),0.01,proof);
    const GeometryContainment::Value differenceStatus = CsgPointClassification::classify(difference,Vector3Dd(1,0,0),0.01);

    // Assert
    EXPECT_EQ(GeometryContainment::Boundary,proofStatus);
    BOOLEAN found=FALSE;
    for (long i=0;i<proof.getCount();++i) if (proof.getEvidence(i)->isEquivalence()) {
        found=TRUE;
        EXPECT_EQ(&a,proof.getEvidence(i)->getPath().getOperand(0));
        EXPECT_EQ(&b,proof.getEvidence(i)->getEquivalentPath().getOperand(0));
    }
    EXPECT_TRUE(found);
    EXPECT_EQ(GeometryContainment::Outside,differenceStatus);
}

TEST(CsgPointProofTest, DoesNotTransferAcrossDistinctOrUncertainShapes) {
    // 1. Arrange
    SimpleBody sphere;
    UncertifiedTestBody quadric, opposite;
    sphere.setGeometry(new Sphere(1));
    quadric.setGeometry(new QuadricSurface(Vector3Dd(1,1,1),Vector3Dd(),Vector3Dd(),-1.000001));
    opposite.setGeometry(new QuadricSurface(Vector3Dd(-1,-1,-1),Vector3Dd(),Vector3Dd(),1));
    CsgBodyOperand a(sphere),b(quadric),c(opposite);
    CsgTree first(CsgOperation::UNION), second(CsgOperation::INTERSECTION);
    ASSERT_TRUE(first.addOperand(a));
    ASSERT_TRUE(first.addOperand(b));
    ASSERT_TRUE(second.addOperand(a));
    ASSERT_TRUE(second.addOperand(c));
    CsgTree equal(CsgOperation::UNION);
    UncertifiedTestBody same;
    same.setGeometry(new QuadricSurface(Vector3Dd(1,1,1),Vector3Dd(),Vector3Dd(),-1));
    CsgBodyOperand sameOperand(same);
    ASSERT_TRUE(equal.addOperand(a));
    ASSERT_TRUE(equal.addOperand(sameOperand));

    // Action
    const GeometryContainment::Value distinctStatus = CsgPointClassification::classify(first,Vector3Dd(1,0,0),0.01);
    const GeometryContainment::Value oppositeStatus = CsgPointClassification::classify(second,Vector3Dd(1,0,0),0.01);
    const GeometryContainment::Value withoutToleranceStatus = CsgPointClassification::classify(equal,Vector3Dd(1,0,0),0);

    // Assert
    EXPECT_EQ(GeometryContainment::Unsupported,distinctStatus);
    EXPECT_EQ(GeometryContainment::Unsupported,oppositeStatus);
    EXPECT_EQ(GeometryContainment::Indeterminate,withoutToleranceStatus);
}

TEST(CsgPointProofTest, EquivalentLeafRelationKeepsNestedPlacementAndDifferenceParity) {
    // 1. Arrange
    SimpleBody outer, sphere;
    UncertifiedTestBody quadric;
    outer.setGeometry(new Sphere(2));
    sphere.setGeometry(new Sphere(1));
    quadric.setGeometry(new QuadricSurface(Vector3Dd(1,1,1),Vector3Dd(),Vector3Dd(),-1));
    CsgBodyOperand a(outer),b(sphere),c(quadric);
    CsgTree child(CsgOperation::DIFFERENCE);
    ASSERT_TRUE(child.addOperand(a));
    ASSERT_TRUE(child.addOperand(b));
    ASSERT_TRUE(child.addOperand(c));
    CsgPlacedExpression placed(child);
    ASSERT_EQ(AffinePlacementStatus::Valid,placed.setAffinePlacement(
        Matrix4x4d().translation(3,0,0).multiply(Matrix4x4d().scale(2,1,1)),
        Matrix4x4d().scale(0.5,1,1).multiply(Matrix4x4d().translation(-3,0,0))));
    CsgTree root(CsgOperation::UNION);
    ASSERT_TRUE(root.addOperand(placed));
    CsgPointProof proof;
    CsgPointAttribution owners;

    // Action
    const GeometryContainment::Value proofStatus = CsgPointClassification::classifyWithProof(root,Vector3Dd(5,0,0),0.1,proof);

    // Assert
    ASSERT_EQ(GeometryContainment::Boundary,proofStatus);
    BOOLEAN found=FALSE;
    for (long i=0;i<proof.getCount();++i) if (proof.getEvidence(i)->isEquivalence()) {
        found=TRUE;
        const CsgPointWitness& source=proof.getEvidence(i)->getPath();
        const CsgPointWitness& recipient=proof.getEvidence(i)->getEquivalentPath();
        ASSERT_EQ(2,source.getLength());
        ASSERT_EQ(2,recipient.getLength());
        EXPECT_EQ(&placed,source.getOperand(0));
        EXPECT_EQ(&b,source.getOperand(1));
        EXPECT_EQ(&placed,recipient.getOperand(0));
        EXPECT_EQ(&c,recipient.getOperand(1));
        EXPECT_TRUE(source.isReversed());
        EXPECT_TRUE(recipient.isReversed());
    }
    EXPECT_TRUE(found);

    // Action
    const GeometryContainment::Value attributionStatus = CsgPointClassification::classifyWithAttribution(root,Vector3Dd(5,0,0),0.1,owners);

    // Assert
    ASSERT_EQ(GeometryContainment::Boundary,attributionStatus);
    ASSERT_EQ(2,owners.getCount());
    EXPECT_TRUE(owners.getOwner(0)->isReversed());
    EXPECT_TRUE(owners.getOwner(1)->isReversed());
}

TEST(CsgPointProofTest, EquivalentCompositeCanReuseProofWithoutInventingOwners) {
    // 1. Arrange
    SimpleBody sphere;
    UncertifiedTestBody quadric;
    sphere.setGeometry(new Sphere(1));
    quadric.setGeometry(new QuadricSurface(Vector3Dd(1,1,1),Vector3Dd(),Vector3Dd(),-1));
    CsgBodyOperand a(sphere),b(quadric);
    CsgTree known(CsgOperation::UNION), unknown(CsgOperation::UNION), root(CsgOperation::UNION);
    ASSERT_TRUE(known.addOperand(a));
    ASSERT_TRUE(unknown.addOperand(b));
    ASSERT_TRUE(root.addOperand(unknown));
    ASSERT_TRUE(root.addOperand(known));
    ASSERT_TRUE(known.isSameSolid(unknown));
    CsgPointProof proof;
    CsgPointAttribution owners;
    CsgPointWitness witness;

    // Action
    const GeometryContainment::Value proofStatus = CsgPointClassification::classifyWithProof(root,Vector3Dd(1,0,0),0.01,proof);

    // Assert
    ASSERT_EQ(GeometryContainment::Boundary,proofStatus);
    ASSERT_TRUE(proof.isAvailable());
    BOOLEAN relation=FALSE;
    for (long i=0;i<proof.getCount();++i) if (proof.getEvidence(i)->isEquivalence()) {
        const CsgPointEvidence* fact=proof.getEvidence(i);
        if (fact->getPath().getOperand(0)==&known && fact->getEquivalentPath().getOperand(0)==&unknown) relation=TRUE;
    }
    EXPECT_TRUE(relation);

    // Action
    const GeometryContainment::Value attributionStatus = CsgPointClassification::classifyWithAttribution(root,Vector3Dd(1,0,0),0.01,owners);

    // Assert
    EXPECT_EQ(GeometryContainment::Boundary,attributionStatus);
    EXPECT_FALSE(owners.isComplete());

    // Action
    const GeometryContainment::Value witnessStatus = CsgPointClassification::classifyWithWitness(root,Vector3Dd(1,0,0),0.01,witness);

    // Assert
    EXPECT_EQ(GeometryContainment::Boundary,witnessStatus);
    ASSERT_EQ(2,witness.getLength());
    EXPECT_EQ(&known,witness.getOperand(0));
    EXPECT_EQ(&a,witness.getOperand(1));
}

VITRAL_TEST_MAIN()
