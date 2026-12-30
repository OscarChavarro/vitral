package vsdk.toolkit.environment.scene.csg;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.element.Ray;

/**
Rays shared by the tests of the CSG ray classifiers.
*/
public final class CsgTestRays
{
    private CsgTestRays()
    {
    }

    public static final Ray alongX = Ray.fromAffine(new Vector3Dd(-3,0,0),new Vector3Dd(1,0,0));
}
