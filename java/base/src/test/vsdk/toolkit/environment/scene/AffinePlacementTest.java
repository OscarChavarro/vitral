package vsdk.toolkit.environment.scene;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.element.GeometryContainment;
import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.environment.geometry.element.RayCrossingKind;
import vsdk.toolkit.environment.geometry.element.RayCrossingQuery;
import vsdk.toolkit.environment.geometry.element.RayCrossingSupport;
import vsdk.toolkit.environment.geometry.element.RayCrossingTestCollector;
import vsdk.toolkit.environment.geometry.element.RayHit;
import vsdk.toolkit.environment.geometry.element.RaySolidClassification;
import vsdk.toolkit.environment.geometry.element.RaySolidQueryStatus;
import vsdk.toolkit.environment.geometry.volume.Sphere;

import static vsdk.toolkit.GTestAssertions.expectDoubleEq;
import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectFalse;
import static vsdk.toolkit.GTestAssertions.expectNe;
import static vsdk.toolkit.GTestAssertions.expectNear;
import static vsdk.toolkit.GTestAssertions.expectTrue;

/**
Port of
`cpp/base/src/test/vsdk/toolkit/environment/scene/AffinePlacementTest.cpp`;
each test method has the name of its cpp test.
*/
class AffinePlacementTest
{
    @Test
    void ValidatesPairsAndRejectsInvalidOrInconsistentMatrices()
    {
        // 1. Arrange
        final Matrix4x4d forward=new Matrix4x4d().translation(3,-2,1).multiply(
            Matrix4x4d.identityMatrix().withVal(0,1,0.5));
        final Matrix4x4d inverse=Matrix4x4d.identityMatrix().withVal(0,1,-0.5).multiply(
            new Matrix4x4d().translation(-3,2,-1));

        // Action
        final AffinePlacementStatus firstPlacementStatus = AffinePlacement.validate(forward,inverse);
        final AffinePlacementStatus secondPlacementStatus = AffinePlacement.validate(
            new Matrix4x4d().scale(0,1,1),new Matrix4x4d());
        final AffinePlacementStatus thirdPlacementStatus =
            AffinePlacement.validate(forward,new Matrix4x4d());
        final AffinePlacementStatus fourthPlacementStatus = AffinePlacement.validate(
            new Matrix4x4d().scale(1e-200,1e-200,1),new Matrix4x4d().scale(1e200,1e200,1));
        final AffinePlacementStatus fifthPlacementStatus = AffinePlacement.validate(
            forward.withVal(3,0,1),inverse);
        final AffinePlacementStatus sixthPlacementStatus = AffinePlacement.validate(
            forward.withVal(0,0,Double.POSITIVE_INFINITY),inverse);

        // Assert
        expectEq(AffinePlacementStatus.Valid, firstPlacementStatus);
        expectEq(AffinePlacementStatus.Invalid, secondPlacementStatus);
        expectEq(AffinePlacementStatus.Indeterminate, thirdPlacementStatus);
        expectEq(AffinePlacementStatus.Indeterminate, fourthPlacementStatus);
        expectEq(AffinePlacementStatus.Invalid, fifthPlacementStatus);
        expectEq(AffinePlacementStatus.Invalid, sixthPlacementStatus);
    }

    @Test
    void SceneCrossingsKeepParametersAndInstanceProvenance()
    {
        // 1. Arrange
        SimpleBody body = new SimpleBody();
        Sphere sphere=new Sphere(1);
        body.setGeometry(sphere);
        body.setPosition(new Vector3Dd(3,0,0));
        body.setScale(new Vector3Dd(-2,1,1));
        final Ray ray=Ray.fromAffine(new Vector3Dd(-1,0,0),new Vector3Dd(2,0,0));
        RayCrossingTestCollector result = new RayCrossingTestCollector();

        // Action
        final RayCrossingSupport crossingSupport =
            body.emitRayCrossings(ray,new RayCrossingQuery(0,10),result);

        // Assert
        expectEq(RayCrossingSupport.Supported, crossingSupport);
        expectEq(2, result.roots.size());
        expectDoubleEq(1, result.roots.get(0));
        expectDoubleEq(3, result.roots.get(1));
        expectEq(sphere, result.geometries.get(0));
        expectEq(1, result.instanceCounts.get(0));
        expectEq(RayCrossingKind.Entering, result.kinds.get(0));
        expectEq(RayCrossingKind.Leaving, result.kinds.get(1));
    }

