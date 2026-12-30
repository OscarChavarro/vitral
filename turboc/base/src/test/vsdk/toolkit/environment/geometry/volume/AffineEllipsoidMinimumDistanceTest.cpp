#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/lang/Double.h"
#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/element/GeometryContainment.h"
#include "vsdk/toolkit/environment/geometry/element/GeometryDistanceStatus.h"
#include "vsdk/toolkit/environment/geometry/volume/AffineEllipsoidMinimumDistance.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/environment/scene/AffinePlacementStatus.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"

TEST(AffineEllipsoidMinimumDistanceTest, SceneProducesCertifiedTightDistances) {
    // 1. Arrange
    Sphere sphere(1);
    SimpleBody body;
    body.setGeometryReference(&sphere);
    body.setScale(Vector3Dd(3,2,1));
    const Vector3Dd points[]={Vector3Dd(3.2,0,0),Vector3Dd(),Vector3Dd(1,0,0),Vector3Dd(2.8,0,0)};
    const double expected[]={0.2,1,Math::sqrt(0.875),0.2};
    const GeometryContainment::Value sides[]={GeometryContainment::Outside,GeometryContainment::Inside,
        GeometryContainment::Inside,GeometryContainment::Inside};
    for (int i=0;i<4;++i) {
        GeometryContainment::Value side=GeometryContainment::Indeterminate;
        double lower=0,upper=0;

        // Action
        const GeometryDistanceStatus::Value status = body.encloseMinimumBoundaryDistance(points[i],1e-6,side,lower,upper);

        // Assert
        ASSERT_EQ(GeometryDistanceStatus::Valid, status);
        EXPECT_EQ(sides[i],side);
        EXPECT_LE(lower,expected[i]+1e-12);
        EXPECT_GE(upper,expected[i]-1e-12);
        EXPECT_LE(upper-lower,1e-6);
    }
    GeometryContainment::Value side=GeometryContainment::Boundary;
    double lower=17,upper=23;

    // Action
    const GeometryContainment::Value containment = body.classifyPointCertified(Vector3Dd(1,0,0),Math::sqrt(0.875)+1e-7);
    const GeometryDistanceStatus::Value withoutTolerance = body.encloseMinimumBoundaryDistance(Vector3Dd(3.2,0,0),0,side,lower,upper);
    const GeometryDistanceStatus::Value withTooSmallTolerance = body.encloseMinimumBoundaryDistance(Vector3Dd(3.2,0,0),1e-30,side,lower,upper);

    // Assert
    // The closest point to (1,0,0) is off axis; the radial direction alone
    // cannot produce a witness inside this narrow tolerance band.
    EXPECT_EQ(GeometryContainment::Boundary, containment);
    EXPECT_EQ(GeometryDistanceStatus::InvalidInput, withoutTolerance);
    EXPECT_EQ(GeometryDistanceStatus::Indeterminate, withTooSmallTolerance);
    EXPECT_EQ(GeometryContainment::Boundary,side);
    EXPECT_DOUBLE_EQ(17,lower);
    EXPECT_DOUBLE_EQ(23,upper);
}

TEST(AffineEllipsoidMinimumDistanceTest, ShearedSceneMatchesIndependentReferences) {
    // 1. Arrange
    Sphere sphere(1);
    SimpleBody body;
    body.setGeometryReference(&sphere);
    const Matrix4x4d forward=Matrix4x4d::identityMatrix().withVal(0,0,-2).withVal(0,1,0.5).withVal(1,2,-0.3);
    const Matrix4x4d inverse=Matrix4x4d::identityMatrix().withVal(0,0,-0.5).withVal(0,1,0.25)
        .withVal(0,2,0.075).withVal(1,2,0.3);
    ASSERT_EQ(AffinePlacementStatus::Valid,body.setAffinePlacement(forward,inverse));
    const double samples[][4]={{0.12,0.27,0.31,0.484219147169112},
        {0.65,0.1,-0.2,0.437976391530554},{1.1,0.2,0.3,0.228896833955284},
        {0.1,-1.2,0.5,0.341598824284725},{0.01,0.01,0.01,0.828855732290258},
        {0,0,0,0.84234037196832}};
    for (int i=0;i<6;++i) {
        const Vector3Dd local(samples[i][0],samples[i][1],samples[i][2]);
        GeometryContainment::Value side=GeometryContainment::Indeterminate;
        double lower=0,upper=0;

        // Action
        const GeometryDistanceStatus::Value status = body.encloseMinimumBoundaryDistance(
            forward.multiply(local),1e-5,side,lower,upper);

        // Assert
        ASSERT_EQ(GeometryDistanceStatus::Valid,status);
        EXPECT_LE(lower,samples[i][3]+1e-9);
        EXPECT_GE(upper,samples[i][3]-1e-9);
        EXPECT_LE(upper-lower,1e-5);
    }
}

