package vsdk.toolkit.environment.geometry;

import vsdk.toolkit.common.dataStructures.RangedArray2D;
import vsdk.toolkit.common.dataStructures.RangedArray2DOfDoubles;
import vsdk.toolkit.common.dataStructures.RangedArrayOfDoubles;
import vsdk.toolkit.common.dataStructures.RangedArrayOfInts;
import vsdk.toolkit.environment.geometry.surface.nurbs.NurbsSurface;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

/** Exact NURBS surfaces of revolution around the z axis: u turns around it, and v goes along the profile. */
public final class NurbsRevolutionSamples
{
    /** A pole of the profile: distance to the axis, height and weight. */
    public record ProfilePole(double radius, double height, double weight)
    {
    }

    private NurbsRevolutionSamples()
    {
    }

    /** With the knots of a profile of arcs of degree 2, or of segments if the degree is 1. */
    public static NurbsSurface revolve(int degree, ProfilePole... profile)
    {
        double[] xs = {1, 1, 0, -1, -1, -1, 0, 1, 1};
        double[] ys = {0, 1, 1, 1, 0, -1, -1, -1, 0};
        int count = profile.length;
        RangedArray2D<Vector3Dd> poles = new RangedArray2D<>(1, 9, 1, count);
        RangedArray2DOfDoubles weights = new RangedArray2DOfDoubles(1, 9, 1, count);
        for (int i = 0; i < 9; i++) {
            for (int j = 0; j < count; j++) {
                ProfilePole pole = profile[j];
                poles.setValue(i + 1, j + 1, new Vector3Dd(pole.radius() * xs[i], pole.radius() * ys[i],
                    pole.height()));
                weights.setValue(i + 1, j + 1, pole.weight() * (i % 2 == 1 ? Math.sqrt(0.5) : 1.));
            }
        }
        return new NurbsSurface(poles, weights, getKnots(4), getKnots((count - 1) / degree), getMultiplicities(4, 2),
            getMultiplicities((count - 1) / degree, degree), 2, degree);
    }

    public static NurbsSurface createSphere(double radius)
    {
        double w = Math.sqrt(0.5);
        return revolve(2, new ProfilePole(0, -radius, 1), new ProfilePole(radius, -radius, w),
            new ProfilePole(radius, 0, 1), new ProfilePole(radius, radius, w), new ProfilePole(0, radius, 1));
    }

    public static NurbsSurface createTorus(double major, double minor)
    {
        double w = Math.sqrt(0.5);
        return revolve(2, new ProfilePole(major + minor, 0, 1), new ProfilePole(major + minor, minor, w),
            new ProfilePole(major, minor, 1), new ProfilePole(major - minor, minor, w),
            new ProfilePole(major - minor, 0, 1), new ProfilePole(major - minor, -minor, w),
            new ProfilePole(major, -minor, 1), new ProfilePole(major + minor, -minor, w),
            new ProfilePole(major + minor, 0, 1));
    }

    public static NurbsSurface createOpenCylinder(double radius, double height)
    {
        return revolve(1, new ProfilePole(radius, 0, 1), new ProfilePole(radius, height, 1));
    }

    /** Waves in both directions, over the square from (0, 0) to (1, 1). */
    public static NurbsSurface createWaves()
    {
        RangedArray2D<Vector3Dd> poles = new RangedArray2D<>(1, 7, 1, 7);
        for (int i = 0; i < 7; i++) {
            for (int j = 0; j < 7; j++) {
                poles.setValue(i + 1, j + 1,
                    new Vector3Dd(i / 6., j / 6., 0.2 * Math.sin(1.9 * i) * Math.cos(1.3 * j)));
            }
        }
        RangedArrayOfDoubles knots = NurbsTestDirection.toArray(0., 1., 2., 3., 4.);
        RangedArrayOfInts multiplicities = NurbsTestDirection.toArray(4, 1, 1, 1, 4);
        return new NurbsSurface(poles, knots, knots, multiplicities, multiplicities, 3, 3);
    }

    private static RangedArrayOfDoubles getKnots(int spans)
    {
        RangedArrayOfDoubles knots = new RangedArrayOfDoubles(1, spans + 1);
        for (int i = 0; i <= spans; i++) {
            knots.setValue(i + 1, i);
        }
        return knots;
    }

    private static RangedArrayOfInts getMultiplicities(int spans, int degree)
    {
        RangedArrayOfInts multiplicities = new RangedArrayOfInts(1, spans + 1);
        for (int i = 0; i <= spans; i++) {
            multiplicities.setValue(i + 1, i == 0 || i == spans ? degree + 1 : degree);
        }
        return multiplicities;
    }
}
