package vsdk.toolkit.environment.geometry.volume;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.element.GeometryDistanceStatus;
import vsdk.toolkit.environment.scene.AffinePlacementStatus;
import vsdk.toolkit.environment.scene.SimpleBody;

import static vsdk.toolkit.GTestAssertions.expectDoubleEq;
import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectGe;
import static vsdk.toolkit.GTestAssertions.expectGt;
import static vsdk.toolkit.GTestAssertions.expectLe;
import static vsdk.toolkit.GTestAssertions.expectNear;

/**
Port of
`cpp/base/src/test/vsdk/toolkit/environment/geometry/volume/AffineEllipsoidDistanceTest.cpp`;
each test method has the name of its cpp test.
*/
class AffineEllipsoidDistanceTest
{
    @Test
    void OrthogonalAxesCoverExteriorInteriorAndHardCase()
    {
        // 1. Arrange
        final Matrix4x4d forward=new Matrix4x4d().translation(5,-2,3).multiply(new Matrix4x4d().scale(-3,2,1));
        double[] distance = {-1};
        double[] error = {-1};

        // Action
        final GeometryDistanceStatus firstDistanceStatus =
            OrthogonalEllipsoidDistance.query(new Vector3Dd(5,-2,3),1,forward,distance,error);

        // Assert
        expectEq(GeometryDistanceStatus.Valid, firstDistanceStatus);
        expectNear(1, distance[0], 1e-10);

        // Action
        final GeometryDistanceStatus secondDistanceStatus =
            OrthogonalEllipsoidDistance.query(new Vector3Dd(1.8,-2,3),1,forward,distance,error);

        // Assert
        expectEq(GeometryDistanceStatus.Valid, secondDistanceStatus);
        expectNear(0.2, distance[0], 1e-10);

        // Action
        final GeometryDistanceStatus thirdDistanceStatus =
            OrthogonalEllipsoidDistance.query(new Vector3Dd(4,-2,3),1,forward,distance,error);

        // Assert
        expectEq(GeometryDistanceStatus.Valid, thirdDistanceStatus);
        expectNear(Math.sqrt(0.875), distance[0], 1e-10);
        expectGt(error[0], 0);

        // Action
        final Matrix4x4d shear=Matrix4x4d.identityMatrix().withVal(0,1,0.5);
        final GeometryDistanceStatus fourthDistanceStatus =
            OrthogonalEllipsoidDistance.query(new Vector3Dd(),1,shear,distance,error);
        final GeometryDistanceStatus fifthDistanceStatus =
            OrthogonalEllipsoidDistance.query(new Vector3Dd(),0,forward,distance,error);
        final GeometryDistanceStatus sixthDistanceStatus =
            OrthogonalEllipsoidDistance.query(new Vector3Dd(),1,new Matrix4x4d().scale(1e-9,1,1),distance,error);
        // A nonzero column whose squared norm underflows is ill-conditioned,
        // not a proven singular input.
        distance[0]=17;
        error[0]=23;
        final GeometryDistanceStatus seventhDistanceStatus =
            OrthogonalEllipsoidDistance.query(new Vector3Dd(),1,new Matrix4x4d().scale(1e-300,1,1),distance,error);

        // Assert
        expectEq(GeometryDistanceStatus.Unsupported, fourthDistanceStatus);
        expectEq(GeometryDistanceStatus.InvalidInput, fifthDistanceStatus);
        expectEq(GeometryDistanceStatus.Indeterminate, sixthDistanceStatus);
        expectEq(GeometryDistanceStatus.Indeterminate, seventhDistanceStatus);
        expectDoubleEq(17, distance[0]);
        expectDoubleEq(23, error[0]);
    }

