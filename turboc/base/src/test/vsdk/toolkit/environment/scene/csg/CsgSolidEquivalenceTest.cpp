#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/element/GeometryContainment.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossingQuery.h"
#include "vsdk/toolkit/environment/geometry/element/RaySolidQueryStatus.h"
#include "vsdk/toolkit/environment/geometry/volume/Box.h"
#include "vsdk/toolkit/environment/geometry/volume/PlanarHalfSpace.h"
#include "vsdk/toolkit/environment/geometry/volume/QuadricSurface.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/environment/scene/AffinePlacementStatus.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/scene/csg/CsgBodyOperand.h"
#include "vsdk/toolkit/environment/scene/csg/CsgCycleTestOperand.h"
#include "vsdk/toolkit/environment/scene/csg/CsgOpaqueTestExpression.h"
#include "vsdk/toolkit/environment/scene/csg/CsgOperation.h"
#include "vsdk/toolkit/environment/scene/csg/CsgPlacedExpression.h"
#include "vsdk/toolkit/environment/scene/csg/CsgPointAttribution.h"
#include "vsdk/toolkit/environment/scene/csg/CsgPointClassification.h"
#include "vsdk/toolkit/environment/scene/csg/CsgPolicyTestOperand.h"
#include "vsdk/toolkit/environment/scene/csg/CsgPolicyTestTree.h"
#include "vsdk/toolkit/environment/scene/csg/CsgRayLeafBatch.h"
#include "vsdk/toolkit/environment/scene/csg/CsgRayLeafQuery.h"
#include "vsdk/toolkit/environment/scene/csg/CsgTree.h"

TEST(CsgSolidEquivalenceTest, SpheresSupportPermutationsReflectionsAndRadiusScale) {
    // 1. Arrange
    SimpleBody a,b,nearby;
    a.setGeometry(new Sphere(2));
    b.setGeometry(new Sphere(1));
    nearby.setGeometry(new Sphere(1));
    const Matrix4x4d rotation=Matrix4x4d::identityMatrix().withVal(0,0,0).withVal(0,1,-1).withVal(1,0,1).withVal(1,1,0);
    const Matrix4x4d placement=Matrix4x4d().translation(3,0,0).multiply(rotation).multiply(Matrix4x4d().scale(2,2,2));
    const Matrix4x4d inverse=Matrix4x4d().scale(0.5,0.5,0.5).multiply(rotation.transpose()).multiply(Matrix4x4d().translation(-3,0,0));
    a.setPosition(Vector3Dd(3,0,0));
    ASSERT_EQ(AffinePlacementStatus::Valid,b.setAffinePlacement(placement,inverse));
    nearby.setPosition(Vector3Dd(3.00000001,0,0));
    nearby.setScale(Vector3Dd(2,2,2));
    CsgBodyOperand aa(a),bb(b),cc(nearby);
    CsgTree difference(CsgOperation::DIFFERENCE);
    ASSERT_TRUE(difference.addOperand(aa));
    ASSERT_TRUE(difference.addOperand(bb));

    // Action
    const BOOLEAN equalSpheres = aa.isSameSolid(bb);
    const BOOLEAN equalSpheresReversed = bb.isSameSolid(aa);
    const BOOLEAN nearbySphere = aa.isSameSolid(cc);
    const GeometryContainment::Value cutPoint = CsgPointClassification::classify(difference,Vector3Dd(5,0,0),0.1);

    // Assert
    EXPECT_TRUE(equalSpheres);
    EXPECT_TRUE(equalSpheresReversed);
    EXPECT_FALSE(nearbySphere);
    EXPECT_EQ(GeometryContainment::Outside,cutPoint);
}

TEST(CsgSolidEquivalenceTest, BoxesSupportTranslatedBoundsAndAffineEdgeReparameterization) {
    // 1. Arrange
    SimpleBody a,b,c,shearA,shearB;
    a.setGeometry(new Box(Vector3Dd(-1,-1,-1),Vector3Dd(1,1,1)));
    b.setGeometry(new Box(Vector3Dd(0,0,0),Vector3Dd(4,4,4)));
    b.setPosition(Vector3Dd(-1,-1,-1));
    b.setScale(Vector3Dd(0.5,0.5,0.5));
    c.setGeometry(new Box(Vector3Dd(0,0,0),Vector3Dd(4,4,4)));
    c.setPosition(Vector3Dd(-1+1e-12,-1,-1));
    c.setScale(Vector3Dd(0.5,0.5,0.5));
    CsgBodyOperand aa(a),bb(b),cc(c);
    shearA.setGeometry(new Box(Vector3Dd(-1,-2,-3),Vector3Dd(1,2,3)));
    shearB.setGeometry(new Box(Vector3Dd(-0.5,-2,-3),Vector3Dd(0.5,2,3)));
    const Matrix4x4d shear=Matrix4x4d::identityMatrix().withVal(0,1,0.5);
    const Matrix4x4d unshear=Matrix4x4d::identityMatrix().withVal(0,1,-0.5);
    ASSERT_EQ(AffinePlacementStatus::Valid,shearA.setAffinePlacement(shear,unshear));
    ASSERT_EQ(AffinePlacementStatus::Valid,shearB.setAffinePlacement(shear.multiply(Matrix4x4d().scale(2,1,1)),
        Matrix4x4d().scale(0.5,1,1).multiply(unshear)));
    CsgBodyOperand sa(shearA),sb(shearB);

    // Action
    const BOOLEAN equalBoxes = aa.isSameSolid(bb);
    const BOOLEAN equalBoxesReversed = bb.isSameSolid(aa);
    const BOOLEAN shiftedBox = aa.isSameSolid(cc);
    const BOOLEAN equalShearedBoxes = sa.isSameSolid(sb);
    const BOOLEAN equalShearedBoxesReversed = sb.isSameSolid(sa);

    // Assert
    EXPECT_TRUE(equalBoxes);
    EXPECT_TRUE(equalBoxesReversed);
    EXPECT_FALSE(shiftedBox);
    EXPECT_TRUE(equalShearedBoxes);
    EXPECT_TRUE(equalShearedBoxesReversed);
}

