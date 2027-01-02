package vsdk.toolkit.environment.geometry.spatialIndex.bsp;

import java.util.ArrayList;
import java.util.Random;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.AxisAlignedBoundingBox;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonClippers.convexPolygonClipper.ReentrantPolygonClipper;
import vsdk.toolkit.environment.geometry.surface.InfinitePlane;

/**
Checks a `BinarySpacePartitionSubdivision` against the polygons that it was made
from: its cells are convex and fill the domain without being one over the other,
no polygon crosses the inside of a cell, each polygon has its whole area in the
walls of the cells at its two sides, and the tree finds the cell of a point.
It is slow, for the tests and for who doubts.
Stateless.
*/
public final class BinarySpacePartitionValidator {
    /** Part of a volume or of an area that the tolerance can hide */
    private static final double FRACTION = 1.0e-4;
    private static final int POINTS = 2000;
    /** Problems of one kind that are told one by one */
    private static final int LARGEST_COUNT = 5;

    private BinarySpacePartitionValidator()
    {
    }

    /**
    @param polygons the ones that the builder received
    @return what is wrong, in words; empty when nothing is
    */
    /// BORROW: `polygons`: valid during the call.
    public static ArrayList<String> validate(BinarySpacePartitionSubdivision subdivision,
        ArrayList<ArrayList<Vector3Dd>> polygons)
    {
        final ArrayList<String> problems = new ArrayList<>();
        final ArrayList<BinarySpacePartitionCell> cells = new ArrayList<>();
        for ( int i = 0; i < subdivision.getTree().getLeafCount(); i++ ) {
            cells.add(subdivision.makeCell(i));
        }
        checkCells(subdivision, cells, problems);
        checkPolygons(subdivision, cells, polygons, problems);
        checkPoints(subdivision, cells, problems);
        return problems;
    }

    private static void checkCells(BinarySpacePartitionSubdivision subdivision,
        ArrayList<BinarySpacePartitionCell> cells, ArrayList<String> problems)
    {
        final double tolerance = subdivision.getTolerance();
        final AxisAlignedBoundingBox domain = subdivision.getTree().getBounds(subdivision.getTree().getRoot());
        double volume = 0;
        int count = 0;
        for ( int i = 0; i < cells.size(); i++ ) {
            volume += cells.get(i).getVolume();
            final boolean isWrong = cells.get(i).isEmpty() || !(cells.get(i).getVolume() > 0) ||
                !isConvex(cells.get(i), 4*tolerance);
            if ( isWrong && count++ < LARGEST_COUNT ) {
                problems.add(String.format("The cell %d is empty or not convex", i));
            }
        }
        final double expected = domain.extent(0)*domain.extent(1)*domain.extent(2);
        if ( Math.abs(volume - expected) > FRACTION*expected ) {
            problems.add(String.format("The cells have a volume of %.6f, and the domain of %.6f", volume, expected));
        }
    }

    private static boolean isConvex(BinarySpacePartitionCell cell, double tolerance)
    {
        for ( int i = 0; i < cell.getWallCount(); i++ ) {
            final Vector3Dd normal = cell.getWallNormal(i);
            final double distance = cell.getWallPolygon(i).get(0).dotProduct(normal);
            for ( int j = 0; j < cell.getWallCount(); j++ ) {
                for ( int k = 0; k < cell.getWallPolygon(j).size(); k++ ) {
                    if ( cell.getWallPolygon(j).get(k).dotProduct(normal) > distance + tolerance ) {
                        return false;
                    }
                }
            }
        }
        return true;
    }

    private static void checkPolygons(BinarySpacePartitionSubdivision subdivision,
        ArrayList<BinarySpacePartitionCell> cells, ArrayList<ArrayList<Vector3Dd>> polygons,
        ArrayList<String> problems)
    {
        final double tolerance = subdivision.getTolerance();
        int crossings = 0;
        int uncovered = 0;
        for ( int i = 0; i < polygons.size(); i++ ) {
            final InfinitePlane plane = subdivision.getTree().getPlane(subdivision.getPlaneIndexOf(i));
            final double[] areas = {0, 0};
            for ( int j = 0; j < cells.size(); j++ ) {
                if ( areApart(polygons.get(i), cells.get(j).getBounds(), tolerance) ) {
                    continue;
                }
                final ArrayList<Vector3Dd> part = clip(polygons.get(i), cells.get(j), tolerance);
                if ( part.isEmpty() ) {
                    continue;
                }
                final double[] heights = heightsOf(cells.get(j), plane);
                if ( heights[0] < -4*tolerance && heights[1] > 4*tolerance ) {
                    if ( crossings++ < LARGEST_COUNT ) {
                        problems.add(String.format("The polygon %d crosses the cell %d", i, j));
                    }
                    continue;
                }
                areas[heights[1] > -heights[0] ? 0 : 1] += areaOf(part);
                if ( !subdivision.getPolygonsOf(j).contains(i) && areaOf(part) > tolerance ) {
                    problems.add(String.format("The cell %d does not have the polygon %d", j, i));
                }
            }
            final double expected = areaOf(polygons.get(i));
            final double allowed = FRACTION*expected + 4*tolerance*perimeterOf(polygons.get(i));
            for ( int side = 0; side < 2; side++ ) {
                if ( Math.abs(areas[side] - expected) > allowed && uncovered++ < LARGEST_COUNT ) {
                    problems.add(String.format("The polygon %d has an area of %.6f, and %.6f in the cells at its %s",
                        i, expected, areas[side], side == 0 ? "front" : "back"));
                }
            }
        }
    }

