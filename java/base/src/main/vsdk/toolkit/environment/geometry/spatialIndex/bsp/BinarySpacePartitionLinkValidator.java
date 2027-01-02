package vsdk.toolkit.environment.geometry.spatialIndex.bsp;

import java.util.ArrayList;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.surface.InfinitePlane;

/**
Checks the links of a `BinarySpacePartitionSubdivision`: each one is in the
plane of its node and on a wall of its two cells, the ones of a cell cover
its walls, except the sides of the domain, the ones of a polygon have its
area, and no link is covered only in part.
It is slow, for the tests and for who doubts.
Stateless.
*/
public final class BinarySpacePartitionLinkValidator {
    /** Part of an area that the tolerance can hide */
    private static final double FRACTION = 1.0e-4;
    /** Problems of one kind that are told one by one */
    private static final int LARGEST_COUNT = 5;

    private BinarySpacePartitionLinkValidator()
    {
    }

    /**
    @param polygons the ones that divided the links
    @return what is wrong, in words; empty when nothing is
    */
    /// BORROW: `polygons`: valid during the call.
    public static ArrayList<String> validate(BinarySpacePartitionSubdivision subdivision,
        BinarySpacePartitionLinks links, ArrayList<ArrayList<Vector3Dd>> polygons)
    {
        final ArrayList<String> problems = new ArrayList<>();
        final ArrayList<BinarySpacePartitionCell> cells = new ArrayList<>();
        for ( int i = 0; i < subdivision.getTree().getLeafCount(); i++ ) {
            cells.add(subdivision.makeCell(i));
        }
        checkPlaces(subdivision, links, cells, problems);
        checkWalls(subdivision, links, cells, problems);
        checkAreas(subdivision, links, polygons, problems);
        checkCovers(subdivision, links, polygons, problems);
        return problems;
    }

    private static void checkPlaces(BinarySpacePartitionSubdivision subdivision, BinarySpacePartitionLinks links,
        ArrayList<BinarySpacePartitionCell> cells, ArrayList<String> problems)
    {
        final double allowed = 4*subdivision.getTolerance();
        int count = 0;
        for ( int i = 0; i < links.getLinkCount(); i++ ) {
            final BinarySpacePartitionLink link = links.getLink(i);
            final InfinitePlane plane =
                subdivision.getTree().getPlaneOf(BinarySpacePartitionElement.ofNode(link.getNodeIndex()));
            boolean isWrong = link.getLeaf(0) == link.getLeaf(1) ||
                !(_ConvexPolygon.areaVectorOf(link.getCorners()).dotProduct(plane.getCoefficients()) > 0);
            for ( int j = 0; j < link.getCorners().size(); j++ ) {
                final Vector3Dd corner = link.getCorners().get(j);
                isWrong = isWrong || Math.abs(plane.pointDistance(corner)) > allowed;
                for ( int side = 0; side < 2; side++ ) {
                    isWrong = isWrong || isOut(corner, cells.get(link.getLeaf(side)), allowed);
                }
            }
            if ( isWrong && count++ < LARGEST_COUNT ) {
                problems.add(String.format("The link %d is not between the cells %d and %d", i, link.getLeaf(0),
                    link.getLeaf(1)));
            }
        }
    }

    private static boolean isOut(Vector3Dd point, BinarySpacePartitionCell cell, double allowed)
    {
        for ( int i = 0; i < cell.getWallCount(); i++ ) {
            if ( point.subtract(cell.getWallPolygon(i).get(0)).dotProduct(cell.getWallNormal(i)) > allowed ) {
                return true;
            }
        }
        return false;
    }