TEST(CsgSolidEquivalenceTest, HalfSpacesAndQuadricsPreserveSignAndAxisMappings) {
    // 1. Arrange
    SimpleBody ha,hb,hc,qa,qb,qc;
    ha.setGeometry(new PlanarHalfSpace(1,2,0,-3));
    hb.setGeometry(new PlanarHalfSpace(2,-1,0,-3));
    hc.setGeometry(new PlanarHalfSpace(-1,-2,0,3));
    const Matrix4x4d rotation=Matrix4x4d::identityMatrix().withVal(0,0,0).withVal(0,1,-1).withVal(1,0,1).withVal(1,1,0);
    ASSERT_EQ(AffinePlacementStatus::Valid,hb.setAffinePlacement(rotation,rotation.transpose()));
    CsgBodyOperand a(ha),b(hb),c(hc);
    qa.setGeometry(new QuadricSurface(Vector3Dd(1,2,3),Vector3Dd(),Vector3Dd(),-1));
    qb.setGeometry(new QuadricSurface(Vector3Dd(6,3,9),Vector3Dd(),Vector3Dd(),-3));
    qc.setGeometry(new QuadricSurface(Vector3Dd(-1,-2,-3),Vector3Dd(),Vector3Dd(),1));
    ASSERT_EQ(AffinePlacementStatus::Valid,qb.setAffinePlacement(rotation,rotation.transpose()));
    CsgBodyOperand x(qa),y(qb),z(qc);

    // Action
    const BOOLEAN equalHalfSpaces = a.isSameSolid(b);
    const BOOLEAN equalHalfSpacesReversed = b.isSameSolid(a);
    const BOOLEAN oppositeHalfSpace = a.isSameSolid(c);
    const BOOLEAN equalQuadrics = x.isSameSolid(y);
    const BOOLEAN equalQuadricsReversed = y.isSameSolid(x);
    const BOOLEAN oppositeQuadric = x.isSameSolid(z);

    // Assert
    EXPECT_TRUE(equalHalfSpaces);
    EXPECT_TRUE(equalHalfSpacesReversed);
    EXPECT_FALSE(oppositeHalfSpace);
    EXPECT_TRUE(equalQuadrics);
    EXPECT_TRUE(equalQuadricsReversed);
    EXPECT_FALSE(oppositeQuadric);
}

TEST(CsgSolidEquivalenceTest, PlacedViewsOfSameExpressionMustHaveSamePlacement) {
    // 1. Arrange
    SimpleBody a;
    a.setGeometry(new Sphere(1));
    CsgBodyOperand leaf(a);
    CsgTree child(CsgOperation::UNION);
    ASSERT_TRUE(child.addOperand(leaf));
    CsgPlacedExpression first(child), second(child), shifted(child);
    ASSERT_EQ(AffinePlacementStatus::Valid,first.setAffinePlacement(Matrix4x4d().translation(3,0,0),Matrix4x4d().translation(-3,0,0)));
    ASSERT_EQ(AffinePlacementStatus::Valid,second.setAffinePlacement(Matrix4x4d().translation(3,0,0),Matrix4x4d().translation(-3,0,0)));
    ASSERT_EQ(AffinePlacementStatus::Valid,shifted.setAffinePlacement(Matrix4x4d().translation(4,0,0),Matrix4x4d().translation(-4,0,0)));
    CsgTree difference(CsgOperation::DIFFERENCE);
    ASSERT_TRUE(difference.addOperand(first));
    ASSERT_TRUE(difference.addOperand(second));

    // Action
    const BOOLEAN samePlacement = first.isSameSolid(second);
    const BOOLEAN samePlacementReversed = second.isSameSolid(first);
    const BOOLEAN shiftedPlacement = first.isSameSolid(shifted);
    const GeometryContainment::Value cutPoint = CsgPointClassification::classify(difference,Vector3Dd(4,0,0),0.1);

    // Assert
    EXPECT_TRUE(samePlacement);
    EXPECT_TRUE(samePlacementReversed);
    EXPECT_FALSE(shiftedPlacement);
    EXPECT_EQ(GeometryContainment::Outside,cutPoint);
}

