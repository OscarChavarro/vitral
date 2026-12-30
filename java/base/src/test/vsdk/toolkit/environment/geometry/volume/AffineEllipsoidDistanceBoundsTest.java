package vsdk.toolkit.environment.geometry.volume;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.element.GeometryContainment;
import vsdk.toolkit.environment.geometry.element.GeometryDistanceStatus;
import vsdk.toolkit.environment.scene.AffinePlacementStatus;
import vsdk.toolkit.environment.scene.SimpleBody;

import static vsdk.toolkit.GTestAssertions.expectDoubleEq;
import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectGe;
import static vsdk.toolkit.GTestAssertions.expectGt;
import static vsdk.toolkit.GTestAssertions.expectLe;
import static vsdk.toolkit.GTestAssertions.expectNear;
import static vsdk.toolkit.GTestAssertions.expectTrue;

/**
Port of
`cpp/base/src/test/vsdk/toolkit/environment/geometry/volume/AffineEllipsoidDistanceBoundsTest.cpp`;
each test method has the name of its cpp test.
*/
class AffineEllipsoidDistanceBoundsTest
{
    @Test
    void AxisAndShearEncloseKnownDistances()
    {
        // 1. Arrange
        double[] lower = {-1};
        double[] upper = {-1};
        GeometryContainment[] side = {GeometryContainment.Indeterminate};
        final Matrix4x4d identity=Matrix4x4d.identityMatrix();

        // Action
        final GeometryDistanceStatus firstDistanceStatus = AffineEllipsoidDistanceBounds.query(
            new Vector3Dd(3,0,0),1,identity,new Vector3Dd(1,0,0),side,lower,upper);

        // Assert
        expectEq(GeometryDistanceStatus.Valid, firstDistanceStatus);
        expectEq(GeometryContainment.Outside, side[0]);
        expectLe(lower[0], 2);
        expectGe(upper[0], 2);
        expectNear(2, lower[0], 1e-12);
        expectNear(2, upper[0], 1e-12);

        // Action
        final GeometryDistanceStatus secondDistanceStatus = AffineEllipsoidDistanceBounds.query(
            new Vector3Dd(),1,identity,new Vector3Dd(0,1,0),side,lower,upper);

        // Assert
        expectEq(GeometryDistanceStatus.Valid, secondDistanceStatus);
        expectEq(GeometryContainment.Inside, side[0]);
        expectGt(lower[0], 0);
        expectLe(lower[0], 1);
        expectGe(upper[0], 1);
        expectNear(1, upper[0], 1e-12);

        // Action
        final Matrix4x4d shear=new Matrix4x4d().translation(3,-2,1).multiply(
            Matrix4x4d.identityMatrix().withVal(0,0,2).withVal(0,1,0.5));
        final Vector3Dd seed = new Vector3Dd(0.6,0.8,0);
        final Vector3Dd normal = new Vector3Dd(0.3,0.65,0);
        final Vector3Dd point=shear.multiply(seed).add(normal.multiply(0.2/normal.length()));
        final GeometryDistanceStatus thirdDistanceStatus =
            AffineEllipsoidDistanceBounds.query(point,1,shear,seed,side,lower,upper);

        // Assert
        expectEq(GeometryDistanceStatus.Valid, thirdDistanceStatus);
        expectEq(GeometryContainment.Outside, side[0]);
        expectLe(lower[0], 0.2+1e-12);
        expectGe(upper[0], 0.2-1e-12);
        expectNear(0.2, upper[0], 1e-10);
    }

    @Test
    void InvalidUncertainAndRoundingModeKeepOutputs()
    {
        // 1. Arrange
        double[] lower = {17};
        double[] upper = {23};
        GeometryContainment[] side = {GeometryContainment.Boundary};
        final Matrix4x4d ill=Matrix4x4d.identityMatrix().withVal(0,1,1).withVal(1,1,1e-18);

        // Action
        final GeometryDistanceStatus firstDistanceStatus = AffineEllipsoidDistanceBounds.query(
            new Vector3Dd(),1,new Matrix4x4d().scale(0,1,1),new Vector3Dd(1,0,0),side,lower,upper);
        final GeometryDistanceStatus secondDistanceStatus = AffineEllipsoidDistanceBounds.query(
            new Vector3Dd(),1,new Matrix4x4d(),new Vector3Dd(),side,lower,upper);

        // Assert
        expectEq(GeometryDistanceStatus.InvalidInput, firstDistanceStatus);
        expectEq(GeometryDistanceStatus.InvalidInput, secondDistanceStatus);
        expectDoubleEq(17, lower[0]);
        expectDoubleEq(23, upper[0]);
        expectEq(GeometryContainment.Boundary, side[0]);

        // Action
        final GeometryDistanceStatus status=AffineEllipsoidDistanceBounds.query(
            new Vector3Dd(2,0,0),1,ill,new Vector3Dd(1,0,0),side,lower,upper);

        // Assert
        expectTrue(status==GeometryDistanceStatus.Indeterminate || status==GeometryDistanceStatus.Valid);
        if (status==GeometryDistanceStatus.Indeterminate) { expectDoubleEq(17, lower[0]); expectDoubleEq(23, upper[0]); }
        if (status==GeometryDistanceStatus.Valid) {
            final double distance=2-Math.sqrt(2.0);
            expectLe(lower[0], distance+1e-12); expectGe(upper[0], distance-1e-12);
        }
        // Not ported: the cpp test switches the rounding mode with fesetround and
        // expects the certified queries to refuse it; Java arithmetic is always
        // round-to-nearest, so a directed rounding mode cannot be set.
    }

