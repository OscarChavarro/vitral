package vsdk.toolkit.environment.scene.csg;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.element.GeometryBounds;
import vsdk.toolkit.environment.geometry.element.GeometryContainment;
import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.environment.geometry.element.RayCrossingQuery;
import vsdk.toolkit.environment.geometry.element.RayHit;
import vsdk.toolkit.environment.geometry.element.RaySolidClassification;
import vsdk.toolkit.environment.geometry.element.RaySolidQueryStatus;
import vsdk.toolkit.environment.geometry.volume.Sphere;
import vsdk.toolkit.environment.material.SimpleMaterial;
import vsdk.toolkit.environment.scene.SimpleBody;

import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectFalse;
import static vsdk.toolkit.GTestAssertions.expectGe;
import static vsdk.toolkit.GTestAssertions.expectLe;
import static vsdk.toolkit.GTestAssertions.expectNear;
import static vsdk.toolkit.GTestAssertions.expectTrue;

/**
Port of
`cpp/base/src/test/vsdk/toolkit/environment/scene/csg/CsgBodyTest.cpp`;
each test method has the name of its cpp test.
*/
class CsgBodyTest
{
    @Test
    void DifferenceHitsCarryLeafNormalsMaterialsAndPlacement()
    {
        // 1. Arrange
        CsgBody body = new CsgBody(CsgOperation.DIFFERENCE,CsgBodyEvaluator.ROTH);
        SimpleBody outer=new SimpleBody();
        outer.setGeometry(new Sphere(2));
        outer.setMaterial(new SimpleMaterial());
        SimpleBody hole=new SimpleBody();
        hole.setGeometry(new Sphere(1));
        hole.setMaterial(new SimpleMaterial());
        hole.setPosition(new Vector3Dd(1.5,0,0));
        boolean firstLeafAdded = body.addLeaf(0,outer);
        boolean secondLeafAdded = body.addLeaf(0,hole);
        boolean thirdLeafAdded = body.addLeaf(3,new SimpleBody());
        long nodeIndex = body.addNode(5,CsgOperation.UNION);
        RayHit hit = new RayHit(RayHit.DETAIL_POINT|RayHit.DETAIL_NORMAL,false);

        // Action
        boolean firstHitFound =
            body.doIntersectionFirstHit(Ray.fromAffine(new Vector3Dd(-5,0,0),new Vector3Dd(1,0,0)),hit);

        // Assert
        expectTrue(firstLeafAdded);
        expectTrue(secondLeafAdded);
        expectFalse(thirdLeafAdded);
        expectEq(-1, nodeIndex);
        expectEq(2, body.getLeafCount());
        expectTrue(firstHitFound);
        expectNear(3, hit.getHitDistance(), 1e-12);
        expectNear(-1, hit.getNormal().x(), 1e-12);
        expectNear(-2, hit.getPoint().x(), 1e-12);
        expectEq(outer.getMaterial(), body.getAppearance(hit.getMaterialIndex()).getMaterial());

        // Action
        hit.reset(RayHit.DETAIL_POINT|RayHit.DETAIL_NORMAL);
        boolean secondHitFound =
            body.doIntersectionFirstHit(Ray.fromAffine(new Vector3Dd(5,0,0),new Vector3Dd(-1,0,0)),hit);

        // Assert
        expectTrue(secondHitFound);
        expectNear(4.5, hit.getHitDistance(), 1e-12);
        expectNear(1, hit.getNormal().x(), 1e-12);
        expectEq(hole.getMaterial(), body.getAppearance(hit.getMaterialIndex()).getMaterial());

        // Action
        body.setPosition(new Vector3Dd(0,0,10));
        boolean thirdHitFound =
            body.doIntersectionFirstHit(Ray.fromAffine(new Vector3Dd(-5,0,0),new Vector3Dd(1,0,0)),hit);

        // Assert
        expectFalse(thirdHitFound);

        // Action
        hit.reset(RayHit.DETAIL_POINT|RayHit.DETAIL_NORMAL);
        boolean fourthHitFound =
            body.doIntersectionFirstHit(Ray.fromAffine(new Vector3Dd(-5,0,10),new Vector3Dd(1,0,0)),hit);

        // Assert
        expectTrue(fourthHitFound);
        expectNear(3, hit.getHitDistance(), 1e-12);
        expectNear(10, hit.getPoint().z(), 1e-12);

        // Action
        GeometryBounds bounds = new GeometryBounds();
        body.getWorldBounds(bounds);
        GeometryContainment firstContainment = body.classifyPointCertified(new Vector3Dd(-1,0,10),1e-9);
        GeometryContainment secondContainment =
            body.classifyPointCertified(new Vector3Dd(1.5,0,10),1e-9);

        // Assert
        expectEq(GeometryBounds.Kind.Finite, bounds.getKind());
        expectLe(bounds.getMinimum().z(), 8);
        expectGe(bounds.getMaximum().z(), 12);
        expectEq(GeometryContainment.Inside, firstContainment);
        expectEq(GeometryContainment.Outside, secondContainment);

        // Action
        RaySolidClassification solid = new RaySolidClassification();
        RaySolidQueryStatus status =
            body.classifyRay(Ray.fromAffine(new Vector3Dd(-5,0,10),new Vector3Dd(1,0,0)),new RayCrossingQuery(0,20),solid);

        // Assert
        expectEq(RaySolidQueryStatus.Supported, status);
        expectEq(2, solid.getBoundaries().size());
        expectNear(3, solid.getBoundaries().get(0).getT(), 1e-12);
        expectNear(5.5, solid.getBoundaries().get(1).getT(), 1e-12);
    }