TEST(CsgSolidEquivalenceTest, RecognizesEquivalentCrossFamilySolids) {
    // 1. Arrange
    SimpleBody sphere, sphericalQuadric, complement, halfspace, linearQuadric, wrongHalfspace;
    sphere.setGeometry(new Sphere(2));
    sphericalQuadric.setGeometry(new QuadricSurface(Vector3Dd(3,3,3),Vector3Dd(),Vector3Dd(),-12));
    complement.setGeometry(new QuadricSurface(Vector3Dd(-3,-3,-3),Vector3Dd(),Vector3Dd(),12));
    halfspace.setGeometry(new PlanarHalfSpace(1,2,0,-3));
    linearQuadric.setGeometry(new QuadricSurface(Vector3Dd(),Vector3Dd(),Vector3Dd(2,4,0),-6));
    wrongHalfspace.setGeometry(new QuadricSurface(Vector3Dd(),Vector3Dd(),Vector3Dd(-2,-4,0),6));
    CsgBodyOperand a(sphere),b(sphericalQuadric),c(complement),d(halfspace),e(linearQuadric),f(wrongHalfspace);

    // Action
    const BOOLEAN sphereIsQuadric = a.isSameSolid(b);
    const BOOLEAN quadricIsSphere = b.isSameSolid(a);
    const BOOLEAN sphereIsComplement = a.isSameSolid(c);
    const BOOLEAN halfSpaceIsQuadric = d.isSameSolid(e);
    const BOOLEAN quadricIsHalfSpace = e.isSameSolid(d);
    const BOOLEAN halfSpaceIsOpposite = d.isSameSolid(f);

    // Assert
    EXPECT_TRUE(sphereIsQuadric);
    EXPECT_TRUE(quadricIsSphere);
    EXPECT_FALSE(sphereIsComplement);
    EXPECT_TRUE(halfSpaceIsQuadric);
    EXPECT_TRUE(quadricIsHalfSpace);
    EXPECT_FALSE(halfSpaceIsOpposite);
}

TEST(CsgSolidEquivalenceTest, DoesNotEquateRoundedCoincidentBoxEndpoints) {
    // 1. Arrange
    SimpleBody a,b;
    a.setGeometry(new Box(Vector3Dd(0,0,0),Vector3Dd(1,1,1)));
    b.setGeometry(new Box(Vector3Dd(0,0,0),Vector3Dd(0.5,1,1)));
    const double translation=Math::scalb(1.0,53);
    a.setPosition(Vector3Dd(translation,0,0));
    b.setPosition(Vector3Dd(translation,0,0));
    CsgBodyOperand aa(a),bb(b);

    // Action
    const BOOLEAN equalBoxes = aa.isSameSolid(bb);
    const BOOLEAN equalBoxesReversed = bb.isSameSolid(aa);

    // Assert
    EXPECT_DOUBLE_EQ(translation+1,translation+0.5); // Binary64 endpoints round together.
    EXPECT_FALSE(equalBoxes);
    EXPECT_FALSE(equalBoxesReversed);
}

TEST(CsgSolidEquivalenceTest, AxisHalfSpacesAllowDifferentTranslationsAndScales) {
    // 1. Arrange
    SimpleBody a,b,c,d;
    a.setGeometry(new PlanarHalfSpace(1,0,0,-2));
    b.setGeometry(new PlanarHalfSpace(2,0,0,-2));
    c.setGeometry(new PlanarHalfSpace(-2,0,0,2));
    d.setGeometry(new QuadricSurface(Vector3Dd(),Vector3Dd(),Vector3Dd(2,0,0),-2));
    b.setPosition(Vector3Dd(1,9,-4));
    c.setPosition(Vector3Dd(1,9,-4));
    d.setPosition(Vector3Dd(1,-3,4));
    CsgBodyOperand aa(a),bb(b),cc(c),dd(d);

    // Action
    const BOOLEAN equalHalfSpaces = aa.isSameSolid(bb);
    const BOOLEAN equalHalfSpacesReversed = bb.isSameSolid(aa);
    const BOOLEAN equalQuadric = aa.isSameSolid(dd);
    const BOOLEAN equalQuadricReversed = dd.isSameSolid(aa);
    const BOOLEAN oppositeHalfSpace = aa.isSameSolid(cc);

    // Assert
    EXPECT_TRUE(equalHalfSpaces);
    EXPECT_TRUE(equalHalfSpacesReversed);
    EXPECT_TRUE(equalQuadric);
    EXPECT_TRUE(equalQuadricReversed);
    EXPECT_FALSE(oppositeHalfSpace);

    // Action
    b.setPosition(Vector3Dd(1+1e-12,9,-4));
    const BOOLEAN shiftedHalfSpace = aa.isSameSolid(bb);

    // Assert
    EXPECT_FALSE(shiftedHalfSpace);
}

TEST(CsgSolidEquivalenceTest, QuadricMixedTermsAndLinearSignsTransformExactly) {
    // 1. Arrange
    SimpleBody a,b,c;
    a.setGeometry(new QuadricSurface(Vector3Dd(1,2,3),Vector3Dd(4,5,6),Vector3Dd(7,8,9),-10));
    b.setGeometry(new QuadricSurface(Vector3Dd(6,3,9),Vector3Dd(-12,18,-15),Vector3Dd(24,-21,27),-30));
    c.setGeometry(new QuadricSurface(Vector3Dd(6,3,9),Vector3Dd(12,18,-15),Vector3Dd(24,-21,27),-30));
    const Matrix4x4d rotation=Matrix4x4d::identityMatrix().withVal(0,0,0).withVal(0,1,-1).withVal(1,0,1).withVal(1,1,0);
    ASSERT_EQ(AffinePlacementStatus::Valid,b.setAffinePlacement(rotation,rotation.transpose()));
    ASSERT_EQ(AffinePlacementStatus::Valid,c.setAffinePlacement(rotation,rotation.transpose()));
    CsgBodyOperand aa(a),bb(b),cc(c);

    // Action
    const BOOLEAN equalQuadrics = aa.isSameSolid(bb);
    const BOOLEAN equalQuadricsReversed = bb.isSameSolid(aa);
    const BOOLEAN oppositeSign = aa.isSameSolid(cc);

    // Assert
    EXPECT_TRUE(equalQuadrics);
    EXPECT_TRUE(equalQuadricsReversed);
    EXPECT_FALSE(oppositeSign);
}

