package vsdk.toolkit.environment.material;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

import static vsdk.toolkit.GTestAssertions.expectDoubleEq;

/**
Directions, sample points and color comparison shared by the tests of the Phong
scattering model: conventions, normalization, sampling against density,
roulette and component masks.

Directions leave the surface (`in` back to the light), see PhongLobe.
*/
public final class PhongTestSupport
{
    private PhongTestSupport()
    {
    }

    public static void expectColor(double r, double g, double b, ColorRgb color)
    {
        expectDoubleEq(r, color.getR());
        expectDoubleEq(g, color.getG());
        expectDoubleEq(b, color.getB());
    }

    public static final Vector3Dd UP = new Vector3Dd(0.0, 0.0, 1.0);

    // A deterministic low-discrepancy pair: Hammersley points
    public static double radicalInverse(int i)
    {
        double inverse = 0.0;
        double base = 0.5;
        while ( i != 0 ) {
            if ( (i & 1) != 0 ) {
                inverse += base;
            }
            base *= 0.5;
            i >>>= 1;
        }
        return inverse;
    }

    public static Vector3Dd unit(double x, double y, double z)
    {
        return ScatteringArithmetic.normalize(new Vector3Dd(x, y, z), 1e-6);
    }

    public static SurfaceShadingPoint pointWithNormal(Vector3Dd normal)
    {
        return new SurfaceShadingPoint(normal, true, new Vector3Dd(), false);
    }
}
