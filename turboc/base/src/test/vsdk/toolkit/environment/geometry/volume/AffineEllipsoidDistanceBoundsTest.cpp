#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/element/GeometryContainment.h"
#include "vsdk/toolkit/environment/geometry/element/GeometryDistanceStatus.h"
#include "vsdk/toolkit/environment/geometry/volume/AffineEllipsoidDistanceBounds.h"
#include "vsdk/toolkit/environment/geometry/volume/Box.h"
#include "vsdk/toolkit/environment/geometry/volume/Cone.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/environment/scene/AffinePlacementStatus.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"

TEST(AffineEllipsoidDistanceBoundsTest, AxisAndShearEncloseKnownDistances) {
    // 1. Arrange
    double lower=-1,upper=-1;
    GeometryContainment::Value side=GeometryContainment::Indeterminate;
    const Matrix4x4d identity=Matrix4x4d::identityMatrix();
    const Matrix4x4d shear=Matrix4x4d().translation(3,-2,1).multiply(
        Matrix4x4d::identityMatrix().withVal(0,0,2).withVal(0,1,0.5));
    const Vector3Dd seed(0.6,0.8,0),normal(0.3,0.65,0);
    const Vector3Dd point=shear.multiply(seed).add(normal.multiply(0.2/normal.length()));

    // Action
    const GeometryDistanceStatus::Value exteriorStatus = AffineEllipsoidDistanceBounds::query(
        Vector3Dd(3,0,0),1,identity,Vector3Dd(1,0,0),side,lower,upper);

    // Assert
    ASSERT_EQ(GeometryDistanceStatus::Valid,exteriorStatus);
    EXPECT_EQ(GeometryContainment::Outside,side);
    EXPECT_LE(lower,2);
    EXPECT_GE(upper,2);
    EXPECT_NEAR(2,lower,1e-12);
    EXPECT_NEAR(2,upper,1e-12);

    // Action
    const GeometryDistanceStatus::Value centerStatus = AffineEllipsoidDistanceBounds::query(
        Vector3Dd(),1,identity,Vector3Dd(0,1,0),side,lower,upper);

    // Assert
    ASSERT_EQ(GeometryDistanceStatus::Valid,centerStatus);
    EXPECT_EQ(GeometryContainment::Inside,side);
    EXPECT_GT(lower,0);
    EXPECT_LE(lower,1);
    EXPECT_GE(upper,1);
    EXPECT_NEAR(1,upper,1e-12);

    // Action
    const GeometryDistanceStatus::Value shearedStatus = AffineEllipsoidDistanceBounds::query(point,1,shear,seed,side,lower,upper);

    // Assert
    ASSERT_EQ(GeometryDistanceStatus::Valid, shearedStatus);
    EXPECT_EQ(GeometryContainment::Outside,side);
    EXPECT_LE(lower,0.2+1e-12);
    EXPECT_GE(upper,0.2-1e-12);
    EXPECT_NEAR(0.2,upper,1e-10);
}

TEST(AffineEllipsoidDistanceBoundsTest, InvalidUncertainAndRoundingModeKeepOutputs) {
    // 1. Arrange
    double lower=17,upper=23;
    GeometryContainment::Value side=GeometryContainment::Boundary;
    const Matrix4x4d ill=Matrix4x4d::identityMatrix().withVal(0,1,1).withVal(1,1,1e-18);

    // Action
    const GeometryDistanceStatus::Value singularStatus = AffineEllipsoidDistanceBounds::query(
        Vector3Dd(),1,Matrix4x4d().scale(0,1,1),Vector3Dd(1,0,0),side,lower,upper);
    const GeometryDistanceStatus::Value zeroSeedStatus = AffineEllipsoidDistanceBounds::query(
        Vector3Dd(),1,Matrix4x4d(),Vector3Dd(),side,lower,upper);

    // Assert
    EXPECT_EQ(GeometryDistanceStatus::InvalidInput,singularStatus);
    EXPECT_EQ(GeometryDistanceStatus::InvalidInput,zeroSeedStatus);
    EXPECT_DOUBLE_EQ(17,lower);
    EXPECT_DOUBLE_EQ(23,upper);
    EXPECT_EQ(GeometryContainment::Boundary,side);

    // Action
    const GeometryDistanceStatus::Value status=AffineEllipsoidDistanceBounds::query(
        Vector3Dd(2,0,0),1,ill,Vector3Dd(1,0,0),side,lower,upper);

    // Assert
    EXPECT_TRUE(status==GeometryDistanceStatus::Indeterminate || status==GeometryDistanceStatus::Valid);
    if (status==GeometryDistanceStatus::Indeterminate) { EXPECT_DOUBLE_EQ(17,lower); EXPECT_DOUBLE_EQ(23,upper); }
    if (status==GeometryDistanceStatus::Valid) {
        const double distance=2-Math::sqrt(2.0);
        EXPECT_LE(lower,distance+1e-12);
        EXPECT_GE(upper,distance-1e-12);
    }

    // 1. Arrange
    lower=17;
    upper=23;
    side=GeometryContainment::Boundary;
    Sphere sphere(1);
    SimpleBody body;
    body.setGeometryReference(&sphere);

    // Action
    const int oldMode=fegetround();
    const int changed=fesetround(FE_DOWNWARD);
    // C++ port note: skipped where the rounding mode cannot be changed
    if (changed!=0) GTEST_SKIP();
    const GeometryDistanceStatus::Value unsupported=AffineEllipsoidDistanceBounds::query(
        Vector3Dd(3,0,0),1,Matrix4x4d(),Vector3Dd(1,0,0),side,lower,upper);
    const GeometryContainment::Value unsupportedContainment=body.classifyPoint(Vector3Dd(3,0,0),0.1);
    const GeometryContainment::Value unsupportedIntrinsic=sphere.classifyPoint(Vector3Dd(3,0,0),0.1);
    const int restored=fesetround(oldMode);

    // Assert
    EXPECT_EQ(0,changed);
    EXPECT_EQ(0,restored);
    EXPECT_EQ(GeometryDistanceStatus::Unsupported,unsupported);
    EXPECT_EQ(GeometryContainment::Unsupported,unsupportedContainment);
    EXPECT_EQ(GeometryContainment::Unsupported,unsupportedIntrinsic);
    EXPECT_DOUBLE_EQ(17,lower);
    EXPECT_DOUBLE_EQ(23,upper);
    EXPECT_EQ(GeometryContainment::Boundary,side);
}

