#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/element/GeometryContainment.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/scene/csg/CsgBodyOperand.h"
#include "vsdk/toolkit/environment/scene/csg/CsgOperation.h"
#include "vsdk/toolkit/environment/scene/csg/CsgPointClassification.h"
#include "vsdk/toolkit/environment/scene/csg/CsgTestOperand.h"
#include "vsdk/toolkit/environment/scene/csg/CsgTree.h"

TEST(CsgPointClassificationTest, PlacedSpheresAndNestedBooleanOperations) {
    // 1. Arrange
    SimpleBody a, b;
    a.setGeometry(new Sphere(2));
    b.setGeometry(new Sphere(1));
    b.setPosition(Vector3Dd(1,0,0));
    CsgBodyOperand aOperand(a), bOperand(b);
    CsgTree united(CsgOperation::UNION), intersected(CsgOperation::INTERSECTION), difference(CsgOperation::DIFFERENCE);
    ASSERT_TRUE(united.addOperand(aOperand));
    ASSERT_TRUE(united.addOperand(bOperand));
    ASSERT_TRUE(intersected.addOperand(aOperand));
    ASSERT_TRUE(intersected.addOperand(bOperand));
    ASSERT_TRUE(difference.addOperand(aOperand));
    ASSERT_TRUE(difference.addOperand(bOperand));
    CsgTree nested(CsgOperation::INTERSECTION);
    ASSERT_TRUE(nested.addOperand(united));
    ASSERT_TRUE(nested.addOperand(aOperand));
    CsgTree empty(CsgOperation::UNION);

    // Action
    const GeometryContainment::Value leftOfUnion = CsgPointClassification::classify(united,Vector3Dd(-1,0,0),0.1);
    const GeometryContainment::Value outsideUnion = CsgPointClassification::classify(united,Vector3Dd(4,0,0),0.1);
    const GeometryContainment::Value common = CsgPointClassification::classify(intersected,Vector3Dd(1,0,0),0.1);
    const GeometryContainment::Value leftOfIntersection = CsgPointClassification::classify(intersected,Vector3Dd(-1,0,0),0.1);
    const GeometryContainment::Value leftOfDifference = CsgPointClassification::classify(difference,Vector3Dd(-1,0,0),0.1);
    const GeometryContainment::Value removed = CsgPointClassification::classify(difference,Vector3Dd(1,0,0),0.1);
    const GeometryContainment::Value innerSurface = CsgPointClassification::classify(difference,Vector3Dd(0,0,0),0.1);
    const GeometryContainment::Value nestedInside = CsgPointClassification::classify(nested,Vector3Dd(-1,0,0),0.1);
    const GeometryContainment::Value negativeTolerance = CsgPointClassification::classify(nested,Vector3Dd(),-1);
    const GeometryContainment::Value emptyTree = CsgPointClassification::classify(empty,Vector3Dd(),0);

    // Assert
    EXPECT_EQ(GeometryContainment::Inside,leftOfUnion);
    EXPECT_EQ(GeometryContainment::Outside,outsideUnion);
    EXPECT_EQ(GeometryContainment::Inside,common);
    EXPECT_EQ(GeometryContainment::Outside,leftOfIntersection);
    EXPECT_EQ(GeometryContainment::Inside,leftOfDifference);
    EXPECT_EQ(GeometryContainment::Outside,removed);
    EXPECT_EQ(GeometryContainment::Boundary,innerSurface);
    EXPECT_EQ(GeometryContainment::Inside,nestedInside);
    EXPECT_EQ(GeometryContainment::InvalidInput,negativeTolerance);
    EXPECT_EQ(GeometryContainment::InvalidInput,emptyTree);
}

TEST(CsgPointClassificationTest, PreservesUncertaintyAndProvesMaskedResults) {
    // 1. Arrange
    CsgTestOperand inside(GeometryContainment::Inside), outside(GeometryContainment::Outside);
    CsgTestOperand boundary(GeometryContainment::Boundary), unknown(GeometryContainment::Indeterminate);
    CsgTestOperand unsupported(GeometryContainment::Unsupported), invalid(GeometryContainment::InvalidInput);
    CsgTree hiddenBoundary(CsgOperation::UNION), exposedBoundary(CsgOperation::UNION);
    ASSERT_TRUE(hiddenBoundary.addOperand(inside));
    ASSERT_TRUE(hiddenBoundary.addOperand(boundary));
    ASSERT_TRUE(exposedBoundary.addOperand(outside));
    ASSERT_TRUE(exposedBoundary.addOperand(boundary));
    CsgTree unknownUnion(CsgOperation::UNION), unknownIntersection(CsgOperation::INTERSECTION);
    ASSERT_TRUE(unknownUnion.addOperand(outside));
    ASSERT_TRUE(unknownUnion.addOperand(unknown));
    ASSERT_TRUE(unknownIntersection.addOperand(inside));
    ASSERT_TRUE(unknownIntersection.addOperand(unsupported));
    CsgTree decisive(CsgOperation::INTERSECTION), malformed(CsgOperation::UNION);
    ASSERT_TRUE(decisive.addOperand(outside));
    ASSERT_TRUE(decisive.addOperand(unknown));
    ASSERT_TRUE(malformed.addOperand(inside));
    ASSERT_TRUE(malformed.addOperand(invalid));

    // Action
    const GeometryContainment::Value hidden = CsgPointClassification::classify(hiddenBoundary,Vector3Dd(),0.1);
    const GeometryContainment::Value exposed = CsgPointClassification::classify(exposedBoundary,Vector3Dd(),0.1);
    const GeometryContainment::Value unknownResult = CsgPointClassification::classify(unknownUnion,Vector3Dd(),0.1);
    const GeometryContainment::Value unsupportedResult = CsgPointClassification::classify(unknownIntersection,Vector3Dd(),0.1);
    const GeometryContainment::Value decisiveResult = CsgPointClassification::classify(decisive,Vector3Dd(),0.1);
    const GeometryContainment::Value malformedResult = CsgPointClassification::classify(malformed,Vector3Dd(),0.1);

    // Assert
    EXPECT_EQ(GeometryContainment::Inside,hidden);
    EXPECT_EQ(GeometryContainment::Boundary,exposed);
    EXPECT_EQ(GeometryContainment::Indeterminate,unknownResult);
    EXPECT_EQ(GeometryContainment::Unsupported,unsupportedResult);
    EXPECT_EQ(GeometryContainment::Outside,decisiveResult);
    EXPECT_EQ(GeometryContainment::InvalidInput,malformedResult);
}

VITRAL_TEST_MAIN()