TEST(CsgSolidEquivalenceTest, EllipsoidsSupportExactNonPermutationReparameterization) {
    // 1. Arrange
    SimpleBody a,b,quadric,nearby;
    a.setGeometry(new Sphere(1));
    b.setGeometry(new Sphere(1));
    nearby.setGeometry(new Sphere(1));
    quadric.setGeometry(new QuadricSurface(Vector3Dd(1,1,1),Vector3Dd(),Vector3Dd(),-1));
    const Matrix4x4d forwardA=Matrix4x4d().scale(5,5,5), inverseA=Matrix4x4d().scale(0.2,0.2,0.2);
    const Matrix4x4d forwardB=Matrix4x4d::identityMatrix().withVal(0,0,3).withVal(0,1,-4)
        .withVal(1,0,4).withVal(1,1,3).withVal(2,2,5);
    const Matrix4x4d inverseB=Matrix4x4d::identityMatrix().withVal(0,0,0.12).withVal(0,1,0.16)
        .withVal(1,0,-0.16).withVal(1,1,0.12).withVal(2,2,0.2);
    ASSERT_EQ(AffinePlacementStatus::Valid,a.setAffinePlacement(forwardA,inverseA));
    ASSERT_EQ(AffinePlacementStatus::Valid,b.setAffinePlacement(forwardB,inverseB));
    ASSERT_EQ(AffinePlacementStatus::Valid,quadric.setAffinePlacement(forwardB,inverseB));
    nearby.setScale(Vector3Dd(5,5,4.999999));
    CsgBodyOperand aa(a),bb(b),qq(quadric),cc(nearby);

    // Action
    const BOOLEAN equalEllipsoids = aa.isSameSolid(bb);
    const BOOLEAN equalEllipsoidsReversed = bb.isSameSolid(aa);
    const BOOLEAN equalQuadric = aa.isSameSolid(qq);
    const BOOLEAN equalQuadricReversed = qq.isSameSolid(aa);
    const BOOLEAN nearbyEllipsoid = aa.isSameSolid(cc);

    // Assert
    EXPECT_TRUE(equalEllipsoids);
    EXPECT_TRUE(equalEllipsoidsReversed);
    EXPECT_TRUE(equalQuadric);
    EXPECT_TRUE(equalQuadricReversed);
    EXPECT_FALSE(nearbyEllipsoid);
}

TEST(CsgSolidEquivalenceTest, AffineBoxesSupportTranslatedLocalOrigins) {
    // 1. Arrange
    SimpleBody a,b,nearby;
    a.setGeometry(new Box(Vector3Dd(-1,-1,-1),Vector3Dd(1,1,1)));
    b.setGeometry(new Box(Vector3Dd(0,0,0),Vector3Dd(2,2,2)));
    nearby.setGeometry(new Box(Vector3Dd(0,0,0),Vector3Dd(2,2,2)));
    const Matrix4x4d shear=Matrix4x4d::identityMatrix().withVal(0,1,0.5);
    const Matrix4x4d unshear=Matrix4x4d::identityMatrix().withVal(0,1,-0.5);
    const Matrix4x4d shifted=Matrix4x4d().translation(-1.5,-1,-1).multiply(shear);
    const Matrix4x4d shiftedInverse=unshear.multiply(Matrix4x4d().translation(1.5,1,1));
    ASSERT_EQ(AffinePlacementStatus::Valid,a.setAffinePlacement(shear,unshear));
    ASSERT_EQ(AffinePlacementStatus::Valid,b.setAffinePlacement(shifted,shiftedInverse));
    ASSERT_EQ(AffinePlacementStatus::Valid,nearby.setAffinePlacement(
        Matrix4x4d().translation(-1.500001,-1,-1).multiply(shear),
        unshear.multiply(Matrix4x4d().translation(1.500001,1,1))));
    CsgBodyOperand aa(a),bb(b),cc(nearby);

    // Action
    const BOOLEAN equalBoxes = aa.isSameSolid(bb);
    const BOOLEAN equalBoxesReversed = bb.isSameSolid(aa);
    const BOOLEAN nearbyBox = aa.isSameSolid(cc);

    // Assert
    EXPECT_TRUE(equalBoxes);
    EXPECT_TRUE(equalBoxesReversed);
    EXPECT_FALSE(nearbyBox);
}

