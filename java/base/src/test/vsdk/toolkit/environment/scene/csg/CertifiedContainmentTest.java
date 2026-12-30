package vsdk.toolkit.environment.scene.csg;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.Geometry;
import vsdk.toolkit.environment.geometry.element.GeometryContainment;
import vsdk.toolkit.environment.geometry.volume.Box;
import vsdk.toolkit.environment.geometry.volume.PlanarHalfSpace;
import vsdk.toolkit.environment.geometry.volume.QuadricSurface;
import vsdk.toolkit.environment.scene.AffinePlacementStatus;
import vsdk.toolkit.environment.scene.SimpleBody;

import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectGt;
import static vsdk.toolkit.GTestAssertions.expectNe;
import static vsdk.toolkit.GTestAssertions.expectTrue;

/**
Port of
`cpp/base/src/test/vsdk/toolkit/environment/scene/csg/CertifiedContainmentTest.cpp`;
each test method has the name of its cpp test.
*/
class CertifiedContainmentTest
{
    // The cpp sampler evaluates in x87 `long double`; Java has no extended
    // type, so the signs are evaluated in binary64 (see the port report).
    private static class CertifiedContainmentSampler {
        // Signs of the local implicit description at ball samples: -1 inside, +1 outside.
        static double boxValue(final double[] p) {
            double value = -1e300;
            for (int i = 0; i < 3; ++i) {
                final double d = Math.abs(p[i]) - 1.0;
                if (d > value) value = d;
            }
            return value;
        }
        static double halfSpaceValue(final double[] p) { return p[0] + 2.0*p[1] - p[2] - 0.5; }
        static double ellipsoidValue(final double[] p) {
            return 0.25*p[0]*p[0] + p[1]*p[1] + p[2]*p[2] + 0.5*p[0]*p[1] - 1.0;
        }
        static double value(int family, final double[] p) {
            return family == 0 ? boxValue(p) : family == 1 ? halfSpaceValue(p) : ellipsoidValue(p);
        }
        static void local(final Matrix4x4d inverse, final Vector3Dd world, double[] out) {
            for (int i = 0; i < 3; ++i) {
                out[i] = inverse.get(i,3);
                out[i] += inverse.get(i,0)*world.x() + inverse.get(i,1)*world.y() +
                    inverse.get(i,2)*world.z();
            }
        }
        // Returns -1/+1 when every sample has that sign, 0 when both appear.
        static int sampleSign(int family, final Matrix4x4d inverse, final Vector3Dd centre, double radius) {
            boolean negative = false, positive = false;
            final int count = 96;
            for (int shell = 0; shell <= 2; ++shell) {
                final double r = radius * shell / 2.0;
                for (int k = 0; k < count; ++k) {
                    final double z = 1.0 - (2.0*k + 1.0)/count;
                    final double ring = Math.sqrt(1.0 - z*z);
                    final double angle = 2.399963229728653 * k;
                    final Vector3Dd q = centre.add(new Vector3Dd(ring*Math.cos(angle), ring*Math.sin(angle), z).multiply(r));
                    double[] p = new double[3];
                    local(inverse, q, p);
                    final double v = value(family, p);
                    if (v < 0) negative = true;
                    if (v > 0) positive = true;
                    if (shell == 0) break;
                }
            }
            return negative && positive ? 0 : negative ? -1 : 1;
        }
    }

/*
Certified containment for the basic solid families (stage F-1). Expected
results come from independent closed-form distances; placed cases are also
checked for soundness by sampling the world tolerance ball in long double.
*/