    private static void checkWalls(BinarySpacePartitionSubdivision subdivision, BinarySpacePartitionLinks links,
        ArrayList<BinarySpacePartitionCell> cells, ArrayList<String> problems)
    {
        int count = 0;
        for ( int i = 0; i < cells.size(); i++ ) {
            double expected = 0;
            double length = 0;
            for ( int j = 0; j < cells.get(i).getWallCount(); j++ ) {
                if ( cells.get(i).getWallPlaneIndex(j) != BinarySpacePartitionCell.NO_PLANE ) {
                    expected += _ConvexPolygon.areaOf(cells.get(i).getWallPolygon(j));
                    length += _ConvexPolygon.perimeterOf(cells.get(i).getWallPolygon(j));
                }
            }
            double area = 0;
            for ( int j = 0; j < links.getLinksOf(i).size(); j++ ) {
                final ArrayList<Vector3Dd> corners = links.getLink(links.getLinksOf(i).get(j)).getCorners();
                area += _ConvexPolygon.areaOf(corners);
                length += _ConvexPolygon.perimeterOf(corners);
            }
            final double allowed = FRACTION*expected + 4*subdivision.getTolerance()*length;
            if ( Math.abs(area - expected) > allowed && count++ < LARGEST_COUNT ) {
                problems.add(String.format("The walls of the cell %d have an area of %.6f, and its links of %.6f", i,
                    expected, area));
            }
        }
    }

    private static void checkAreas(BinarySpacePartitionSubdivision subdivision, BinarySpacePartitionLinks links,
        ArrayList<ArrayList<Vector3Dd>> polygons, ArrayList<String> problems)
    {
        final double[] areas = new double[polygons.size()];
        final double[] lengths = new double[polygons.size()];
        for ( int i = 0; i < links.getLinkCount(); i++ ) {
            final BinarySpacePartitionLink link = links.getLink(i);
            for ( int j = 0; j < link.getPolygons().size(); j++ ) {
                areas[link.getPolygons().get(j)] += _ConvexPolygon.areaOf(link.getCorners());
                lengths[link.getPolygons().get(j)] += _ConvexPolygon.perimeterOf(link.getCorners());
            }
        }
        int count = 0;
        for ( int i = 0; i < polygons.size(); i++ ) {
            final double expected = _ConvexPolygon.areaOf(polygons.get(i));
            final double allowed = FRACTION*expected +
                4*subdivision.getTolerance()*(lengths[i] + _ConvexPolygon.perimeterOf(polygons.get(i)));
            if ( Math.abs(areas[i] - expected) > allowed && count++ < LARGEST_COUNT ) {
                problems.add(String.format("The polygon %d has an area of %.6f, and its links of %.6f", i, expected,
                    areas[i]));
            }
        }
    }

    /** The middle of a link is in the polygons that it says, and in no other */
    private static void checkCovers(BinarySpacePartitionSubdivision subdivision, BinarySpacePartitionLinks links,
        ArrayList<ArrayList<Vector3Dd>> polygons, ArrayList<String> problems)
    {
        final BinarySpacePartitionTree tree = subdivision.getTree();
        int count = 0;
        for ( int i = 0; i < links.getLinkCount(); i++ ) {
            final BinarySpacePartitionLink link = links.getLink(i);
            final int planeIndex = tree.getPlaneIndexOf(BinarySpacePartitionElement.ofNode(link.getNodeIndex()));
            final Vector3Dd normal = tree.getPlane(planeIndex).getCoefficients().normalized();
            final Vector3Dd middle = _ConvexPolygon.middleOf(link.getCorners());
            for ( int j = 0; j < polygons.size(); j++ ) {
                final double depth = subdivision.getPlaneIndexOf(j) != planeIndex ? -Double.MAX_VALUE :
                    depthOf(middle, polygons.get(j), normal);
                final boolean isWrong = link.getPolygons().contains(j) ? depth < -4*subdivision.getTolerance() :
                    depth > 4*subdivision.getTolerance();
                if ( isWrong && count++ < LARGEST_COUNT ) {
                    problems.add(String.format("The polygon %d covers the link %d only in part", j, i));
                }
            }
        }
    }

    /** How far a point of its plane is from the nearest edge, negative when it is out of the polygon */
    private static double depthOf(Vector3Dd point, ArrayList<Vector3Dd> polygon, Vector3Dd normal)
    {
        double depth = Double.MAX_VALUE;
        for ( int i = 0; i < polygon.size(); i++ ) {
            final Vector3Dd out = _ConvexPolygon.edgeNormalOf(polygon, i, normal);
            depth = Math.min(depth, polygon.get(i).subtract(point).dotProduct(out));
        }
        return depth;
    }
}
