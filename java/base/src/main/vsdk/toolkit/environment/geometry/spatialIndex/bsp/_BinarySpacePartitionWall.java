package vsdk.toolkit.environment.geometry.spatialIndex.bsp;

import java.util.ArrayList;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

/**
A side of a `BinarySpacePartitionCell`: a convex polygon over a plane, whose
unit normal points out of the cell, `normal . p = distance`.
*/
final class _BinarySpacePartitionWall {
    private final Vector3Dd normal;
    private final double distance;
    private final int planeIndex;
    private final ArrayList<Vector3Dd> polygon;

    _BinarySpacePartitionWall(Vector3Dd normal, double distance, int planeIndex, ArrayList<Vector3Dd> polygon)
    {
        this.normal = normal;
        this.distance = distance;
        this.planeIndex = planeIndex;
        this.polygon = polygon;
    }

    Vector3Dd getNormal()
    {
        return normal;
    }

    double getDistance()
    {
        return distance;
    }

    int getPlaneIndex()
    {
        return planeIndex;
    }

    ArrayList<Vector3Dd> getPolygon()
    {
        return polygon;
    }
}