TEST(CsgSolidEquivalenceTest, ObliquePlanesSupportTranslatedReflectedAndShearedFrames) {
    // 1. Arrange
    SimpleBody a,b,quadric,opposite;
    a.setGeometry(new PlanarHalfSpace(1,2,0,-3));
    b.setGeometry(new PlanarHalfSpace(-1,2.5,0,-2));
    quadric.setGeometry(new QuadricSurface(Vector3Dd(),Vector3Dd(),Vector3Dd(-2,5,0),-4));
    opposite.setGeometry(new PlanarHalfSpace(1,-2.5,0,2));
    const Matrix4x4d linear=Matrix4x4d::identityMatrix().withVal(0,0,-1).withVal(0,1,0.5);
    const Matrix4x4d forward=Matrix4x4d().translation(1,0,0).multiply(linear);
    const Matrix4x4d inverse=linear.multiply(Matrix4x4d().translation(-1,0,0));
    ASSERT_EQ(AffinePlacementStatus::Valid,b.setAffinePlacement(forward,inverse));
    ASSERT_EQ(AffinePlacementStatus::Valid,quadric.setAffinePlacement(forward,inverse));
    ASSERT_EQ(AffinePlacementStatus::Valid,opposite.setAffinePlacement(forward,inverse));
    CsgBodyOperand aa(a),bb(b),qq(quadric),cc(opposite);

    // Action
    const BOOLEAN equalPlanes = aa.isSameSolid(bb);
    const BOOLEAN equalPlanesReversed = bb.isSameSolid(aa);
    const BOOLEAN equalQuadric = aa.isSameSolid(qq);
    const BOOLEAN equalQuadricReversed = qq.isSameSolid(aa);
    const BOOLEAN oppositePlane = aa.isSameSolid(cc);

    // Assert
    EXPECT_TRUE(equalPlanes);
    EXPECT_TRUE(equalPlanesReversed);
    EXPECT_TRUE(equalQuadric);
    EXPECT_TRUE(equalQuadricReversed);
    EXPECT_FALSE(oppositePlane);
}

TEST(CsgSolidEquivalenceTest, QuadricsAllowGeneralExactAffineReparameterization) {
    // 1. Arrange
    SimpleBody a,b,c,sphere,shiftedQuadric;
    a.setGeometry(new QuadricSurface(Vector3Dd(1,2,3),Vector3Dd(4,5,6),Vector3Dd(7,8,9),-10));
    // F(-u_x + 0.5 u_y + 1,u_y,u_z) in the reflected/sheared frame.
    b.setGeometry(new QuadricSurface(Vector3Dd(1,4.25,3),Vector3Dd(-5,-5,8.5),Vector3Dd(-9,16.5,14),-2));
    c.setGeometry(new QuadricSurface(Vector3Dd(1,4.25,3),Vector3Dd(-5,-5,8.500001),Vector3Dd(-9,16.5,14),-2));
    const Matrix4x4d linear=Matrix4x4d::identityMatrix().withVal(0,0,-1).withVal(0,1,0.5);
    const Matrix4x4d forward=Matrix4x4d().translation(1,0,0).multiply(linear);
    const Matrix4x4d inverse=linear.multiply(Matrix4x4d().translation(-1,0,0));
    ASSERT_EQ(AffinePlacementStatus::Valid,b.setAffinePlacement(forward,inverse));
    ASSERT_EQ(AffinePlacementStatus::Valid,c.setAffinePlacement(forward,inverse));
    CsgBodyOperand aa(a),bb(b),cc(c);
    sphere.setGeometry(new Sphere(1));
    sphere.setPosition(Vector3Dd(1,0,0));
    shiftedQuadric.setGeometry(new QuadricSurface(Vector3Dd(1,1,1),Vector3Dd(),Vector3Dd(-2,0,0),0));
    CsgBodyOperand ss(sphere),qq(shiftedQuadric);

    // Action
    const BOOLEAN equalQuadrics = aa.isSameSolid(bb);
    const BOOLEAN equalQuadricsReversed = bb.isSameSolid(aa);
    const BOOLEAN nearbyQuadric = aa.isSameSolid(cc);
    const BOOLEAN sphereIsQuadric = ss.isSameSolid(qq);
    const BOOLEAN quadricIsSphere = qq.isSameSolid(ss);

    // Assert
    EXPECT_TRUE(equalQuadrics);
    EXPECT_TRUE(equalQuadricsReversed);
    EXPECT_FALSE(nearbyQuadric);
    EXPECT_TRUE(sphereIsQuadric);
    EXPECT_TRUE(quadricIsSphere);
}