    @Test
    void SceneExposesCertifiedEnclosuresAndContainment()
    {
        // 1. Arrange
        Sphere sphere = new Sphere(1);
        SimpleBody body = new SimpleBody();
        body.setGeometryReference(sphere);
        body.setScale(new Vector3Dd(3,2,1));
        GeometryContainment[] side = {GeometryContainment.Indeterminate};
        double[] lower = {0};
        double[] upper = {0};
        Box box = new Box(1,1,1);

        // Action
        final GeometryDistanceStatus distanceStatus = body.encloseBoundaryDistance(
            new Vector3Dd(3.2,0,0),new Vector3Dd(1,0,0),side,lower,upper);
        final GeometryContainment firstContainment = body.classifyPointCertified(new Vector3Dd(),0.1);
        final GeometryContainment secondContainment =
            body.classifyPointCertified(new Vector3Dd(2.8,0,0),0.14);
        final GeometryContainment thirdContainment =
            body.classifyPointCertified(new Vector3Dd(3.2,0,0),0.1);
        final GeometryContainment fourthContainment =
            body.classifyPointCertified(new Vector3Dd(3.05,0,0),0.1);
        final GeometryContainment fifthContainment =
            body.classifyPointCertified(new Vector3Dd(3.1,0,0),0.1);
        final GeometryContainment sixthContainment = body.classifyPointCertified(new Vector3Dd(),-1);

        // Assert
        expectEq(GeometryDistanceStatus.Valid, distanceStatus);
        expectEq(GeometryContainment.Outside, side[0]);
        expectLe(lower[0], 0.2+1e-14);
        expectGe(upper[0], 0.2-1e-14);
        expectEq(GeometryContainment.Inside, firstContainment);
        // World distance is 0.2; the plain inverse-norm bound is below 0.14.
        expectEq(GeometryContainment.Inside, secondContainment);
        expectEq(GeometryContainment.Outside, thirdContainment);
        expectEq(GeometryContainment.Boundary, fourthContainment);
        expectEq(GeometryContainment.Indeterminate, fifthContainment);
        expectEq(GeometryContainment.InvalidInput, sixthContainment);

        // Action
        body.setGeometryReference(box);
        final GeometryContainment seventhContainment = body.classifyPointCertified(new Vector3Dd(),0.1);

        // Assert
        expectEq(GeometryContainment.Inside, seventhContainment);

        // Action
        Cone cone = new Cone(1,1,1);
        body.setGeometryReference(cone);
        final GeometryContainment eighthContainment = body.classifyPointCertified(new Vector3Dd(),0.1);

        // Assert
        expectEq(GeometryContainment.Unsupported, eighthContainment);
    }

