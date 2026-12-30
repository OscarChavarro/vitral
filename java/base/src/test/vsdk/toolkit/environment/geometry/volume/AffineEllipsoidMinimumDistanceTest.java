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
import static vsdk.toolkit.GTestAssertions.expectLe;

/**
Port of
`cpp/base/src/test/vsdk/toolkit/environment/geometry/volume/AffineEllipsoidMinimumDistanceTest.cpp`;
each test method has the name of its cpp test.
*/
class AffineEllipsoidMinimumDistanceTest
{
    @Test
    void SceneProducesCertifiedTightDistances()
    {
        // 1. Arrange
        Sphere sphere = new Sphere(1);
        SimpleBody body = new SimpleBody();
        body.setGeometryReference(sphere);
        body.setScale(new Vector3Dd(3,2,1));
        final Vector3Dd[] points = {new Vector3Dd(3.2,0,0),new Vector3Dd(),new Vector3Dd(1,0,0),new Vector3Dd(2.8,0,0)};
        final double[] expected = {0.2,1,Math.sqrt(0.875),0.2};
        final GeometryContainment[] sides = {GeometryContainment.Outside,GeometryContainment.Inside,
            GeometryContainment.Inside,GeometryContainment.Inside};

        for (int i=0;i<4;++i) {
            GeometryContainment[] side = {GeometryContainment.Indeterminate};
            double[] lower = {0};
            double[] upper = {0};

            // Action
            final GeometryDistanceStatus firstDistanceStatus =
                body.encloseMinimumBoundaryDistance(points[i],1e-6,side,lower,upper);

            // Assert
            expectEq(GeometryDistanceStatus.Valid, firstDistanceStatus, "" + i);
            expectEq(sides[i], side[0]);
            expectLe(lower[0], expected[i]+1e-12);
            expectGe(upper[0], expected[i]-1e-12);
            expectLe(upper[0]-lower[0], 1e-6);
        }

        // Action
        final GeometryContainment containment =
            body.classifyPointCertified(new Vector3Dd(1,0,0),Math.sqrt(0.875)+1e-7);

        // Assert
        // The closest point to (1,0,0) is off axis; the radial direction alone
        // cannot produce a witness inside this narrow tolerance band.
        expectEq(GeometryContainment.Boundary, containment);

        // Action
        GeometryContainment[] side = {GeometryContainment.Boundary};
        double[] lower = {17};
        double[] upper = {23};
        final GeometryDistanceStatus secondDistanceStatus =
            body.encloseMinimumBoundaryDistance(new Vector3Dd(3.2,0,0),0,side,lower,upper);
        final GeometryDistanceStatus thirdDistanceStatus =
            body.encloseMinimumBoundaryDistance(new Vector3Dd(3.2,0,0),1e-30,side,lower,upper);

        // Assert
        expectEq(GeometryDistanceStatus.InvalidInput, secondDistanceStatus);
        expectEq(GeometryDistanceStatus.Indeterminate, thirdDistanceStatus);
        expectEq(GeometryContainment.Boundary, side[0]);
        expectDoubleEq(17, lower[0]);
        expectDoubleEq(23, upper[0]);
    }

    @Test
    void ShearedSceneMatchesIndependentReferences()
    {
        // 1. Arrange
        Sphere sphere = new Sphere(1);
        SimpleBody body = new SimpleBody();
        body.setGeometryReference(sphere);
        final Matrix4x4d forward=Matrix4x4d.identityMatrix().withVal(0,0,-2).withVal(0,1,0.5).withVal(1,2,-0.3);
        final Matrix4x4d inverse=Matrix4x4d.identityMatrix().withVal(0,0,-0.5).withVal(0,1,0.25)
            .withVal(0,2,0.075).withVal(1,2,0.3);
        final double[][] samples = {{0.12,0.27,0.31,0.484219147169112},
            {0.65,0.1,-0.2,0.437976391530554},{1.1,0.2,0.3,0.228896833955284},
            {0.1,-1.2,0.5,0.341598824284725},{0.01,0.01,0.01,0.828855732290258},
            {0,0,0,0.84234037196832}};

        // Action
        final AffinePlacementStatus placementStatus = body.setAffinePlacement(forward,inverse);

        // Assert
        expectEq(AffinePlacementStatus.Valid, placementStatus);

        for (int i=0;i<6;++i) {
            // 1. Arrange
            final Vector3Dd local = new Vector3Dd(samples[i][0],samples[i][1],samples[i][2]);
            GeometryContainment[] side = {GeometryContainment.Indeterminate};
            double[] lower = {0};
            double[] upper = {0};

            // Action
            final GeometryDistanceStatus distanceStatus = body.encloseMinimumBoundaryDistance(
                forward.multiply(local),1e-5,side,lower,upper);

            // Assert
            expectEq(GeometryDistanceStatus.Valid, distanceStatus, "" + i);
            expectLe(lower[0], samples[i][3]+1e-9);
            expectGe(upper[0], samples[i][3]-1e-9);
            expectLe(upper[0]-lower[0], 1e-5);
        }
    }

    @Test
    void CertifiedBoundsSurvivePlacementAndRadius()
    {
        // 1. Arrange
        Sphere sphere = new Sphere(2);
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
            {0.1,-1.2,0.5,0.341598824284725},{0,0,0,0.84234037196832}};
        final double[] factors = {0.01,1,100};