TEST(AffineEllipsoidMinimumDistanceTest, CertifiedBoundsSurvivePlacementAndRadius) {
    // 1. Arrange
    Sphere sphere(2);
    SimpleBody body;
    body.setGeometryReference(&sphere);
    const Matrix4x4d rotation=Matrix4x4d::identityMatrix().withVal(0,0,0).withVal(0,1,-1)
        .withVal(1,0,1).withVal(1,1,0);
    const Matrix4x4d inverseRotation=Matrix4x4d::identityMatrix().withVal(0,0,0).withVal(0,1,1)
        .withVal(1,0,-1).withVal(1,1,0);
    const Matrix4x4d shape=Matrix4x4d::identityMatrix().withVal(0,0,-2).withVal(0,1,0.5).withVal(1,2,-0.3);
    const Matrix4x4d inverseShape=Matrix4x4d::identityMatrix().withVal(0,0,-0.5)
        .withVal(0,1,0.25).withVal(0,2,0.075).withVal(1,2,0.3);
    const double samples[][4]={{0.12,0.27,0.31,0.484219147169112},
        {0.1,-1.2,0.5,0.341598824284725},{0,0,0,0.84234037196832}};
    const double factors[]={0.01,1,100};
    for (int k=0;k<3;++k) {
        const double factor=factors[k];
        const Matrix4x4d forward=Matrix4x4d().translation(4,-3,2).multiply(rotation)
            .multiply(Matrix4x4d().scale(factor,factor,factor)).multiply(shape);
        const Matrix4x4d inverse=inverseShape.multiply(Matrix4x4d().scale(1/factor,1/factor,1/factor))
            .multiply(inverseRotation).multiply(Matrix4x4d().translation(-4,3,-2));
        ASSERT_EQ(AffinePlacementStatus::Valid,body.setAffinePlacement(forward,inverse));
        for (int i=0;i<3;++i) {
            const Vector3Dd local(samples[i][0]*2,samples[i][1]*2,samples[i][2]*2);
            GeometryContainment::Value side=GeometryContainment::Indeterminate;
            double lower=0,upper=0;

            // Action
            const GeometryDistanceStatus::Value status = body.encloseMinimumBoundaryDistance(
                forward.multiply(local),1e-5*factor,side,lower,upper);

            // Assert
            ASSERT_EQ(GeometryDistanceStatus::Valid,status);
            const double expected=2*factor*samples[i][3];
            EXPECT_LE(lower,expected+1e-9*factor);
            EXPECT_GE(upper,expected-1e-9*factor);
            EXPECT_LE(upper-lower,1e-5*factor);
        }
    }
}

