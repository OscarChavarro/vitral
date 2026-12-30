#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/element/GeometryBounds.h"
#include "vsdk/toolkit/environment/geometry/element/GeometryContainment.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossingQuery.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/geometry/element/RaySolidClassification.h"
#include "vsdk/toolkit/environment/geometry/element/RaySolidQueryStatus.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/environment/material/SimpleMaterial.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/scene/csg/CsgBody.h"
#include "vsdk/toolkit/environment/scene/csg/CsgBodyEvaluator.h"
#include "vsdk/toolkit/environment/scene/csg/CsgOperation.h"

TEST(CsgBodyTest, DifferenceHitsCarryLeafNormalsMaterialsAndPlacement) {
    // 1. Arrange
    CsgBody body(CsgOperation::DIFFERENCE,CsgBodyEvaluator::ROTH);
    SimpleBody* outer=new SimpleBody();
    outer->setGeometry(new Sphere(2));
    outer->setMaterial(new SimpleMaterial());
    SimpleBody* hole=new SimpleBody();
    hole->setGeometry(new Sphere(1));
    hole->setMaterial(new SimpleMaterial());
    hole->setPosition(Vector3Dd(1.5,0,0));

    // Action
    const BOOLEAN addedOuter = body.addLeaf(0,outer);
    const BOOLEAN addedHole = body.addLeaf(0,hole);
    const BOOLEAN addedUnderLeaf = body.addLeaf(3,new SimpleBody());
    const long int invalidNode = body.addNode(5,CsgOperation::UNION);

    // Assert
    ASSERT_TRUE(addedOuter);
    ASSERT_TRUE(addedHole);
    EXPECT_FALSE(addedUnderLeaf);
    EXPECT_EQ(-1,invalidNode);
    ASSERT_EQ(2,body.getLeafCount());

    // Action
    RayHit hit(RayHit::DETAIL_POINT|RayHit::DETAIL_NORMAL,FALSE);
    const BOOLEAN hitFound = body.doIntersectionFirstHit(Ray::fromAffine(Vector3Dd(-5,0,0),Vector3Dd(1,0,0)),&hit);

    // Assert
    ASSERT_TRUE(hitFound);
    EXPECT_NEAR(3,hit.getHitDistance(),1e-12);
    EXPECT_NEAR(-1,hit.getNormal().x(),1e-12); EXPECT_NEAR(-2,hit.getPoint().x(),1e-12);
    EXPECT_EQ(outer->getMaterial(),body.getAppearance(hit.getMaterialIndex()).getMaterial());

    // Action
    hit.reset(RayHit::DETAIL_POINT|RayHit::DETAIL_NORMAL);
    const BOOLEAN innerHitFound = body.doIntersectionFirstHit(Ray::fromAffine(Vector3Dd(5,0,0),Vector3Dd(-1,0,0)),&hit);

    // Assert
    ASSERT_TRUE(innerHitFound);
    EXPECT_NEAR(4.5,hit.getHitDistance(),1e-12);
    EXPECT_NEAR(1,hit.getNormal().x(),1e-12);
    EXPECT_EQ(hole->getMaterial(),body.getAppearance(hit.getMaterialIndex()).getMaterial());

    // Action
    body.setPosition(Vector3Dd(0,0,10));
    const BOOLEAN foundAtOldPlace = body.doIntersectionFirstHit(Ray::fromAffine(Vector3Dd(-5,0,0),Vector3Dd(1,0,0)),&hit);

    // Assert
    EXPECT_FALSE(foundAtOldPlace);

    // Action
    hit.reset(RayHit::DETAIL_POINT|RayHit::DETAIL_NORMAL);
    const BOOLEAN foundAtNewPlace = body.doIntersectionFirstHit(Ray::fromAffine(Vector3Dd(-5,0,10),Vector3Dd(1,0,0)),&hit);

    // Assert
    ASSERT_TRUE(foundAtNewPlace);
    EXPECT_NEAR(3,hit.getHitDistance(),1e-12);
    EXPECT_NEAR(10,hit.getPoint().z(),1e-12);

    // Action
    GeometryBounds bounds;
    body.getWorldBounds(bounds);
    RaySolidClassification solid;
    const GeometryContainment::Value insideSolid = body.classifyPointCertified(Vector3Dd(-1,0,10),1e-9);
    const GeometryContainment::Value insideHole = body.classifyPointCertified(Vector3Dd(1.5,0,10),1e-9);
    const RaySolidQueryStatus::Value classified = body.classifyRay(Ray::fromAffine(Vector3Dd(-5,0,10),Vector3Dd(1,0,0)),RayCrossingQuery(0,20),solid);

    // Assert
    ASSERT_EQ(GeometryBounds::Kind::Finite,bounds.getKind());
    EXPECT_LE(bounds.getMinimum().z(),8);
    EXPECT_GE(bounds.getMaximum().z(),12);
    EXPECT_EQ(GeometryContainment::Inside,insideSolid);
    EXPECT_EQ(GeometryContainment::Outside,insideHole);
    ASSERT_EQ(RaySolidQueryStatus::Supported, classified);
    ASSERT_EQ(2,solid.getBoundaries().size());
    EXPECT_NEAR(3,solid.getBoundaries().get(0).getT(),1e-12);
    EXPECT_NEAR(5.5,solid.getBoundaries().get(1).getT(),1e-12);
}