    @Test
    void ObliqueNormalOffsetsGiveWorldDistance()
    {
        // 1. Arrange
        final Matrix4x4d forward=new Matrix4x4d().scale(3,2,1);
        final Vector3Dd surface = new Vector3Dd(1.8,1.6,0);
        final Vector3Dd normal=new Vector3Dd(1,2,0).multiply(1/Math.sqrt(5.0));
        double[] distance = {0};
        double[] error = {0};

        // Action
        final GeometryDistanceStatus firstDistanceStatus =
            OrthogonalEllipsoidDistance.query(surface.add(normal.multiply(0.2)),1,forward,distance,error);

        // Assert
        expectEq(GeometryDistanceStatus.Valid, firstDistanceStatus);
        expectNear(0.2, distance[0], 1e-9);

        // Action
        final GeometryDistanceStatus secondDistanceStatus =
            OrthogonalEllipsoidDistance.query(surface.subtract(normal.multiply(0.05)),1,forward,distance,error);

        // Assert
        expectEq(GeometryDistanceStatus.Valid, secondDistanceStatus);
        expectNear(0.05, distance[0], 1e-9);
    }

    @Test
    void DistancesAgreeWithIndependentSurfaceSampling()
    {
        // 1. Arrange
        final Matrix4x4d rotation=Matrix4x4d.identityMatrix().withVal(0,0,0).withVal(0,1,-1)
            .withVal(1,0,1).withVal(1,1,0);
        final Matrix4x4d forward=new Matrix4x4d().translation(4,-3,2).multiply(rotation)
            .multiply(new Matrix4x4d().scale(-3,2,1));
        final Vector3Dd[] localPoints = {new Vector3Dd(),new Vector3Dd(0.1,0.3,0.2),new Vector3Dd(-0.7,0.1,0),
            new Vector3Dd(0.6,0.7,0.1),new Vector3Dd(1.4,0.3,0.5),new Vector3Dd(-0.5,-1.2,0.3)};

        for (int index=0;index<6;++index) {
            final Vector3Dd point=forward.multiply(localPoints[index]);
            double sampled=Double.MAX_VALUE;
            for (int latitude=0;latitude<=180;++latitude) {
                final double theta=Math.PI*latitude/180;
                for (int longitude=0;longitude<360;++longitude) {
                    final double phi=2*Math.PI*longitude/360;
                    final Vector3Dd unit = new Vector3Dd(Math.sin(theta)*Math.cos(phi),
                        Math.sin(theta)*Math.sin(phi),Math.cos(theta));
                    final double candidate=forward.multiply(unit).subtract(point).length();
                    if (candidate<sampled) sampled=candidate;
                }
            }
            double[] distance = {0};
            double[] error = {0};

            // Action
            final GeometryDistanceStatus distanceStatus =
                OrthogonalEllipsoidDistance.query(point,1,forward,distance,error);

            // Assert
            expectEq(GeometryDistanceStatus.Valid, distanceStatus);
            // The Frobenius norm is below 3.75; the two angular half-steps
            // sum to pi/180, so 0.07 bounds the surface sampling error[0].
            expectLe(distance[0], sampled+error[0]);
            expectGe(distance[0], sampled-0.07-error[0]);
        }
    }

    @Test
    void RepeatedAxesRotationRadiusAndFailureAreExplicit()
    {
        // 1. Arrange
        final Matrix4x4d rotation=Matrix4x4d.identityMatrix().withVal(0,0,0).withVal(0,1,-1)
            .withVal(1,0,1).withVal(1,1,0);
        final Matrix4x4d forward=new Matrix4x4d().translation(4,2,-3).multiply(rotation)
            .multiply(new Matrix4x4d().scale(-2,2,1));
        double[] distance = {-1};
        double[] error = {-1};
        final Vector3Dd endpoint=forward.multiply(new Vector3Dd(2,0,0));

        // Action
        final GeometryDistanceStatus firstDistanceStatus =
            OrthogonalEllipsoidDistance.query(new Vector3Dd(4,2,-3),2,forward,distance,error);

        // Assert
        expectEq(GeometryDistanceStatus.Valid, firstDistanceStatus);
        expectNear(2, distance[0], 1e-10);

        // Action
        final GeometryDistanceStatus secondDistanceStatus =
            OrthogonalEllipsoidDistance.query(endpoint,2,forward,distance,error);

        // Assert
        expectEq(GeometryDistanceStatus.Valid, secondDistanceStatus);
        expectNear(0, distance[0], 1e-10);

        // Action
        distance[0]=17;
        error[0]=23;
        final GeometryDistanceStatus thirdDistanceStatus =
            OrthogonalEllipsoidDistance.query(new Vector3Dd(),2,
                Matrix4x4d.identityMatrix().withVal(0,1,0.3),distance,error);

        // Assert
        expectEq(GeometryDistanceStatus.Unsupported, thirdDistanceStatus);
        expectDoubleEq(17, distance[0]);
        expectDoubleEq(23, error[0]);

        // Action
        final GeometryDistanceStatus fourthDistanceStatus =
            OrthogonalEllipsoidDistance.query(new Vector3Dd(Double.NaN,0,0),2,forward,distance,error);
        final GeometryDistanceStatus fifthDistanceStatus =
            OrthogonalEllipsoidDistance.query(new Vector3Dd(),2,new Matrix4x4d().scale(0,1,1),distance,error);

        // Assert
        expectEq(GeometryDistanceStatus.InvalidInput, fourthDistanceStatus);
        expectEq(GeometryDistanceStatus.InvalidInput, fifthDistanceStatus);
        expectDoubleEq(17, distance[0]);
        expectDoubleEq(23, error[0]);
    }