        // Action / Assert
        for (int k=0;k<3;++k) {
            final double factor=factors[k];
            final Matrix4x4d forward=new Matrix4x4d().translation(4,-3,2).multiply(rotation)
                .multiply(new Matrix4x4d().scale(factor,factor,factor)).multiply(shape);
            final Matrix4x4d inverse=inverseShape.multiply(new Matrix4x4d().scale(1/factor,1/factor,1/factor))
                .multiply(inverseRotation).multiply(new Matrix4x4d().translation(-4,3,-2));
            expectEq(AffinePlacementStatus.Valid, body.setAffinePlacement(forward,inverse));
            for (int i=0;i<3;++i) {
                final Vector3Dd local = new Vector3Dd(samples[i][0]*2,samples[i][1]*2,samples[i][2]*2);
                GeometryContainment[] side = {GeometryContainment.Indeterminate};
                double[] lower = {0};
                double[] upper = {0};
                expectEq(GeometryDistanceStatus.Valid, body.encloseMinimumBoundaryDistance(
                    forward.multiply(local),1e-5*factor,side,lower,upper), "" + k + ", " + i);
                final double expected=2*factor*samples[i][3];
                expectLe(lower[0], expected+1e-9*factor); expectGe(upper[0], expected-1e-9*factor);
                expectLe(upper[0]-lower[0], 1e-5*factor);
            }
        }
    }

    @Test
    void FailureAndBoundaryDoNotInventResults()
    {
        // 1. Arrange
        Sphere sphere = new Sphere(1);
        SimpleBody body = new SimpleBody();
        body.setGeometryReference(sphere);
        body.setScale(new Vector3Dd(3,2,1));
        GeometryContainment[] side = {GeometryContainment.Inside};
        double[] lower = {17};
        double[] upper = {23};

        // Action
        final GeometryDistanceStatus firstDistanceStatus = body.encloseMinimumBoundaryDistance(
            new Vector3Dd(),Double.NaN,side,lower,upper);

        // Assert
        expectEq(GeometryDistanceStatus.InvalidInput, firstDistanceStatus);
        expectEq(GeometryContainment.Inside, side[0]);
        expectDoubleEq(17, lower[0]);
        expectDoubleEq(23, upper[0]);

        // Action
        final GeometryDistanceStatus secondDistanceStatus = body.encloseMinimumBoundaryDistance(
            new Vector3Dd(3,0,0),1e-8,side,lower,upper);

        // Assert
        expectEq(GeometryDistanceStatus.Valid, secondDistanceStatus);
        expectLe(lower[0], 0);
        expectGe(upper[0], 0);
        expectLe(upper[0], 1e-8);
        expectEq(GeometryContainment.Indeterminate, side[0]);

        // Action
        side[0]=GeometryContainment.Boundary;
        lower[0]=17;
        upper[0]=23;
        // Not ported: the cpp test switches the rounding mode with fesetround and
        // expects the certified queries to refuse it; Java arithmetic is always
        // round-to-nearest, so a directed rounding mode cannot be set.
        body.setScale(new Vector3Dd(0,1,1));
        final GeometryDistanceStatus thirdDistanceStatus = body.encloseMinimumBoundaryDistance(
            new Vector3Dd(),1e-5,side,lower,upper);

        // Assert
        expectEq(GeometryDistanceStatus.InvalidInput, thirdDistanceStatus);
        expectEq(GeometryContainment.Boundary, side[0]);
        expectDoubleEq(17, lower[0]);
        expectDoubleEq(23, upper[0]);
    }

    @Test
    void WrongInverseHintCannotFalsifyBounds()
    {
        // 1. Arrange
        GeometryContainment[] side = {GeometryContainment.Indeterminate};
        double[] lower = {-1};
        double[] upper = {-1};

        // Action
        final GeometryDistanceStatus firstDistanceStatus = AffineEllipsoidMinimumDistance.query(
            new Vector3Dd(3,0,0),1,Matrix4x4d.identityMatrix(),new Matrix4x4d().scale(-1,1,1),
            10,side,lower,upper);

        // Assert
        // The inverse hint is deliberately wrong. It may worsen the witness, but
        // the returned enclosure is calculated from the forward matrix itself.
        expectEq(GeometryDistanceStatus.Valid, firstDistanceStatus);
        expectEq(GeometryContainment.Outside, side[0]);
        expectLe(lower[0], 2);
        expectGe(upper[0], 2);
        expectLe(upper[0]-lower[0], 10);

        // Action
        side[0]=GeometryContainment.Boundary;
        lower[0]=17;
        upper[0]=23;
        final GeometryDistanceStatus secondDistanceStatus = AffineEllipsoidMinimumDistance.query(
            new Vector3Dd(3,0,0),1,Matrix4x4d.identityMatrix(),new Matrix4x4d().scale(-1,1,1),
            1e-6,side,lower,upper);

        // Assert
        expectEq(GeometryDistanceStatus.Indeterminate, secondDistanceStatus);
        expectEq(GeometryContainment.Boundary, side[0]);
        expectDoubleEq(17, lower[0]);
        expectDoubleEq(23, upper[0]);
    }
}
