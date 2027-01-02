package vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.skin;

import java.util.ArrayList;

import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

/**
The plane of a face with its own coordinates: seen from the side of the
normal they are counterclockwise. In a vertical plane, the first one is
horizontal.
*/
public class SolidSkinPlane
{
    /// Two normals are the same one when the sine of their angle is less than this
    private static final double ANGLE_TOLERANCE = 1.0e-6;

    private final Vector3Dd normal;
    private final Vector3Dd axisU;
    private final Vector3Dd axisV;
    private final Vector3Dd origin;

    /**
    @param normal of length 1
    */
    public SolidSkinPlane(Vector3Dd normal, Vector3Dd point)
    {
        this.normal = normal;
        Vector3Dd horizontal = new Vector3Dd(-normal.y(), normal.x(), 0.0);
        axisU = horizontal.length() > ANGLE_TOLERANCE ? horizontal.normalized() : new Vector3Dd(1.0, 0.0, 0.0);
        axisV = normal.crossProduct(axisU);
        origin = normal.multiply(normal.dotProduct(point));
    }

    /**
    @return the unit normal of a polygon that is counterclockwise from its side
    */
    /// BORROW: `polygon`: valid during the call.
    public static Vector3Dd normalOf(ArrayList<Vector3Dd> polygon)
    {
        return doubleAreaOf(polygon).normalized();
    }

    /**
    @param loops the contour of a face and the ones of its holes, which turn to
    the other side, in any order
    @return the unit normal of the face
    */
    /// BORROW: `loops`: valid during the call.
    public static Vector3Dd normalOfLoops(ArrayList<ArrayList<Vector3Dd>> loops)
    {
        Vector3Dd sum = new Vector3Dd();
        for ( int i = 0; i < loops.size(); i++ ) {
            sum = sum.add(doubleAreaOf(loops.get(i)));
        }
        return sum.normalized();
    }

    /// BORROW: `polygon`: valid during the call.
    private static Vector3Dd doubleAreaOf(ArrayList<Vector3Dd> polygon)
    {
        Vector3Dd sum = new Vector3Dd();
        for ( int i = 2; i < polygon.size(); i++ ) {
            Vector3Dd first = polygon.get(i - 1).subtract(polygon.get(0));
            Vector3Dd second = polygon.get(i).subtract(polygon.get(0));
            sum = sum.add(first.crossProduct(second));
        }
        return sum;
    }

    public Vector2Dd project(Vector3Dd point)
    {
        Vector3Dd offset = point.subtract(origin);
        return new Vector2Dd(offset.dotProduct(axisU), offset.dotProduct(axisV));
    }

    public Vector3Dd unproject(Vector2Dd point)
    {
        return origin.add(axisU.multiply(point.x())).add(axisV.multiply(point.y()));
    }

    /**
    @return how far the point is from the plane, positive at the side of the normal
    */
    public double signedDistance(Vector3Dd point)
    {
        return point.subtract(origin).dotProduct(normal);
    }

    /**
    @return whether a polygon is in this plane and looks to the same side
    */
    /// BORROW: `polygon`: valid during the call.
    public boolean hasPolygon(ArrayList<Vector3Dd> polygon, Vector3Dd polygonNormal, double tolerance)
    {
        if ( normal.dotProduct(polygonNormal) < 0.0 ||
             normal.crossProduct(polygonNormal).length() > ANGLE_TOLERANCE ) {
            return false;
        }
        for ( int i = 0; i < polygon.size(); i++ ) {
            if ( Math.abs(signedDistance(polygon.get(i))) > tolerance ) {
                return false;
            }
        }
        return true;
    }

    public Vector3Dd getNormal()
    {
        return normal;
    }
}