TEST(CsgBodyTest, EvaluatorsDifferOnNestedUnionInternalSurfaces) {
    // 1. Arrange
    CsgBody* bodies[2]={new CsgBody(CsgOperation::DIFFERENCE,CsgBodyEvaluator::ROTH),
        new CsgBody(CsgOperation::DIFFERENCE,CsgBodyEvaluator::CROSSING_MEMBERSHIP)};
    RayHit roth(RayHit::DETAIL_POINT|RayHit::DETAIL_NORMAL,FALSE), pov(RayHit::DETAIL_POINT|RayHit::DETAIL_NORMAL,FALSE);
    const Ray fromHole=Ray::fromAffine(Vector3Dd(0,0,0),Vector3Dd(1,0,0));
    for (int i=0;i<2;++i) {
        SimpleBody* outer=new SimpleBody();
        outer->setGeometry(new Sphere(5));
        SimpleBody* left=new SimpleBody();
        left->setGeometry(new Sphere(2));
        left->setPosition(Vector3Dd(-1,0,0));
        SimpleBody* right=new SimpleBody();
        right->setGeometry(new Sphere(2));
        right->setPosition(Vector3Dd(1,0,0));
        ASSERT_TRUE(bodies[i]->addLeaf(0,outer));
        const long int holes=bodies[i]->addNode(0,CsgOperation::UNION);
        ASSERT_EQ(1,holes);
        ASSERT_TRUE(bodies[i]->addLeaf(holes,left));
        ASSERT_TRUE(bodies[i]->addLeaf(holes,right));

        // Action
        RayHit outside(RayHit::DETAIL_NONE,FALSE);
        const BOOLEAN outsideHit = bodies[i]->doIntersectionFirstHit(Ray::fromAffine(Vector3Dd(-10,0,0),Vector3Dd(1,0,0)),&outside);

        // Assert
        ASSERT_TRUE(outsideHit);
        EXPECT_NEAR(5,outside.getHitDistance(),1e-12);
    }

    // Action
    const BOOLEAN rothHit = bodies[0]->doIntersectionFirstHit(fromHole,&roth);
    const BOOLEAN povHit = bodies[1]->doIntersectionFirstHit(fromHole,&pov);

    // Assert
    ASSERT_TRUE(rothHit);
    ASSERT_TRUE(povHit);
    EXPECT_NEAR(3,roth.getHitDistance(),1e-12);
    EXPECT_NEAR(1,pov.getHitDistance(),1e-12);
    EXPECT_NEAR(-1,roth.getNormal().x(),1e-12);
    EXPECT_NEAR(-1,pov.getNormal().x(),1e-12);
    delete bodies[0];
    delete bodies[1];
}

VITRAL_TEST_MAIN()