TEST(AffineEllipsoidDistanceBoundsTest, SceneExposesCertifiedEnclosuresAndContainment) {
    // 1. Arrange
    Sphere sphere(1);
    SimpleBody body;
    body.setGeometryReference(&sphere);
    body.setScale(Vector3Dd(3,2,1));
    GeometryContainment::Value side=GeometryContainment::Indeterminate;
    double lower=0,upper=0;
    Box box(1,1,1);
    Cone cone(1,1,1);

    // Action
    const GeometryDistanceStatus::Value enclosureStatus = body.encloseBoundaryDistance(
        Vector3Dd(3.2,0,0),Vector3Dd(1,0,0),side,lower,upper);

    // Assert
    ASSERT_EQ(GeometryDistanceStatus::Valid,enclosureStatus);
    EXPECT_EQ(GeometryContainment::Outside,side);
    EXPECT_LE(lower,0.2+1e-14);
    EXPECT_GE(upper,0.2-1e-14);

    // Action
    const GeometryContainment::Value center = body.classifyPointCertified(Vector3Dd(),0.1);
    const GeometryContainment::Value insideByTheWorldDistance = body.classifyPointCertified(Vector3Dd(2.8,0,0),0.14);
    const GeometryContainment::Value outside = body.classifyPointCertified(Vector3Dd(3.2,0,0),0.1);
    const GeometryContainment::Value nearTheSurface = body.classifyPointCertified(Vector3Dd(3.05,0,0),0.1);
    const GeometryContainment::Value atTheToleranceLimit = body.classifyPointCertified(Vector3Dd(3.1,0,0),0.1);
    const GeometryContainment::Value negativeTolerance = body.classifyPointCertified(Vector3Dd(),-1);

    // Assert
    EXPECT_EQ(GeometryContainment::Inside,center);
    // World distance is 0.2; the plain inverse-norm bound is below 0.14.
    EXPECT_EQ(GeometryContainment::Inside,insideByTheWorldDistance);
    EXPECT_EQ(GeometryContainment::Outside,outside);
    EXPECT_EQ(GeometryContainment::Boundary,nearTheSurface);
    EXPECT_EQ(GeometryContainment::Indeterminate,atTheToleranceLimit);
    EXPECT_EQ(GeometryContainment::InvalidInput,negativeTolerance);

    // Action
    body.setGeometryReference(&box);
    const GeometryContainment::Value insideTheBox = body.classifyPointCertified(Vector3Dd(),0.1);

    // Assert
    EXPECT_EQ(GeometryContainment::Inside,insideTheBox);

    // Action
    body.setGeometryReference(&cone);
    const GeometryContainment::Value insideTheCone = body.classifyPointCertified(Vector3Dd(),0.1);

    // Assert
    EXPECT_EQ(GeometryContainment::Unsupported,insideTheCone);
}

