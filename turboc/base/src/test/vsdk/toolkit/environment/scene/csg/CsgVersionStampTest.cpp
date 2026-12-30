#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/element/GeometryContainment.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossingQuery.h"
#include "vsdk/toolkit/environment/geometry/element/RaySolidQueryStatus.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/environment/scene/AffinePlacementStatus.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/scene/csg/CsgBodyOperand.h"
#include "vsdk/toolkit/environment/scene/csg/CsgCrossingMembershipFilter.h"
#include "vsdk/toolkit/environment/scene/csg/CsgOperation.h"
#include "vsdk/toolkit/environment/scene/csg/CsgPlacedExpression.h"
#include "vsdk/toolkit/environment/scene/csg/CsgPointClassification.h"
#include "vsdk/toolkit/environment/scene/csg/CsgPointProof.h"
#include "vsdk/toolkit/environment/scene/csg/CsgRayClassification.h"
#include "vsdk/toolkit/environment/scene/csg/CsgRaySurfaceEvents.h"
#include "vsdk/toolkit/environment/scene/csg/CsgRothRayClassifier.h"
#include "vsdk/toolkit/environment/scene/csg/CsgTestOperand.h"
#include "vsdk/toolkit/environment/scene/csg/CsgTree.h"
#include "vsdk/toolkit/environment/scene/csg/CsgVersionStamp.h"

static const Ray alongX = Ray::fromAffine(Vector3Dd(-3,0,0),Vector3Dd(1,0,0));

TEST(CsgVersionStampTest, ResultsDetectEditsOfBorrowedOperands) {
    // 1. Arrange
    SimpleBody left, right;
    left.setGeometry(new Sphere(1));
    right.setGeometry(new Sphere(1));
    right.setPosition(Vector3Dd(1.5,0,0));
    CsgBodyOperand a(left), b(right);
    CsgTree inner(CsgOperation::UNION);
    ASSERT_TRUE(inner.addOperand(a));
    ASSERT_TRUE(inner.addOperand(b));
    CsgPlacedExpression placed(inner);
    CsgTree root(CsgOperation::UNION);
    ASSERT_TRUE(root.addOperand(placed));
    CsgRayClassification result;
    SimpleBody extra;
    extra.setGeometry(new Sphere(0.5));
    CsgBodyOperand c(extra);
    CsgPointProof proof;
    CsgRaySurfaceEvents events;

    // Action
    const RaySolidQueryStatus::Value classified = CsgRothRayClassifier::classify(root,alongX,RayCrossingQuery(0,20),result);

    // Assert
    ASSERT_EQ(RaySolidQueryStatus::Supported, classified);
    EXPECT_TRUE(result.getVersions().isComplete());
    EXPECT_TRUE(result.getVersions().isCurrent());

    // Action
    right.setPosition(Vector3Dd(1.4,0,0));

    // Assert
    EXPECT_FALSE(result.getVersions().isCurrent());

    // Action
    const RaySolidQueryStatus::Value reclassified = CsgRothRayClassifier::classify(root,alongX,RayCrossingQuery(0,20),result);

    // Assert
    ASSERT_EQ(RaySolidQueryStatus::Supported, reclassified);
    EXPECT_TRUE(result.getVersions().isCurrent());

    // Action
    const AffinePlacementStatus::Value placedStatus = placed.setAffinePlacement(
        Matrix4x4d().translation(1,0,0),Matrix4x4d().translation(-1,0,0));

    // Assert
    ASSERT_EQ(AffinePlacementStatus::Valid,placedStatus);
    EXPECT_FALSE(result.getVersions().isCurrent());

    // Action
    const RaySolidQueryStatus::Value classifiedAfterPlacement = CsgRothRayClassifier::classify(root,alongX,RayCrossingQuery(0,20),result);

    // Assert
    ASSERT_EQ(RaySolidQueryStatus::Supported, classifiedAfterPlacement);

    // Action
    const BOOLEAN added = inner.addOperand(c);

    // Assert
    ASSERT_TRUE(added);
    EXPECT_FALSE(result.getVersions().isCurrent());

    // Action
    const GeometryContainment::Value location = CsgPointClassification::classifyWithProof(root,Vector3Dd(1,0,0),0.01,proof);

    // Assert
    EXPECT_EQ(GeometryContainment::Inside, location);
    ASSERT_TRUE(proof.isAvailable());
    EXPECT_TRUE(proof.getVersions().isCurrent());

    // Action
    left.setPosition(Vector3Dd(0,0.1,0));

    // Assert
    EXPECT_FALSE(proof.getVersions().isCurrent());

    // Action
    const RaySolidQueryStatus::Value selected = CsgCrossingMembershipFilter::select(
        root,alongX,RayCrossingQuery(0,20),1e-9,events);

    // Assert
    ASSERT_EQ(RaySolidQueryStatus::Supported, selected);
    EXPECT_TRUE(events.getVersions().isCurrent());

    // Action
    extra.setPosition(Vector3Dd(0,0.2,0));

    // Assert
    EXPECT_FALSE(events.getVersions().isCurrent());
}

TEST(CsgVersionStampTest, UntrackedOperandsAreNeverCurrent) {
    // 1. Arrange
    SimpleBody left;
    left.setGeometry(new Sphere(1));
    CsgBodyOperand a(left);
    // A view that does not track its edits can never be proven current.
    CsgTestOperand untracked(GeometryContainment::Inside);
    CsgTree opaque(CsgOperation::UNION);
    ASSERT_TRUE(opaque.addOperand(a));
    ASSERT_TRUE(opaque.addOperand(untracked));
    CsgVersionStamp stamp;

    // Action
    const BOOLEAN captured = stamp.capture(opaque);

    // Assert
    ASSERT_TRUE(captured);
    EXPECT_TRUE(stamp.isCaptured());
    EXPECT_FALSE(stamp.isComplete());
    EXPECT_FALSE(stamp.isCurrent());
}

VITRAL_TEST_MAIN()
