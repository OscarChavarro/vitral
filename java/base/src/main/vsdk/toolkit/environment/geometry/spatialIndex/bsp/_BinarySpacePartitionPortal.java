package vsdk.toolkit.environment.geometry.spatialIndex.bsp;

import java.util.ArrayList;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

/**
A link, crossed in one of its two directions.
Immutable.

@param normal a unit vector, to the side of the leaf where the portal goes
@param distance from the origin to its plane, along the normal
*/
record _BinarySpacePartitionPortal(ArrayList<Vector3Dd> corners, Vector3Dd normal, double distance, int fromLeaf,
    int toLeaf)
{
    /** Something of a polygon is after the portal */
    boolean hasAfter(ArrayList<Vector3Dd> polygon, double tolerance)
    {
        for ( int i = 0; i < polygon.size(); i++ ) {
            if ( polygon.get(i).dotProduct(normal) - distance > tolerance ) {
                return true;
            }
        }
        return false;
    }

    /** Something of a polygon is before the portal */
    boolean hasBefore(ArrayList<Vector3Dd> polygon, double tolerance)
    {
        for ( int i = 0; i < polygon.size(); i++ ) {
            if ( polygon.get(i).dotProduct(normal) - distance < -tolerance ) {
                return true;
            }
        }
        return false;
    }
}