    @Test
    void ShearSupportsExactNormalOffsetsAndCenter()
    {
        // 1. Arrange
        final Matrix4x4d forward=new Matrix4x4d().translation(3,-2,1).multiply(
            Matrix4x4d.identityMatrix().withVal(0,0,2).withVal(0,1,0.5));
        final Vector3Dd surface=forward.multiply(new Vector3Dd(0.6,0.8,0));
        final Vector3Dd n = new Vector3Dd(0.3,0.65,0);
        final Vector3Dd normal=n.multiply(1/n.length());
        double[] distance = {0};
        double[] error = {0};

        // Action
        final GeometryDistanceStatus firstDistanceStatus =
            AffineEllipsoidDistance.query(surface.add(normal.multiply(0.2)),1,forward,distance,error);

        // Assert
        expectEq(GeometryDistanceStatus.Valid, firstDistanceStatus);
        expectNear(0.2, distance[0], 1e-9);

        // Action
        final GeometryDistanceStatus secondDistanceStatus =
            AffineEllipsoidDistance.query(surface.subtract(normal.multiply(0.05)),1,forward,distance,error);

        // Assert
        expectEq(GeometryDistanceStatus.Valid, secondDistanceStatus);
        expectNear(0.05, distance[0], 1e-9);

        // Action
        final GeometryDistanceStatus thirdDistanceStatus =
            AffineEllipsoidDistance.query(new Vector3Dd(3,-2,1),1,forward,distance,error);

        // Assert
        expectEq(GeometryDistanceStatus.Valid, thirdDistanceStatus);
        expectNear(Math.sqrt((5.25-Math.sqrt(11.5625))/2), distance[0], 1e-9);

        // Action
        Vector3Dd[] witness = {new Vector3Dd()};
        final GeometryDistanceStatus fourthDistanceStatus = AffineEllipsoidDistance.queryWithWitness(
            surface.add(normal.multiply(0.2)),1,forward,distance,error,witness);

        // Assert
        expectEq(GeometryDistanceStatus.Valid, fourthDistanceStatus);
        expectNear(0, witness[0].subtract(surface).length(), 1e-9);
    }

    @Test
    void ShearedNearSingularityDoesNotInventDistance()
    {
        // 1. Arrange
        final Matrix4x4d forward=Matrix4x4d.identityMatrix().withVal(0,1,1).withVal(1,1,1e-8);
        double[] distance = {17};
        double[] error = {23};

        // Action
        final GeometryDistanceStatus distanceStatus =
            AffineEllipsoidDistance.query(new Vector3Dd(),1,forward,distance,error);

        // Assert
        expectEq(GeometryDistanceStatus.Indeterminate, distanceStatus);
        expectDoubleEq(17, distance[0]);
        expectDoubleEq(23, error[0]);
    }