    @Test
    void BoxUsesEuclideanDistanceToItsBoundary()
    {
        // 1. Arrange
        Box box = new Box(new Vector3Dd(-1,-1,-1), new Vector3Dd(1,1,1));

        // Action
        GeometryContainment firstContainment = box.classifyPointCertified(new Vector3Dd(0,0,0), 0.5);
        GeometryContainment secondContainment =
            box.classifyPointCertified(new Vector3Dd(0.95,0,0), 0.1);
        GeometryContainment thirdContainment = box.classifyPointCertified(new Vector3Dd(1.05,0,0), 0.1);
        GeometryContainment fourthContainment = box.classifyPointCertified(new Vector3Dd(1.2,0,0), 0.1);
        GeometryContainment fifthContainment =
            box.classifyPointCertified(new Vector3Dd(1.06,1.06,0), 0.1);
        GeometryContainment sixthContainment =
            box.classifyPointCertified(new Vector3Dd(1.08,1.08,0), 0.1);
        GeometryContainment seventhContainment = box.classifyPointCertified(new Vector3Dd(1,0.5,0), 0);
        GeometryContainment eighthContainment = box.classifyPointCertified(new Vector3Dd(0.5,0.5,0), 0);
        GeometryContainment ninthContainment = box.classifyPointCertified(new Vector3Dd(0,0,0), -1);
        GeometryContainment tenthContainment = box.classifyPoint(new Vector3Dd(1.08,1.08,0), 0.1);

        // Assert
        expectEq(GeometryContainment.Inside, firstContainment);
        expectEq(GeometryContainment.Boundary, secondContainment);
        expectEq(GeometryContainment.Boundary, thirdContainment);
        expectEq(GeometryContainment.Outside, fourthContainment);
        // Corner region: distance sqrt(2)*0.06 = 0.0849 and sqrt(2)*0.08 = 0.1131.
        expectEq(GeometryContainment.Boundary, fifthContainment);
        expectEq(GeometryContainment.Outside, sixthContainment);
        // A point exactly on a face is a boundary at zero tolerance.
        expectEq(GeometryContainment.Boundary, seventhContainment);
        expectEq(GeometryContainment.Inside, eighthContainment);
        expectEq(GeometryContainment.InvalidInput, ninthContainment);
        // The plain query delegates to the same certificate for positive tolerance.
        expectEq(GeometryContainment.Outside, tenthContainment);
    }

    @Test
    void HalfSpaceNormalizesItsCoefficients()
    {
        // 1. Arrange
        PlanarHalfSpace half = new PlanarHalfSpace(2,0,0,-2);  // x <= 1
        PlanarHalfSpace oblique = new PlanarHalfSpace(1,1,0,0);  // distance (x+y)/sqrt(2)

        // Action
        GeometryContainment firstContainment = half.classifyPointCertified(new Vector3Dd(0.8,5,5), 0.1);
        GeometryContainment secondContainment =
            half.classifyPointCertified(new Vector3Dd(1.05,0,0), 0.1);
        GeometryContainment thirdContainment =
            half.classifyPointCertified(new Vector3Dd(0.95,0,0), 0.1);
        GeometryContainment fourthContainment =
            half.classifyPointCertified(new Vector3Dd(1.2,0,0), 0.1);
        GeometryContainment fifthContainment =
            oblique.classifyPointCertified(new Vector3Dd(0.1,0,0), 0.1);
        GeometryContainment sixthContainment =
            oblique.classifyPointCertified(new Vector3Dd(0.1,0.1,0), 0.1);
        GeometryContainment seventhContainment =
            new PlanarHalfSpace(0,0,0,1).classifyPointCertified(new Vector3Dd(), 0.1);

        // Assert
        expectEq(GeometryContainment.Inside, firstContainment);
        expectEq(GeometryContainment.Boundary, secondContainment);
        expectEq(GeometryContainment.Boundary, thirdContainment);
        expectEq(GeometryContainment.Outside, fourthContainment);
        expectEq(GeometryContainment.Boundary, fifthContainment);
        expectEq(GeometryContainment.Outside, sixthContainment);
        expectEq(GeometryContainment.InvalidInput, seventhContainment);
    }