TEST(CsgSolidEquivalenceTest, IndependentlyBuiltCompositionsPreserveBooleanSemantics) {
    // 1. Arrange
    SimpleBody first, second, third;
    first.setGeometry(new Sphere(1));
    second.setGeometry(new Sphere(1));
    third.setGeometry(new Sphere(1));
    second.setPosition(Vector3Dd(4,0,0));
    third.setPosition(Vector3Dd(8,0,0));
    CsgBodyOperand a(first), b(second), c(third);
    CsgTree left(CsgOperation::UNION), right(CsgOperation::UNION), wrong(CsgOperation::UNION);
    ASSERT_TRUE(left.addOperand(a));
    ASSERT_TRUE(left.addOperand(b));
    ASSERT_TRUE(right.addOperand(b));
    ASSERT_TRUE(right.addOperand(a));
    ASSERT_TRUE(wrong.addOperand(a));
    ASSERT_TRUE(wrong.addOperand(c));
    CsgTree minusA(CsgOperation::DIFFERENCE), minusB(CsgOperation::DIFFERENCE), minusWrong(CsgOperation::DIFFERENCE);
    ASSERT_TRUE(minusA.addOperand(a));
    ASSERT_TRUE(minusA.addOperand(b));
    ASSERT_TRUE(minusA.addOperand(c));
    ASSERT_TRUE(minusB.addOperand(a));
    ASSERT_TRUE(minusB.addOperand(c));
    ASSERT_TRUE(minusB.addOperand(b));
    ASSERT_TRUE(minusWrong.addOperand(b));
    ASSERT_TRUE(minusWrong.addOperand(a));
    ASSERT_TRUE(minusWrong.addOperand(c));
    CsgPlacedExpression placedA(left), placedB(right), shifted(right);
    const Matrix4x4d p=Matrix4x4d().translation(2,0,0), inv=Matrix4x4d().translation(-2,0,0);
    ASSERT_EQ(AffinePlacementStatus::Valid,placedA.setAffinePlacement(p,inv));
    ASSERT_EQ(AffinePlacementStatus::Valid,placedB.setAffinePlacement(p,inv));
    ASSERT_EQ(AffinePlacementStatus::Valid,shifted.setAffinePlacement(Matrix4x4d().translation(3,0,0),Matrix4x4d().translation(-3,0,0)));
    CsgTree composed(CsgOperation::UNION);
    ASSERT_TRUE(composed.addOperand(left));
    ASSERT_TRUE(composed.addOperand(right));
    CsgPointAttribution owners;

    // Action
    const BOOLEAN sameUnion = left.isSameSolid(right);
    const BOOLEAN sameUnionReversed = right.isSameSolid(left);
    const BOOLEAN differentUnion = left.isSameSolid(wrong);
    const BOOLEAN sameDifference = minusA.isSameSolid(minusB);
    const BOOLEAN differentDifference = minusA.isSameSolid(minusWrong);
    const BOOLEAN samePlacement = placedA.isSameSolid(placedB);
    const BOOLEAN shiftedPlacement = placedA.isSameSolid(shifted);
    const GeometryContainment::Value status = CsgPointClassification::classifyWithAttribution(composed,Vector3Dd(1,0,0),0.01,owners);

    // Assert
    EXPECT_TRUE(sameUnion);
    EXPECT_TRUE(sameUnionReversed);
    EXPECT_FALSE(differentUnion);
    EXPECT_TRUE(sameDifference);
    EXPECT_FALSE(differentDifference);
    EXPECT_TRUE(samePlacement);
    EXPECT_FALSE(shiftedPlacement);
    EXPECT_EQ(GeometryContainment::Boundary,status);
    ASSERT_EQ(2,owners.getCount());
    EXPECT_EQ(&left,owners.getOwner(0)->getOperand(0));
    EXPECT_EQ(&a,owners.getOwner(0)->getOperand(1));
    EXPECT_EQ(&right,owners.getOwner(1)->getOperand(0));
    EXPECT_EQ(&a,owners.getOwner(1)->getOperand(1));
}

TEST(CsgSolidEquivalenceTest, DoesNotDeclareCyclicExpressionsEquivalent) {
    // 1. Arrange
    CsgCycleTestOperand a,b;
    CsgPlacedExpression first(a), second(b);
    CsgTree root(CsgOperation::UNION);
    ASSERT_TRUE(root.addOperand(first));

    // Action
    const BOOLEAN equivalent = first.isSameSolid(second);
    const BOOLEAN equivalentReversed = second.isSameSolid(first);
    const GeometryContainment::Value status = CsgPointClassification::classify(root,Vector3Dd(),0.1);

    // Assert
    EXPECT_FALSE(equivalent);
    EXPECT_FALSE(equivalentReversed);
    EXPECT_EQ(GeometryContainment::InvalidInput,status);
}

TEST(CsgSolidEquivalenceTest, DoesNotIgnoreUnknownScenePolicy) {
    // 1. Arrange
    SimpleBody sphere;
    sphere.setGeometry(new Sphere(1));
    CsgBodyOperand leaf(sphere);
    CsgTree child(CsgOperation::UNION);
    ASSERT_TRUE(child.addOperand(leaf));
    CsgPolicyTestOperand normal(child,FALSE), inverted(child,TRUE);
    CsgTree first(CsgOperation::UNION), second(CsgOperation::UNION);
    ASSERT_TRUE(first.addOperand(normal));
    ASSERT_TRUE(second.addOperand(inverted));
    CsgRayLeafBatch leaves;

    // Action
    const BOOLEAN equivalent = first.isSameSolid(second);
    const BOOLEAN equivalentReversed = second.isSameSolid(first);
    const GeometryContainment::Value pointStatus = CsgPointClassification::classify(first,Vector3Dd(),0.1);
    const RaySolidQueryStatus::Value rayStatus = CsgRayLeafQuery::query(first,
        Ray::fromAffine(Vector3Dd(-3,0,0),Vector3Dd(1,0,0)),RayCrossingQuery(0,10),leaves);

    // Assert
    EXPECT_FALSE(equivalent);
    EXPECT_FALSE(equivalentReversed);
    EXPECT_EQ(GeometryContainment::Unsupported,pointStatus);
    EXPECT_EQ(RaySolidQueryStatus::Unsupported,rayStatus);
    EXPECT_EQ(0,leaves.size());
}

TEST(CsgSolidEquivalenceTest, SceneSubclassMustOptIntoStructuralTraversal) {
    // 1. Arrange
    SimpleBody sphere;
    sphere.setGeometry(new Sphere(1));
    CsgBodyOperand leaf(sphere);
    CsgPolicyTestTree custom;
    ASSERT_TRUE(custom.addOperand(leaf));
    CsgTree root(CsgOperation::UNION);
    ASSERT_TRUE(root.addOperand(custom));
    CsgRayLeafBatch leaves;

    // Action
    const BOOLEAN traversalSafe = custom.isStructuralTraversalSafe();
    const GeometryContainment::Value pointStatus = CsgPointClassification::classify(root,Vector3Dd(),0.1);
    const RaySolidQueryStatus::Value rayStatus = CsgRayLeafQuery::query(root,
        Ray::fromAffine(Vector3Dd(-3,0,0),Vector3Dd(1,0,0)),RayCrossingQuery(0,10),leaves);

    // Assert
    EXPECT_FALSE(traversalSafe);
    EXPECT_EQ(GeometryContainment::Unsupported,pointStatus);
    EXPECT_EQ(RaySolidQueryStatus::Unsupported,rayStatus);
}