    @Test
    void SceneBodyExposesAffineDistanceAndFailures()
    {
        // 1. Arrange
        Sphere sphere = new Sphere(1);
        SimpleBody body = new SimpleBody();
        body.setGeometryReference(sphere);
        final Matrix4x4d forward=new Matrix4x4d().translation(3,-2,1).multiply(
            Matrix4x4d.identityMatrix().withVal(0,0,2).withVal(0,1,0.5));
        final Matrix4x4d inverse=Matrix4x4d.identityMatrix().withVal(0,0,0.5).withVal(0,1,-0.25)
            .multiply(new Matrix4x4d().translation(-3,2,-1));
        final AffinePlacementStatus placementStatus = body.setAffinePlacement(forward,inverse);
        final Vector3Dd n = new Vector3Dd(0.3,0.65,0);
        final Vector3Dd point=forward.multiply(new Vector3Dd(0.6,0.8,0)).add(n.multiply(0.2/n.length()));
        double[] distance = {0};
        double[] error = {0};
        Box box = new Box(1,1,1);

        // Action
        final GeometryDistanceStatus firstDistanceStatus =
            body.estimateBoundaryDistance(point,distance,error);
        body.setGeometryReference(box);

        // Assert
        expectEq(AffinePlacementStatus.Valid, placementStatus);
        expectEq(GeometryDistanceStatus.Valid, firstDistanceStatus);
        expectNear(0.2, distance[0], 1e-9);
        expectGt(error[0], 0);

        // Action
        distance[0]=17;
        error[0]=23;
        final GeometryDistanceStatus secondDistanceStatus =
            body.estimateBoundaryDistance(point,distance,error);
        final GeometryDistanceStatus thirdDistanceStatus =
            body.estimateBoundaryDistance(new Vector3Dd(Double.NaN,0,0),distance,error);
        body.setGeometryReference(sphere);
        body.resetAffinePlacement();
        body.setScale(new Vector3Dd(0,1,1));
        final GeometryDistanceStatus fourthDistanceStatus =
            body.estimateBoundaryDistance(point,distance,error);
        body.setScale(new Vector3Dd(1e-12,1,1));
        final GeometryDistanceStatus fifthDistanceStatus =
            body.estimateBoundaryDistance(point,distance,error);

        // Assert
        expectEq(GeometryDistanceStatus.Unsupported, secondDistanceStatus);
        expectDoubleEq(17, distance[0]);
        expectDoubleEq(23, error[0]);
        expectEq(GeometryDistanceStatus.InvalidInput, thirdDistanceStatus);
        expectEq(GeometryDistanceStatus.InvalidInput, fourthDistanceStatus);
        expectEq(GeometryDistanceStatus.Indeterminate, fifthDistanceStatus);
        expectDoubleEq(17, distance[0]);
        expectDoubleEq(23, error[0]);
    }

    @Test
    void ShearedDistanceAgreesWithIndependentSurfaceSampling()
    {
        // 1. Arrange
        final Matrix4x4d forward=new Matrix4x4d().translation(1,-3,2).multiply(
            Matrix4x4d.identityMatrix().withVal(0,0,-2).withVal(0,1,0.5).withVal(1,2,-0.3));
        final Vector3Dd[] samples = {new Vector3Dd(),new Vector3Dd(0.1,0.3,0.2),new Vector3Dd(-0.7,0.1,0),
            new Vector3Dd(0.6,0.7,0.1),new Vector3Dd(1.4,0.3,0.5),new Vector3Dd(-0.5,-1.2,0.3)};

        for (int index=0;index<6;++index) {
            final Vector3Dd point=forward.multiply(samples[index]);
            double sampled=Double.MAX_VALUE;
            for (int latitude=0;latitude<=180;++latitude) {
                final double theta=Math.PI*latitude/180;
                for (int longitude=0;longitude<360;++longitude) {
                    final double phi=2*Math.PI*longitude/360;
                    final Vector3Dd unit = new Vector3Dd(Math.sin(theta)*Math.cos(phi),
                        Math.sin(theta)*Math.sin(phi),Math.cos(theta));
                    final double candidate=forward.multiply(unit).subtract(point).length();
                    if (candidate<sampled) sampled=candidate;
                }
            }
            double[] distance = {0};
            double[] error = {0};

            // Action
            final GeometryDistanceStatus distanceStatus =
                AffineEllipsoidDistance.query(point,1,forward,distance,error);

            // Assert
            expectEq(GeometryDistanceStatus.Valid, distanceStatus);
            // ||A||_F < 2.6 and the sum of angular half-steps is pi/180.
            expectLe(distance[0], sampled+error[0]);
            expectGe(distance[0], sampled-0.05-error[0]);
        }
    }