TEST(AffineEllipsoidDistanceBoundsTest, IndependentReferencesStayInsideCertifiedBounds) {
    // 1. Arrange
    Sphere sphere(1);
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
        {0.65,0.1,-0.2,0.437976391530554},{1.1,0.2,0.3,0.228896833955284},
        {0.1,-1.2,0.5,0.341598824284725},{-0.9,-0.4,-0.3,0.0336629761551959},
        {0,0,0,0.84234037196832}};
    const double factors[]={0.01,1,100};
    int definite=0;
    for (int k=0;k<3;++k) {
        const double factor=factors[k];
        const Matrix4x4d forward=Matrix4x4d().translation(4,-3,2).multiply(rotation)
            .multiply(Matrix4x4d().scale(factor,factor,factor)).multiply(shape);
        const Matrix4x4d inverse=inverseShape.multiply(Matrix4x4d().scale(1/factor,1/factor,1/factor))
            .multiply(inverseRotation).multiply(Matrix4x4d().translation(-4,3,-2));
        ASSERT_EQ(AffinePlacementStatus::Valid,body.setAffinePlacement(forward,inverse));
        for (int index=0;index<6;++index) {
            const Vector3Dd local(samples[index][0],samples[index][1],samples[index][2]);
            const Vector3Dd point=forward.multiply(local);
            const Vector3Dd seed=local.dotProduct(local)>0 ? local : Vector3Dd(1,0,0);
            GeometryContainment::Value side=GeometryContainment::Indeterminate;
            double lower=0,upper=0;
            const double reference=samples[index][3]*factor;
            const GeometryContainment::Value expected=local.dotProduct(local)<1
                ? GeometryContainment::Inside : GeometryContainment::Outside;
            const double nearTolerance=reference+1e-4*factor;
            const double farTolerance=reference*0.25;

            // Action
            const GeometryDistanceStatus::Value status=
                body.encloseBoundaryDistance(point,seed,side,lower,upper);
            const GeometryContainment::Value nearby=body.classifyPointCertified(point,nearTolerance);
            const GeometryContainment::Value nearbyPlain=body.classifyPoint(point,nearTolerance);
            const GeometryContainment::Value distant=body.classifyPointCertified(point,farTolerance);
            const GeometryContainment::Value distantPlain=body.classifyPoint(point,farTolerance);

            // Assert
            ASSERT_EQ(GeometryDistanceStatus::Valid,status);
            EXPECT_LE(lower,reference+1e-9*factor);
            EXPECT_GE(upper,reference-1e-9*factor);
            EXPECT_TRUE(side==expected || side==GeometryContainment::Indeterminate);
            EXPECT_TRUE(nearby==GeometryContainment::Boundary || nearby==GeometryContainment::Indeterminate);
            EXPECT_EQ(nearby,nearbyPlain);
            EXPECT_TRUE(distant==expected || distant==GeometryContainment::Indeterminate);
            EXPECT_EQ(distant,distantPlain);
            if (nearby==GeometryContainment::Boundary) ++definite;
            if (distant==expected) ++definite;
        }
    }
    EXPECT_EQ(36,definite);
}