    @Test
    void IndependentReferencesStayInsideCertifiedBounds()
    {
        // 1. Arrange
        Sphere sphere = new Sphere(1);
        SimpleBody body = new SimpleBody();
        body.setGeometryReference(sphere);
        final Matrix4x4d rotation=Matrix4x4d.identityMatrix().withVal(0,0,0).withVal(0,1,-1)
            .withVal(1,0,1).withVal(1,1,0);
        final Matrix4x4d inverseRotation=Matrix4x4d.identityMatrix().withVal(0,0,0).withVal(0,1,1)
            .withVal(1,0,-1).withVal(1,1,0);
        final Matrix4x4d shape=Matrix4x4d.identityMatrix().withVal(0,0,-2).withVal(0,1,0.5).withVal(1,2,-0.3);
        final Matrix4x4d inverseShape=Matrix4x4d.identityMatrix().withVal(0,0,-0.5)
            .withVal(0,1,0.25).withVal(0,2,0.075).withVal(1,2,0.3);
        final double[][] samples = {{0.12,0.27,0.31,0.484219147169112},
            {0.65,0.1,-0.2,0.437976391530554},{1.1,0.2,0.3,0.228896833955284},
            {0.1,-1.2,0.5,0.341598824284725},{-0.9,-0.4,-0.3,0.0336629761551959},
            {0,0,0,0.84234037196832}};
        final double[] factors = {0.01,1,100};
        int definite=0;

        // Action / Assert
        for (int k=0;k<3;++k) {
            final double factor=factors[k];
            final Matrix4x4d forward=new Matrix4x4d().translation(4,-3,2).multiply(rotation)
                .multiply(new Matrix4x4d().scale(factor,factor,factor)).multiply(shape);
            final Matrix4x4d inverse=inverseShape.multiply(new Matrix4x4d().scale(1/factor,1/factor,1/factor))
                .multiply(inverseRotation).multiply(new Matrix4x4d().translation(-4,3,-2));
            expectEq(AffinePlacementStatus.Valid, body.setAffinePlacement(forward,inverse));
            for (int index=0;index<6;++index) {
                final Vector3Dd local = new Vector3Dd(samples[index][0],samples[index][1],samples[index][2]);
                final Vector3Dd point=forward.multiply(local);
                final Vector3Dd seed=local.dotProduct(local)>0 ? local : new Vector3Dd(1,0,0);
                GeometryContainment[] side = {GeometryContainment.Indeterminate};
                double[] lower = {0};
                double[] upper = {0};
                expectEq(GeometryDistanceStatus.Valid, body.encloseBoundaryDistance(point,seed,side,lower,upper), "" + k + ", " + index);
                final double reference=samples[index][3]*factor;
                expectLe(lower[0], reference+1e-9*factor, "" + k + ", " + index);
                expectGe(upper[0], reference-1e-9*factor, "" + k + ", " + index);
                final GeometryContainment expected=local.dotProduct(local)<1
                    ? GeometryContainment.Inside : GeometryContainment.Outside;
                expectTrue(side[0]==expected || side[0]==GeometryContainment.Indeterminate);
                final double nearTolerance=reference+1e-4*factor;
                final GeometryContainment near=body.classifyPointCertified(point,nearTolerance);
                expectTrue(near==GeometryContainment.Boundary || near==GeometryContainment.Indeterminate);
                expectEq(near, body.classifyPoint(point,nearTolerance));
                final double farTolerance=reference*0.25;
                final GeometryContainment far=body.classifyPointCertified(point,farTolerance);
                expectTrue(far==expected || far==GeometryContainment.Indeterminate);
                expectEq(far, body.classifyPoint(point,farTolerance));
                if (near==GeometryContainment.Boundary) ++definite;
                if (far==expected) ++definite;
            }
        }

        // Assert
        expectEq(36, definite);
    }

