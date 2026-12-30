package vsdk.toolkit.processing;

// Vitral classes
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.curve.ParametricCurve;

/**
Utility class with static geometry algorithms, mostly for creating and
modifying geometric entities.

It complements:
- `ComputationalGeometry` (geometric queries)
- `SimpleTestGeometryLibrary` (sample geometry generation)

This class does not render anything. It only manipulates geometric data
structures and delegates visualization concerns to renderers.
*/
public class CurveModeler extends ProcessingElement
{
    /**
    Creates a 3D line from point (x1, y1, z1) to point (x2, y2, z2).
    */
    /// OWN (return): new object; the caller holds it.
    public static ParametricCurve
    createLine(double x1, double y1, double z1,
               double x2, double y2, double z2)
    {
        /// OWN: returned to the caller.
        ParametricCurve lineModel;
        Vector3Dd[] pointParameters;

        lineModel = new ParametricCurve();
        pointParameters = new Vector3Dd[1];
        pointParameters[0] = new Vector3Dd(x1, y1, z1);
        lineModel.addPoint(pointParameters, ParametricCurve.CORNER);

        pointParameters = new Vector3Dd[1];
        pointParameters[0] = new Vector3Dd(x2, y2, z2);
        lineModel.addPoint(pointParameters, ParametricCurve.CORNER);

        return lineModel;
    }
}