TEST(AffineEllipsoidDistanceBoundsTest, DiverseAffineFixturesEncloseIndependentDistances) {
    // 1. Arrange
    Sphere sphere(1);
    SimpleBody body;
    body.setGeometryReference(&sphere);
    const Matrix4x4d matrices[]={
        Matrix4x4d::identityMatrix().withVal(0,1,0.9).withVal(0,2,0.2).withVal(1,2,0.6),
        Matrix4x4d::identityMatrix().withVal(0,0,0.2).withVal(1,1,3).withVal(1,2,0.4),
        Matrix4x4d::identityMatrix().withVal(0,1,0.8).withVal(0,2,0.4).withVal(1,0,0.3)
            .withVal(1,2,-0.2).withVal(2,0,0.1).withVal(2,1,0.5).withVal(2,2,1.2)
    };
    const Vector3Dd points[]={Vector3Dd(),Vector3Dd(0.1,0.3,-0.2),Vector3Dd(0.6,-0.2,0.1),
        Vector3Dd(0.3,0.6,0.2),Vector3Dd(1.2,0.3,-0.1),Vector3Dd(-0.4,-1.1,0.6),
        Vector3Dd(0.2,0.1,1.4),Vector3Dd(-0.9,0.3,-0.4)};
    // Generated independently by generate_certified_bounds_reference.py.
    const double expected[][8]={
        {0.578406438716408,0.436864249515077,0.21684579558424,0.342292911715945,
         0.222512940034161,0.318320672587438,0.453659506464624,0.0181298663812327},
        {0.2,0.166279867729029,0.0749031414139726,0.0947459615938375,
         0.0502305824969421,0.439324293232699,0.413291190037398,0.00675839616866524},
        {0.526534747238471,0.427659995509968,0.195778365340438,0.309070492537248,
         0.199911925624104,0.356476528572591,0.522022480951273,0.0172612127525319}
    };
    int verifiedSides=0,definite=0;
    for (int matrix=0;matrix<3;++matrix) {
      ASSERT_EQ(AffinePlacementStatus::Valid,body.setAffinePlacement(matrices[matrix],matrices[matrix].inverse()));
      for (int index=0;index<8;++index) {
        const Vector3Dd point=matrices[matrix].multiply(points[index]);
        const Vector3Dd seed=points[index].dotProduct(points[index])>0 ? points[index] : Vector3Dd(1,0,0);
        const GeometryContainment::Value expectedSide=points[index].dotProduct(points[index])<1
            ? GeometryContainment::Inside : GeometryContainment::Outside;
        GeometryContainment::Value side=GeometryContainment::Indeterminate;
        double lower=0,upper=0;
        GeometryContainment::Value minimumSide=GeometryContainment::Indeterminate;
        double minimumLower=0,minimumUpper=0;

        // Action
        const GeometryDistanceStatus::Value status=AffineEllipsoidDistanceBounds::query(
            point,1,matrices[matrix],seed,side,lower,upper);
        const GeometryContainment::Value nearby=body.classifyPointCertified(point,expected[matrix][index]+1e-4);
        const GeometryContainment::Value distant=body.classifyPointCertified(point,expected[matrix][index]*0.25);
        const GeometryDistanceStatus::Value minimumStatus=body.encloseMinimumBoundaryDistance(
            point,1e-5,minimumSide,minimumLower,minimumUpper);

        // Assert
        ASSERT_EQ(GeometryDistanceStatus::Valid,status);
        EXPECT_LE(lower,expected[matrix][index]+1e-8);
        EXPECT_GE(upper,expected[matrix][index]-1e-8);
        EXPECT_TRUE(side==expectedSide || side==GeometryContainment::Indeterminate);
        if (side==expectedSide) ++verifiedSides;
        EXPECT_TRUE(nearby==GeometryContainment::Boundary || nearby==GeometryContainment::Indeterminate);
        if (nearby==GeometryContainment::Boundary) ++definite;
        EXPECT_TRUE(distant==expectedSide || distant==GeometryContainment::Indeterminate);
        if (distant==expectedSide) ++definite;
        ASSERT_EQ(GeometryDistanceStatus::Valid,minimumStatus);
        EXPECT_LE(minimumLower,expected[matrix][index]+1e-8);
        EXPECT_GE(minimumUpper,expected[matrix][index]-1e-8);
        EXPECT_LE(minimumUpper-minimumLower,1e-5);
      }
    }
    EXPECT_GE(verifiedSides,20);
    EXPECT_EQ(48,definite);
}

TEST(AffineEllipsoidDistanceBoundsTest, NonUnitRadiusAndShearUseWorldTolerance) {
    // 1. Arrange
    Sphere sphere(2);
    SimpleBody body;
    body.setGeometryReference(&sphere);
    const Matrix4x4d forward=Matrix4x4d().translation(3,-2,1).multiply(
        Matrix4x4d::identityMatrix().withVal(0,0,2).withVal(0,1,0.5));
    const Matrix4x4d inverse=Matrix4x4d::identityMatrix().withVal(0,0,0.5).withVal(0,1,-0.25)
        .multiply(Matrix4x4d().translation(-3,2,-1));
    ASSERT_EQ(AffinePlacementStatus::Valid,body.setAffinePlacement(forward,inverse));
    const Vector3Dd source(0.6,0.8,0),normal(0.3,0.65,0);
    const Vector3Dd point=forward.multiply(source.multiply(2)).add(normal.multiply(0.2/normal.length()));
    GeometryContainment::Value side=GeometryContainment::Indeterminate;
    double lower=0,upper=0;

    // Action
    const GeometryDistanceStatus::Value enclosureStatus = body.encloseBoundaryDistance(point,source,side,lower,upper);
    const GeometryContainment::Value outside = body.classifyPointCertified(point,0.1);
    const GeometryContainment::Value nearTheSurface = body.classifyPointCertified(point,0.3);
    const GeometryContainment::Value center = body.classifyPointCertified(Vector3Dd(3,-2,1),0.1);

    // Assert
    ASSERT_EQ(GeometryDistanceStatus::Valid,enclosureStatus);
    EXPECT_EQ(GeometryContainment::Outside,side);
    EXPECT_LE(lower,0.2+1e-12);
    EXPECT_GE(upper,0.2-1e-12);
    EXPECT_EQ(GeometryContainment::Outside,outside);
    EXPECT_EQ(GeometryContainment::Boundary,nearTheSurface);
    EXPECT_EQ(GeometryContainment::Inside,center);
}

VITRAL_TEST_MAIN()