    @Test
    void ShearedDistanceMatchesIndependentConstrainedMinimization()
    {
        // 1. Arrange
        final Matrix4x4d forward=Matrix4x4d.identityMatrix().withVal(0,0,-2)
            .withVal(0,1,0.5).withVal(1,2,-0.3);
        // Generated by generate_ellipsoid_distance_reference.py: independent
        // constrained SLSQP with eight surface seeds, keeping the smallest value.
        final double[][] samples = {
            {0.12,0.27,0.31,0.484219147169112},{0.65,0.1,-0.2,0.437976391530554},
            {0.21,-0.72,0.35,0.200937270429387},{0.35,0.55,0.15,0.293307568130137},
            {1.1,0.2,0.3,0.228896833955284},{-1.1,0.8,0.4,0.717026711154501},
            {0.1,-1.2,0.5,0.341598824284725},{0.3,0.2,1.5,0.529526975338513},
            {-0.9,-0.4,-0.3,0.0336629761551959},{0.01,0.01,0.01,0.828855732290258},
            {0,0,0,0.84234037196832},{1.5,-1.4,0.9,2.19701576003708}
        };

        for (int i=0;i<12;++i) {
            final Vector3Dd point=forward.multiply(new Vector3Dd(samples[i][0],samples[i][1],samples[i][2]));
            double[] distance = {0};
            double[] error = {0};

            // Action
            final GeometryDistanceStatus distanceStatus =
                AffineEllipsoidDistance.query(point,1,forward,distance,error);

            // Assert
            expectEq(GeometryDistanceStatus.Valid, distanceStatus, "" + i);
            expectNear(samples[i][3], distance[0], 5e-7, "" + i);
            expectLe(Math.abs(samples[i][3]-distance[0]), error[0]+5e-12, "" + i);
        }
    }

    @Test
    void NumericalReferenceSurvivesRotationTranslationAndScale()
    {
        // 1. Arrange
        final Matrix4x4d rotation=Matrix4x4d.identityMatrix().withVal(0,0,0).withVal(0,1,-1)
            .withVal(1,0,1).withVal(1,1,0);
        final Matrix4x4d shape=Matrix4x4d.identityMatrix().withVal(0,0,-2)
            .withVal(0,1,0.5).withVal(1,2,-0.3);
        final double[][] samples = {{0.12,0.27,0.31,0.484219147169112},
            {0.1,-1.2,0.5,0.341598824284725},{0.01,0.01,0.01,0.828855732290258},
            {-0.9,-0.4,-0.3,0.0336629761551959}};
        final double[] factors = {0.01,1,100};

        for (int k=0;k<3;++k) {
            final double factor=factors[k];
            final Matrix4x4d forward=new Matrix4x4d().translation(4,-3,2).multiply(rotation)
                .multiply(new Matrix4x4d().scale(factor,factor,factor)).multiply(shape);

            for (int i=0;i<4;++i) {
                final Vector3Dd point=forward.multiply(new Vector3Dd(samples[i][0],samples[i][1],samples[i][2]));
                double[] distance = {0};
                double[] error = {0};

                // Action
                final GeometryDistanceStatus distanceStatus =
                    AffineEllipsoidDistance.query(point,1,forward,distance,error);

                // Assert
                expectEq(GeometryDistanceStatus.Valid, distanceStatus, "" + k + ", " + i);
                expectNear(samples[i][3]*factor, distance[0], 5e-7*factor, "" + k + ", " + i);
            }
        }
    }
}