    @Test
    void EvaluatorsDifferOnNestedUnionInternalSurfaces()
    {
        // 1. Arrange
        CsgBody[] bodies = {new CsgBody(CsgOperation.DIFFERENCE,CsgBodyEvaluator.ROTH),
            new CsgBody(CsgOperation.DIFFERENCE,CsgBodyEvaluator.CROSSING_MEMBERSHIP)};

        for (int i=0;i<2;++i) {
            SimpleBody outer=new SimpleBody();
            outer.setGeometry(new Sphere(5));
            SimpleBody left=new SimpleBody();
            left.setGeometry(new Sphere(2));
            left.setPosition(new Vector3Dd(-1,0,0));
            SimpleBody right=new SimpleBody();
            right.setGeometry(new Sphere(2));
            right.setPosition(new Vector3Dd(1,0,0));
            final boolean leafAdded = bodies[i].addLeaf(0,outer);
            final long holes=bodies[i].addNode(0,CsgOperation.UNION);
            final boolean leftHolesAdded = bodies[i].addLeaf(holes,left);
            final boolean rightHolesAdded = bodies[i].addLeaf(holes,right);
            RayHit outside = new RayHit(RayHit.DETAIL_NONE,false);

            // Action
            final boolean outsideHitFound =
                bodies[i].doIntersectionFirstHit(Ray.fromAffine(new Vector3Dd(-10,0,0),new Vector3Dd(1,0,0)),outside);

            // Assert
            expectTrue(leafAdded);
            expectEq(1, holes);
            expectTrue(leftHolesAdded);
            expectTrue(rightHolesAdded);
            expectTrue(outsideHitFound);
            expectNear(5, outside.getHitDistance(), 1e-12);
        }

        // Action
        RayHit roth = new RayHit(RayHit.DETAIL_POINT|RayHit.DETAIL_NORMAL,false);
        RayHit pov = new RayHit(RayHit.DETAIL_POINT|RayHit.DETAIL_NORMAL,false);
        final Ray fromHole=Ray.fromAffine(new Vector3Dd(0,0,0),new Vector3Dd(1,0,0));
        final boolean rothHitFound = bodies[0].doIntersectionFirstHit(fromHole,roth);
        final boolean povHitFound = bodies[1].doIntersectionFirstHit(fromHole,pov);

        // Assert
        expectTrue(rothHitFound);
        expectTrue(povHitFound);
        expectNear(3, roth.getHitDistance(), 1e-12);
        expectNear(1, pov.getHitDistance(), 1e-12);
        expectNear(-1, roth.getNormal().x(), 1e-12);
        expectNear(-1, pov.getNormal().x(), 1e-12);
    }
}