TEST(AffineEllipsoidMinimumDistanceTest, FailureAndBoundaryDoNotInventResults) {
    // 1. Arrange
    Sphere sphere(1);
    SimpleBody body;
    body.setGeometryReference(&sphere);
    body.setScale(Vector3Dd(3,2,1));
    GeometryContainment::Value side=GeometryContainment::Inside;
    double lower=17,upper=23;

    // Action
    const GeometryDistanceStatus::Value nanTolerance = body.encloseMinimumBoundaryDistance(
        Vector3Dd(),Double::NaN,side,lower,upper);

    // Assert
    EXPECT_EQ(GeometryDistanceStatus::InvalidInput,nanTolerance);
    EXPECT_EQ(GeometryContainment::Inside,side);
    EXPECT_DOUBLE_EQ(17,lower);
    EXPECT_DOUBLE_EQ(23,upper);

    // Action
    const GeometryDistanceStatus::Value onTheBoundary = body.encloseMinimumBoundaryDistance(
        Vector3Dd(3,0,0),1e-8,side,lower,upper);

    // Assert
    ASSERT_EQ(GeometryDistanceStatus::Valid,onTheBoundary);
    EXPECT_LE(lower,0);
    EXPECT_GE(upper,0);
    EXPECT_LE(upper,1e-8);
    EXPECT_EQ(GeometryContainment::Indeterminate,side);

    // Action
    side=GeometryContainment::Boundary;
    lower=17;
    upper=23;
    const int oldMode=fegetround();
    const int changed=fesetround(FE_UPWARD);
    // C++ port note: skipped where the rounding mode cannot be changed
    if (changed!=0) GTEST_SKIP();
    const GeometryDistanceStatus::Value unsupported=body.encloseMinimumBoundaryDistance(
        Vector3Dd(3.2,0,0),1e-5,side,lower,upper);
    const int restored=fesetround(oldMode);

    // Assert
    EXPECT_EQ(0,changed);
    EXPECT_EQ(0,restored);
    EXPECT_EQ(GeometryDistanceStatus::Unsupported,unsupported);
    EXPECT_EQ(GeometryContainment::Boundary,side);
    EXPECT_DOUBLE_EQ(17,lower);
    EXPECT_DOUBLE_EQ(23,upper);

    // Action
    body.setScale(Vector3Dd(0,1,1));
    const GeometryDistanceStatus::Value singularPlacement = body.encloseMinimumBoundaryDistance(
        Vector3Dd(),1e-5,side,lower,upper);

    // Assert
    EXPECT_EQ(GeometryDistanceStatus::InvalidInput,singularPlacement);
    EXPECT_EQ(GeometryContainment::Boundary,side);
    EXPECT_DOUBLE_EQ(17,lower);
    EXPECT_DOUBLE_EQ(23,upper);
}

TEST(AffineEllipsoidMinimumDistanceTest, WrongInverseHintCannotFalsifyBounds) {
    // 1. Arrange
    GeometryContainment::Value side=GeometryContainment::Indeterminate;
    double lower=-1,upper=-1;

    // Action
    // The inverse hint is deliberately wrong. It may worsen the witness, but
    // the returned enclosure is calculated from the forward matrix itself.
    const GeometryDistanceStatus::Value status = AffineEllipsoidMinimumDistance::query(
        Vector3Dd(3,0,0),1,Matrix4x4d::identityMatrix(),Matrix4x4d().scale(-1,1,1),
        10,side,lower,upper);

    // Assert
    ASSERT_EQ(GeometryDistanceStatus::Valid,status);
    EXPECT_EQ(GeometryContainment::Outside,side);
    EXPECT_LE(lower,2);
    EXPECT_GE(upper,2);
    EXPECT_LE(upper-lower,10);

    // Action
    side=GeometryContainment::Boundary;
    lower=17;
    upper=23;
    const GeometryDistanceStatus::Value withSmallTolerance = AffineEllipsoidMinimumDistance::query(
        Vector3Dd(3,0,0),1,Matrix4x4d::identityMatrix(),Matrix4x4d().scale(-1,1,1),
        1e-6,side,lower,upper);

    // Assert
    EXPECT_EQ(GeometryDistanceStatus::Indeterminate,withSmallTolerance);
    EXPECT_EQ(GeometryContainment::Boundary,side);
    EXPECT_DOUBLE_EQ(17,lower);
    EXPECT_DOUBLE_EQ(23,upper);
}

VITRAL_TEST_MAIN()