    @Test
    void DiverseAffineFixturesEncloseIndependentDistances()
    {
        // 1. Arrange
        Sphere sphere = new Sphere(1);
        SimpleBody body = new SimpleBody();
        body.setGeometryReference(sphere);
        final Matrix4x4d[] matrices = {
            Matrix4x4d.identityMatrix().withVal(0,1,0.9).withVal(0,2,0.2).withVal(1,2,0.6),
            Matrix4x4d.identityMatrix().withVal(0,0,0.2).withVal(1,1,3).withVal(1,2,0.4),
            Matrix4x4d.identityMatrix().withVal(0,1,0.8).withVal(0,2,0.4).withVal(1,0,0.3)
                .withVal(1,2,-0.2).withVal(2,0,0.1).withVal(2,1,0.5).withVal(2,2,1.2)
        };
        final Vector3Dd[] points = {new Vector3Dd(),new Vector3Dd(0.1,0.3,-0.2),new Vector3Dd(0.6,-0.2,0.1),
            new Vector3Dd(0.3,0.6,0.2),new Vector3Dd(1.2,0.3,-0.1),new Vector3Dd(-0.4,-1.1,0.6),
            new Vector3Dd(0.2,0.1,1.4),new Vector3Dd(-0.9,0.3,-0.4)};
        // Generated independently by generate_certified_bounds_reference.py.
        final double[][] expected = {
            {0.578406438716408,0.436864249515077,0.21684579558424,0.342292911715945,
             0.222512940034161,0.318320672587438,0.453659506464624,0.0181298663812327},
            {0.2,0.166279867729029,0.0749031414139726,0.0947459615938375,
             0.0502305824969421,0.439324293232699,0.413291190037398,0.00675839616866524},
            {0.526534747238471,0.427659995509968,0.195778365340438,0.309070492537248,
             0.199911925624104,0.356476528572591,0.522022480951273,0.0172612127525319}
        };
        int verifiedSides=0,definite=0;

        // Action / Assert
        for (int matrix=0;matrix<3;++matrix) {
          expectEq(AffinePlacementStatus.Valid, body.setAffinePlacement(matrices[matrix],matrices[matrix].inverse()));
          for (int index=0;index<8;++index) {
            final Vector3Dd point=matrices[matrix].multiply(points[index]);
            final Vector3Dd seed=points[index].dotProduct(points[index])>0 ? points[index] : new Vector3Dd(1,0,0);
            final GeometryContainment expectedSide=points[index].dotProduct(points[index])<1
                ? GeometryContainment.Inside : GeometryContainment.Outside;
            GeometryContainment[] side = {GeometryContainment.Indeterminate};
            double[] lower = {0};
            double[] upper = {0};
            expectEq(GeometryDistanceStatus.Valid, AffineEllipsoidDistanceBounds.query(
                point,1,matrices[matrix],seed,side,lower,upper), "" + matrix + ", " + index);
            expectLe(lower[0], expected[matrix][index]+1e-8, "" + matrix + ", " + index);
            expectGe(upper[0], expected[matrix][index]-1e-8, "" + matrix + ", " + index);
            expectTrue(side[0]==expectedSide || side[0]==GeometryContainment.Indeterminate);
            if (side[0]==expectedSide) ++verifiedSides;
            final GeometryContainment near=body.classifyPointCertified(point,expected[matrix][index]+1e-4);
            expectTrue(near==GeometryContainment.Boundary || near==GeometryContainment.Indeterminate);
            if (near==GeometryContainment.Boundary) ++definite;
            final GeometryContainment far=body.classifyPointCertified(point,expected[matrix][index]*0.25);
            expectTrue(far==expectedSide || far==GeometryContainment.Indeterminate);
            if (far==expectedSide) ++definite;
            GeometryContainment[] minimumSide = {GeometryContainment.Indeterminate};
            double[] minimumLower = {0};
            double[] minimumUpper = {0};
            expectEq(GeometryDistanceStatus.Valid, body.encloseMinimumBoundaryDistance(
                point,1e-5,minimumSide,minimumLower,minimumUpper), "" + matrix + ", " + index);
            expectLe(minimumLower[0], expected[matrix][index]+1e-8, "" + matrix + ", " + index);
            expectGe(minimumUpper[0], expected[matrix][index]-1e-8, "" + matrix + ", " + index);
            expectLe(minimumUpper[0]-minimumLower[0], 1e-5);
          }
        }

        // Assert
        expectGe(verifiedSides, 20);
        expectEq(48, definite);
    }

    @Test
    void NonUnitRadiusAndShearUseWorldTolerance()
    {
        // 1. Arrange
        Sphere sphere = new Sphere(2);
        SimpleBody body = new SimpleBody();
        body.setGeometryReference(sphere);
        final Matrix4x4d forward=new Matrix4x4d().translation(3,-2,1).multiply(
            Matrix4x4d.identityMatrix().withVal(0,0,2).withVal(0,1,0.5));
        final Matrix4x4d inverse=Matrix4x4d.identityMatrix().withVal(0,0,0.5).withVal(0,1,-0.25)
            .multiply(new Matrix4x4d().translation(-3,2,-1));
        final AffinePlacementStatus placementStatus = body.setAffinePlacement(forward,inverse);
        final Vector3Dd source = new Vector3Dd(0.6,0.8,0);
        final Vector3Dd normal = new Vector3Dd(0.3,0.65,0);
        final Vector3Dd point=forward.multiply(source.multiply(2)).add(normal.multiply(0.2/normal.length()));
        GeometryContainment[] side = {GeometryContainment.Indeterminate};
        double[] lower = {0};
        double[] upper = {0};

        // Action
        final GeometryDistanceStatus distanceStatus =
            body.encloseBoundaryDistance(point,source,side,lower,upper);
        final GeometryContainment firstContainment = body.classifyPointCertified(point,0.1);
        final GeometryContainment secondContainment = body.classifyPointCertified(point,0.3);
        final GeometryContainment thirdContainment =
            body.classifyPointCertified(new Vector3Dd(3,-2,1),0.1);

        // Assert
        expectEq(AffinePlacementStatus.Valid, placementStatus);
        expectEq(GeometryDistanceStatus.Valid, distanceStatus);
        expectEq(GeometryContainment.Outside, side[0]);
        expectLe(lower[0], 0.2+1e-12);
        expectGe(upper[0], 0.2-1e-12);
        expectEq(GeometryContainment.Outside, firstContainment);
        expectEq(GeometryContainment.Boundary, secondContainment);
        expectEq(GeometryContainment.Inside, thirdContainment);
    }
}