TEST(CsgSolidEquivalenceTest, OpaqueExpressionMustOptIntoTraversal) {
    // 1. Arrange
    SimpleBody sphere;
    sphere.setGeometry(new Sphere(1));
    CsgBodyOperand leaf(sphere);
    CsgOpaqueTestExpression opaque(leaf);
    CsgPlacedExpression wrapped(opaque);
    CsgTree root(CsgOperation::UNION);
    ASSERT_TRUE(root.addOperand(wrapped));
    CsgRayLeafBatch leaves;

    // Action
    const GeometryContainment::Value pointStatus = CsgPointClassification::classify(root,Vector3Dd(),0.1);
    const RaySolidQueryStatus::Value rayStatus = CsgRayLeafQuery::query(root,
        Ray::fromAffine(Vector3Dd(-3,0,0),Vector3Dd(1,0,0)),RayCrossingQuery(0,10),leaves);

    // Assert
    EXPECT_EQ(GeometryContainment::Unsupported,pointStatus);
    EXPECT_EQ(RaySolidQueryStatus::Unsupported,rayStatus);
    EXPECT_EQ(0,leaves.size());
}

TEST(CsgSolidEquivalenceTest, AssociatesAndDeduplicatesBooleanSolidSets) {
    // 1. Arrange
    SimpleBody one,two,three;
    one.setGeometry(new Sphere(1));
    two.setGeometry(new Sphere(1));
    three.setGeometry(new Sphere(1));
    two.setPosition(Vector3Dd(4,0,0));
    three.setPosition(Vector3Dd(8,0,0));
    CsgBodyOperand a(one),b(two),c(three);
    CsgTree inner(CsgOperation::UNION), flat(CsgOperation::UNION), nested(CsgOperation::UNION);
    ASSERT_TRUE(inner.addOperand(c));
    ASSERT_TRUE(inner.addOperand(b));
    ASSERT_TRUE(flat.addOperand(a));
    ASSERT_TRUE(flat.addOperand(b));
    ASSERT_TRUE(flat.addOperand(c));
    ASSERT_TRUE(nested.addOperand(inner));
    ASSERT_TRUE(nested.addOperand(a));
    ASSERT_TRUE(nested.addOperand(a));
    CsgTree innerI(CsgOperation::INTERSECTION), flatI(CsgOperation::INTERSECTION), nestedI(CsgOperation::INTERSECTION);
    ASSERT_TRUE(innerI.addOperand(c));
    ASSERT_TRUE(innerI.addOperand(b));
    ASSERT_TRUE(flatI.addOperand(a));
    ASSERT_TRUE(flatI.addOperand(b));
    ASSERT_TRUE(flatI.addOperand(c));
    ASSERT_TRUE(nestedI.addOperand(innerI));
    ASSERT_TRUE(nestedI.addOperand(a));
    ASSERT_TRUE(nestedI.addOperand(a));
    CsgTree minusFlat(CsgOperation::DIFFERENCE), minusUnion(CsgOperation::DIFFERENCE), wrong(CsgOperation::DIFFERENCE);
    ASSERT_TRUE(minusFlat.addOperand(a));
    ASSERT_TRUE(minusFlat.addOperand(b));
    ASSERT_TRUE(minusFlat.addOperand(c));
    ASSERT_TRUE(minusUnion.addOperand(a));
    ASSERT_TRUE(minusUnion.addOperand(inner));
    ASSERT_TRUE(wrong.addOperand(b));
    ASSERT_TRUE(wrong.addOperand(a));
    ASSERT_TRUE(wrong.addOperand(c));
    CsgPlacedExpression translated(inner);
    ASSERT_EQ(AffinePlacementStatus::Valid,translated.setAffinePlacement(Matrix4x4d().translation(1,0,0),Matrix4x4d().translation(-1,0,0)));
    CsgTree different(CsgOperation::UNION);
    ASSERT_TRUE(different.addOperand(a));
    ASSERT_TRUE(different.addOperand(translated));

    // Action
    const BOOLEAN sameUnion = flat.isSameSolid(nested);
    const BOOLEAN sameUnionReversed = nested.isSameSolid(flat);
    const BOOLEAN sameIntersection = flatI.isSameSolid(nestedI);
    const BOOLEAN sameDifference = minusFlat.isSameSolid(minusUnion);
    const BOOLEAN differentDifference = minusFlat.isSameSolid(wrong);
    const BOOLEAN translatedUnion = flat.isSameSolid(different);

    // Assert
    EXPECT_TRUE(sameUnion);
    EXPECT_TRUE(sameUnionReversed);
    EXPECT_TRUE(sameIntersection);
    EXPECT_TRUE(sameDifference);
    EXPECT_FALSE(differentDifference);
    EXPECT_FALSE(translatedUnion);
}