    private static boolean areApart(ArrayList<Vector3Dd> polygon, AxisAlignedBoundingBox box, double tolerance)
    {
        for ( int axis = 0; axis < 3; axis++ ) {
            double low = Double.MAX_VALUE;
            double high = -Double.MAX_VALUE;
            for ( int i = 0; i < polygon.size(); i++ ) {
                low = Math.min(low, polygon.get(i).component(axis));
                high = Math.max(high, polygon.get(i).component(axis));
            }
            if ( high < box.getMin().component(axis) - tolerance || low > box.getMax().component(axis) + tolerance ) {
                return true;
            }
        }
        return false;
    }

    private static ArrayList<Vector3Dd> clip(ArrayList<Vector3Dd> polygon, BinarySpacePartitionCell cell,
        double tolerance)
    {
        ArrayList<Vector3Dd> part = polygon;
        for ( int i = 0; i < cell.getWallCount() && !part.isEmpty(); i++ ) {
            final Vector3Dd normal = cell.getWallNormal(i);
            part = ReentrantPolygonClipper.clipToHalfSpace(part, normal,
                cell.getWallPolygon(i).get(0).dotProduct(normal), tolerance);
        }
        return part;
    }

    /** The lowest and the highest place of a cell over a plane */
    private static double[] heightsOf(BinarySpacePartitionCell cell, InfinitePlane plane)
    {
        final double[] heights = {Double.MAX_VALUE, -Double.MAX_VALUE};
        for ( int i = 0; i < cell.getWallCount(); i++ ) {
            for ( int k = 0; k < cell.getWallPolygon(i).size(); k++ ) {
                final double height = plane.pointDistance(cell.getWallPolygon(i).get(k));
                heights[0] = Math.min(heights[0], height);
                heights[1] = Math.max(heights[1], height);
            }
        }
        return heights;
    }

    private static double areaOf(ArrayList<Vector3Dd> polygon)
    {
        Vector3Dd sum = new Vector3Dd();
        for ( int i = 2; i < polygon.size(); i++ ) {
            final Vector3Dd first = polygon.get(i - 1).subtract(polygon.get(0));
            sum = sum.add(first.crossProduct(polygon.get(i).subtract(polygon.get(0))));
        }
        return sum.length()/2;
    }

    private static double perimeterOf(ArrayList<Vector3Dd> polygon)
    {
        double length = 0;
        for ( int i = 0; i < polygon.size(); i++ ) {
            length += polygon.get(i).distance(polygon.get((i + 1) % polygon.size()));
        }
        return length;
    }

    /** The tree and a search in all the cells find the same one. A point near a wall can be of its two cells */
    private static void checkPoints(BinarySpacePartitionSubdivision subdivision,
        ArrayList<BinarySpacePartitionCell> cells, ArrayList<String> problems)
    {
        final AxisAlignedBoundingBox domain = subdivision.getTree().getBounds(subdivision.getTree().getRoot());
        final Random random = new Random(1);
        int count = 0;
        for ( int i = 0; i < POINTS; i++ ) {
            final Vector3Dd point = new Vector3Dd(
                domain.getMin().x() + random.nextDouble()*domain.extent(0),
                domain.getMin().y() + random.nextDouble()*domain.extent(1),
                domain.getMin().z() + random.nextDouble()*domain.extent(2));
            final int found = subdivision.getTree().findLeaf(point);
            for ( int j = 0; j < cells.size(); j++ ) {
                final double depth = depthOf(point, cells.get(j));
                final boolean isWrong = j == found ? depth < -4*subdivision.getTolerance() :
                    depth > 4*subdivision.getTolerance();
                if ( isWrong && count++ < LARGEST_COUNT ) {
                    problems.add(String.format("The point (%.4f, %.4f, %.4f) is of the cell %d, and not of the %d",
                        point.x(), point.y(), point.z(), j == found ? -1 : j, found));
                }
            }
        }
    }

    /** How far a point is from the nearest wall, negative when it is out of the cell */
    private static double depthOf(Vector3Dd point, BinarySpacePartitionCell cell)
    {
        double depth = Double.MAX_VALUE;
        for ( int i = 0; i < cell.getWallCount(); i++ ) {
            final Vector3Dd normal = cell.getWallNormal(i);
            depth = Math.min(depth, cell.getWallPolygon(i).get(0).subtract(point).dotProduct(normal));
        }
        return depth;
    }
}