    @Test
    void QuadricProvesSidesAndSignChangesOnly()
    {
        // 1. Arrange
        // x^2/4 + y^2 + z^2 <= 1: semi-axes 2, 1, 1.
        QuadricSurface ellipsoid = new QuadricSurface(new Vector3Dd(0.25,1,1), new Vector3Dd(), new Vector3Dd(), -1);
        // A saddle with a mixed term: xy <= 1.
        QuadricSurface saddle = new QuadricSurface(new Vector3Dd(), new Vector3Dd(1,0,0), new Vector3Dd(), -1);
        // A tangent-only contact (x^2 <= 0) has no sign change and is not claimed.
        QuadricSurface slab = new QuadricSurface(new Vector3Dd(1,0,0), new Vector3Dd(), new Vector3Dd(), 0);

        // Action
        GeometryContainment firstContainment = ellipsoid.classifyPointCertified(new Vector3Dd(), 0.5);
        GeometryContainment secondContainment =
            ellipsoid.classifyPointCertified(new Vector3Dd(2.05,0,0), 0.1);
        GeometryContainment thirdContainment =
            ellipsoid.classifyPointCertified(new Vector3Dd(0,0.95,0), 0.1);
        GeometryContainment fourthContainment =
            ellipsoid.classifyPointCertified(new Vector3Dd(2.3,0,0), 0.1);
        GeometryContainment fifthContainment =
            ellipsoid.classifyPointCertified(new Vector3Dd(0,1.5,0), 0.1);
        GeometryContainment sixthContainment =
            ellipsoid.classifyPointCertified(new Vector3Dd(1.9,0,0), 0);
        GeometryContainment seventhContainment =
            ellipsoid.classifyPointCertified(new Vector3Dd(2,0,0), 0);
        GeometryContainment eighthContainment =
            saddle.classifyPointCertified(new Vector3Dd(1,1,0), 0.01);
        GeometryContainment ninthContainment =
            saddle.classifyPointCertified(new Vector3Dd(-1,1,0), 0.1);
        GeometryContainment tenthContainment =
            slab.classifyPointCertified(new Vector3Dd(0.01,0,0), 0.1);
        GeometryContainment eleventhContainment =
            slab.classifyPointCertified(new Vector3Dd(0.5,0,0), 0.1);

        // Assert
        expectEq(GeometryContainment.Inside, firstContainment);
        expectEq(GeometryContainment.Boundary, secondContainment);
        expectEq(GeometryContainment.Boundary, thirdContainment);
        expectEq(GeometryContainment.Outside, fourthContainment);
        expectEq(GeometryContainment.Outside, fifthContainment);
        // Zero tolerance: sides are proven by the sign of F; the surface itself is not.
        expectEq(GeometryContainment.Inside, sixthContainment);
        expectEq(GeometryContainment.Indeterminate, seventhContainment);
        expectEq(GeometryContainment.Boundary, eighthContainment);
        expectEq(GeometryContainment.Inside, ninthContainment);
        expectEq(GeometryContainment.Indeterminate, tenthContainment);
        expectEq(GeometryContainment.Outside, eleventhContainment);
    }

    @Test
    void PlacedFamiliesAreSoundUnderShearReflectionAndRotation()
    {
        // 1. Arrange
        Box box = new Box(new Vector3Dd(-1,-1,-1), new Vector3Dd(1,1,1));
        PlanarHalfSpace half = new PlanarHalfSpace(1,2,-1,-0.5);
        QuadricSurface ellipsoid = new QuadricSurface(new Vector3Dd(0.25,1,1), new Vector3Dd(0.5,0,0), new Vector3Dd(), -1);
        final Geometry[] geometries = {box, half, ellipsoid};
        final Matrix4x4d[] placements = {
            new Matrix4x4d().translation(1,-2,0.5).multiply(new Matrix4x4d().scale(3,0.5,1.5)),
            new Matrix4x4d().translation(-1,0,2).multiply(Matrix4x4d.identityMatrix().withVal(0,1,0.75)
                .multiply(new Matrix4x4d().scale(-1,2,1))),
            new Matrix4x4d().axisRotation(0.7, 1, 2, 3).multiply(new Matrix4x4d().scale(2,1,0.25))
        };
        int definite = 0, total = 0;

        for (int family = 0; family < 3; ++family) {
            // Action / Assert
            for (int placement = 0; placement < 3; ++placement) {
                SimpleBody body = new SimpleBody();
                body.setGeometryReference(geometries[family]);
                final Matrix4x4d inverse = placements[placement].inverse();
                expectEq(AffinePlacementStatus.Valid, body.setAffinePlacement(placements[placement], inverse));
                for (int step = -40; step <= 40; ++step) {
                    final Vector3Dd local = new Vector3Dd(0.05*step, 0.3, -0.2);
                    final Vector3Dd world = placements[placement].multiply(local);
                    for (int t = 0; t < 2; ++t) {
                        final double tolerance = t == 0 ? 0.05 : 0.2;
                        final GeometryContainment result = body.classifyPointCertified(world, tolerance);
                        ++total;
                        if (result == GeometryContainment.Indeterminate) continue;
                        expectNe(GeometryContainment.Unsupported, result);
                        expectNe(GeometryContainment.InvalidInput, result);
                        ++definite;
                        final int sign = CertifiedContainmentSampler.sampleSign(family, inverse, world, tolerance);
                        if (result == GeometryContainment.Inside) expectEq(-1, sign, "" + family + " " + placement + " " + step);
                        if (result == GeometryContainment.Outside) expectEq(1, sign, "" + family + " " + placement + " " + step);
                    }
                }
            }
        }

        // Assert
        // The certificates must decide most of the sweep, not merely stay sound.
        expectGt(definite, total * 3 / 4);
    }