TEST(CsgSolidEquivalenceTest, DyadicCertificatesHandleUnrepresentableAffineIntermediates) {
    // 1. Arrange
    SimpleBody planeA,planeB,quadricA,quadricB,sphere,translatedQuadric,nearby,nearbyQuadric;
    planeA.setGeometry(new PlanarHalfSpace(0,1,0,-1));
    planeB.setGeometry(new PlanarHalfSpace(0,1,0.1,-1));
    quadricA.setGeometry(new QuadricSurface(Vector3Dd(),Vector3Dd(0,0,1),Vector3Dd(),0));
    quadricB.setGeometry(new QuadricSurface(Vector3Dd(0,0,0.1),Vector3Dd(0,0,1),Vector3Dd(),0));
    nearbyQuadric.setGeometry(new QuadricSurface(Vector3Dd(0,0,Math::nextAfter(0.1,1)),Vector3Dd(0,0,1),Vector3Dd(),0));
    sphere.setGeometry(new Sphere(1));
    translatedQuadric.setGeometry(new QuadricSurface(Vector3Dd(1,1,1),Vector3Dd(),Vector3Dd(0,0,2),0));
    nearby.setGeometry(new PlanarHalfSpace(0,1,Math::nextAfter(0.1,1),-1));
    const Matrix4x4d linear=Matrix4x4d::identityMatrix().withVal(0,1,0.1).withVal(1,2,0.1);
    const Matrix4x4d inverse=Matrix4x4d::identityMatrix().withVal(0,1,-0.1).withVal(0,2,0.01).withVal(1,2,-0.1);
    ASSERT_EQ(AffinePlacementStatus::Valid,planeB.setAffinePlacement(linear,inverse));
    ASSERT_EQ(AffinePlacementStatus::Valid,quadricB.setAffinePlacement(linear,inverse));
    ASSERT_EQ(AffinePlacementStatus::Valid,nearbyQuadric.setAffinePlacement(linear,inverse));
    ASSERT_EQ(AffinePlacementStatus::Valid,nearby.setAffinePlacement(linear,inverse));
    ASSERT_EQ(AffinePlacementStatus::Valid,sphere.setAffinePlacement(linear,inverse));
    const Matrix4x4d shifted=Matrix4x4d().translation(0,0.1,1).multiply(linear);
    const Matrix4x4d shiftedInverse=inverse.multiply(Matrix4x4d().translation(0,-0.1,-1));
    ASSERT_EQ(AffinePlacementStatus::Valid,translatedQuadric.setAffinePlacement(shifted,shiftedInverse));
    CsgBodyOperand pa(planeA),pb(planeB),qa(quadricA),qb(quadricB),s(sphere),q(translatedQuadric),n(nearby),nq(nearbyQuadric);

    // Action
    const BOOLEAN equalPlanes = pa.isSameSolid(pb);
    const BOOLEAN equalPlanesReversed = pb.isSameSolid(pa);
    const BOOLEAN nearbyPlane = pa.isSameSolid(n);
    const BOOLEAN equalQuadrics = qa.isSameSolid(qb);
    const BOOLEAN equalQuadricsReversed = qb.isSameSolid(qa);
    const BOOLEAN differentQuadric = qa.isSameSolid(nq);
    const BOOLEAN sphereIsQuadric = s.isSameSolid(q);
    const BOOLEAN quadricIsSphere = q.isSameSolid(s);

    // Assert
    EXPECT_TRUE(equalPlanes);
    EXPECT_TRUE(equalPlanesReversed);
    EXPECT_FALSE(nearbyPlane);
    EXPECT_TRUE(equalQuadrics);
    EXPECT_TRUE(equalQuadricsReversed);
    EXPECT_FALSE(differentQuadric);
    EXPECT_TRUE(sphereIsQuadric);
    EXPECT_TRUE(quadricIsSphere);
}

TEST(CsgSolidEquivalenceTest, DyadicGramHandlesRoundedRadiusProducts) {
    // 1. Arrange
    SimpleBody a,b,nearby;
    a.setGeometry(new Sphere(0.1));
    b.setGeometry(new Sphere(0.1));
    nearby.setGeometry(new Sphere(Math::nextAfter(0.1,1)));
    const Matrix4x4d forwardA=Matrix4x4d().scale(5,5,5), inverseA=Matrix4x4d().scale(0.2,0.2,0.2);
    const Matrix4x4d forwardB=Matrix4x4d::identityMatrix().withVal(0,0,3).withVal(0,1,-4)
        .withVal(1,0,4).withVal(1,1,3).withVal(2,2,5);
    const Matrix4x4d inverseB=Matrix4x4d::identityMatrix().withVal(0,0,0.12).withVal(0,1,0.16)
        .withVal(1,0,-0.16).withVal(1,1,0.12).withVal(2,2,0.2);
    ASSERT_EQ(AffinePlacementStatus::Valid,a.setAffinePlacement(forwardA,inverseA));
    ASSERT_EQ(AffinePlacementStatus::Valid,b.setAffinePlacement(forwardB,inverseB));
    ASSERT_EQ(AffinePlacementStatus::Valid,nearby.setAffinePlacement(forwardB,inverseB));
    CsgBodyOperand aa(a),bb(b),cc(nearby);

    // Action
    const BOOLEAN equalSpheres = aa.isSameSolid(bb);
    const BOOLEAN equalSpheresReversed = bb.isSameSolid(aa);
    const BOOLEAN nearbySphere = aa.isSameSolid(cc);

    // Assert
    EXPECT_TRUE(equalSpheres);
    EXPECT_TRUE(equalSpheresReversed);
    EXPECT_FALSE(nearbySphere);
}

VITRAL_TEST_MAIN()