    @Test
    void ExplicitShearDrivesQueriesRenderingAndEditing()
    {
        // 1. Arrange
        SimpleBody body = new SimpleBody();
        Sphere sphere=new Sphere(1);
        body.setGeometry(sphere);
        final Matrix4x4d forward=new Matrix4x4d().translation(3,0,0).multiply(
            Matrix4x4d.identityMatrix().withVal(0,1,0.5)).multiply(new Matrix4x4d().scale(2,1,1));
        final Matrix4x4d inverse=new Matrix4x4d().scale(0.5,1,1).multiply(
            Matrix4x4d.identityMatrix().withVal(0,1,-0.5)).multiply(new Matrix4x4d().translation(-3,0,0));
        final AffinePlacementStatus firstPlacementStatus = body.setAffinePlacement(forward,inverse);
        RaySolidClassification classification = new RaySolidClassification();
        RayHit hit = new RayHit(RayHit.DETAIL_POINT | RayHit.DETAIL_NORMAL, true);

        // Action
        final boolean firstDecomposedPlacementSupported = body.supportsDecomposedPlacement();
        final Ray ray=Ray.fromAffine(forward.multiply(new Vector3Dd(-3,0,0)),
            forward.withoutTranslation().multiply(new Vector3Dd(1,0,0)));
        final RaySolidQueryStatus status =
            body.classifyRay(ray,new RayCrossingQuery(0,10),classification);
        final boolean hitFound = body.doIntersectionFirstHit(ray,hit);
        final GeometryContainment firstContainment =
            body.classifyPoint(forward.multiply(new Vector3Dd()),0);
        final GeometryContainment secondContainment =
            body.classifyPoint(forward.multiply(new Vector3Dd()),0.1);
        final Matrix4x4d before=body.getAffinePlacement();
        final AffinePlacementStatus secondPlacementStatus =
            body.setAffinePlacement(new Matrix4x4d().scale(0,1,1),new Matrix4x4d());

        // Assert
        expectEq(AffinePlacementStatus.Valid, firstPlacementStatus);
        expectFalse(firstDecomposedPlacementSupported);
        expectEq(RaySolidQueryStatus.Supported, status);
        expectEq(2, classification.getBoundaries().size());
        expectNear(2, classification.getBoundaries().get(0).getT(), 1e-12);
        expectTrue(hitFound);
        expectNe(null, hit.getRay());
        expectNear(2, hit.getRay().getT(), 1e-12);
        expectNear(1, hit.getPoint().x(), 1e-12);
        expectNear(-0.8944271909999159, hit.getNormal().x(), 1e-12);
        expectNear(0.4472135954999579, hit.getNormal().y(), 1e-12);
        expectEq(GeometryContainment.Inside, firstContainment);
        expectEq(GeometryContainment.Inside, secondContainment);
        expectEq(AffinePlacementStatus.Invalid, secondPlacementStatus);
        expectTrue(body.getAffinePlacement().epsilonEquals(before,0));

        // Action
        body.setPosition(new Vector3Dd(5,1,0));
        Matrix4x4d[] moved = {new Matrix4x4d()};
        Matrix4x4d[] movedInverse = {new Matrix4x4d()};
        final AffinePlacementStatus thirdPlacementStatus =
            body.queryAffinePlacement(moved,movedInverse);
        body.resetAffinePlacement();
        final boolean secondDecomposedPlacementSupported = body.supportsDecomposedPlacement();

        // Assert
        expectEq(AffinePlacementStatus.Valid, thirdPlacementStatus);
        expectNear(5, moved[0].multiply(new Vector3Dd()).x(), 1e-12);
        expectNear(0, movedInverse[0].multiply(new Vector3Dd(5,1,0)).length(), 1e-12);
        expectTrue(secondDecomposedPlacementSupported);
        expectTrue(body.getAffinePlacement().epsilonEquals(new Matrix4x4d(),0));
    }
}