    @Test
    void AnisotropicBoxUsesTheTightAxisEnclosure()
    {
        // 1. Arrange
        Box box = new Box(2,2,2);  // [-1,1]^3
        SimpleBody body = new SimpleBody();
        body.setGeometryReference(box);
        body.setPosition(new Vector3Dd(10,0,0));
        body.setScale(new Vector3Dd(-2,3,1));  // world x in [8,12], y in [-3,3]

        // Action
        GeometryContainment firstContainment =
            body.classifyPointCertified(new Vector3Dd(7.85,0,0), 0.1);
        GeometryContainment secondContainment =
            body.classifyPointCertified(new Vector3Dd(8.15,0,0), 0.1);
        GeometryContainment thirdContainment =
            body.classifyPointCertified(new Vector3Dd(8.05,0,0), 0.1);
        GeometryContainment fourthContainment =
            body.classifyPointCertified(new Vector3Dd(12.05,0,0), 0.06);
        GeometryContainment fifthContainment =
            body.classifyPointCertified(new Vector3Dd(12.07,0,0), 0.06);

        // Assert
        // World distance 0.15 from the x face. The enclosing local ball would have
        // radius about 0.117 against a local distance 0.075; the axis box is exact.
        expectEq(GeometryContainment.Outside, firstContainment);
        expectEq(GeometryContainment.Inside, secondContainment);
        expectEq(GeometryContainment.Boundary, thirdContainment);
        // The inner local ball has radius tolerance/3 = 0.02 against a local face
        // distance 0.025; two certified world samples still prove the boundary.
        expectEq(GeometryContainment.Boundary, fourthContainment);
        expectEq(GeometryContainment.Outside, fifthContainment);
    }

    @Test
    void CsgLeavesOfEveryBasicFamilyAreCertified()
    {
        // 1. Arrange
        SimpleBody block = new SimpleBody();
        SimpleBody cut = new SimpleBody();
        SimpleBody rounded = new SimpleBody();
        block.setGeometry(new Box(new Vector3Dd(-1,-1,-1), new Vector3Dd(1,1,1)));
        cut.setGeometry(new PlanarHalfSpace(0,0,-1,0));  // z >= 0
        rounded.setGeometry(new QuadricSurface(new Vector3Dd(1,1,1), new Vector3Dd(), new Vector3Dd(), -2.25));
        rounded.setScale(new Vector3Dd(1,1,0.5));
        CsgBodyOperand a = new CsgBodyOperand(block);
        CsgBodyOperand b = new CsgBodyOperand(cut);
        CsgBodyOperand c = new CsgBodyOperand(rounded);
        CsgTree root = new CsgTree(CsgOperation.DIFFERENCE);
        boolean rootAAdded = root.addOperand(a);
        boolean bAdded = root.addOperand(b);
        CsgPointWitness witness = new CsgPointWitness();

        // Action
        GeometryContainment firstContainment =
            CsgPointClassification.classify(root, new Vector3Dd(0,0,-0.5), 0.1);
        GeometryContainment secondContainment =
            CsgPointClassification.classify(root, new Vector3Dd(0,0,0.5), 0.1);
        GeometryContainment thirdContainment =
            CsgPointClassification.classifyWithWitness(root, new Vector3Dd(0,0,0.02), 0.05, witness);

        // Assert
        expectTrue(rootAAdded);
        expectTrue(bAdded);
        expectEq(GeometryContainment.Inside, firstContainment);
        expectEq(GeometryContainment.Outside, secondContainment);
        expectEq(GeometryContainment.Boundary, thirdContainment);
        expectEq(1, witness.getLength());
        expectEq(b, witness.getOperand(0));
        expectTrue(witness.isReversed());

        // Action
        CsgTree both = new CsgTree(CsgOperation.INTERSECTION);
        boolean bothAAdded = both.addOperand(a);
        boolean cAdded = both.addOperand(c);
        GeometryContainment fourthContainment =
            CsgPointClassification.classify(both, new Vector3Dd(0,0,0.76), 0.05);
        GeometryContainment fifthContainment =
            CsgPointClassification.classify(both, new Vector3Dd(0,0,0.9), 0.05);
        GeometryContainment sixthContainment =
            CsgPointClassification.classify(both, new Vector3Dd(0,0,0.5), 0.05);

        // Assert
        expectTrue(bothAAdded);
        expectTrue(cAdded);
        // The scaled quadric reaches z = 0.75 on the axis; the box reaches z = 1.
        expectEq(GeometryContainment.Boundary, fourthContainment);
        expectEq(GeometryContainment.Outside, fifthContainment);
        expectEq(GeometryContainment.Inside, sixthContainment);
    }
}
