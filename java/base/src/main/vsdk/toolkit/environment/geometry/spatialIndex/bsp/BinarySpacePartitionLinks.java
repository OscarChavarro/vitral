//= References:                                                             =
//= [FUNK1998] Funkhouser, T.; Carlbom, I.; Elko, G.; Pingali, G.;        =
//=          Sondhi, M.; West, J. "A Beam Tracing Approach to Acoustic    =
//=          Modeling for Interactive Virtual Environments", SIGGRAPH     =
//=          1998.                                                        =

package vsdk.toolkit.environment.geometry.spatialIndex.bsp;

import java.util.ArrayList;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonClippers.convexPolygonClipper.ReentrantPolygonClipper;
import vsdk.toolkit.environment.geometry.surface.InfinitePlane;

/**
The links between the leaves of a `BinarySpacePartitionTree`: the cell
adjacency graph of [FUNK1998]. The leaves are its nodes, and two of them are
neighbors by each part of the boundary that they share.

The part of the plane of a node that is in its cell goes down its two
subtrees, and what arrives to a leaf at each side is a link. With the polygons
of a `BinarySpacePartitionSubdivision`, each link is divided where a polygon
covers only a part of it. The sides of the domain are not links.

What a link does to who crosses it is data of the program, by its index or by
the ones of its polygons. It does not change after it is made.
*/
public final class BinarySpacePartitionLinks {
    private final ArrayList<BinarySpacePartitionLink> links;
    private final ArrayList<ArrayList<Integer>> leafLinks;

    /** A part of a polygon that is at a wall of a leaf */
    private record Piece(ArrayList<Vector3Dd> corners, int leaf) {
    }

    private BinarySpacePartitionLinks(ArrayList<BinarySpacePartitionLink> links, int leafCount)
    {
        this.links = links;
        leafLinks = new ArrayList<>();
        for ( int i = 0; i < leafCount; i++ ) {
            leafLinks.add(new ArrayList<>());
        }
        for ( int i = 0; i < links.size(); i++ ) {
            leafLinks.get(links.get(i).getLeaf(0)).add(i);
            leafLinks.get(links.get(i).getLeaf(1)).add(i);
        }
    }

    /**
    The links of the first tree, all of them open
    @param tolerance of the cells, as in `BinarySpacePartitionCell`
    @throws IllegalArgumentException if the tolerance is not positive, or if several nodes share a leaf: it
    is not a convex cell, and a link has to know which part is at its side
    */
    public static BinarySpacePartitionLinks ofTree(BinarySpacePartitionTree tree, double tolerance)
    {
        checkLeaves(tree);
        final ArrayList<BinarySpacePartitionLink> links = new ArrayList<>();
        addLinks(tree, tree.getRoot(), BinarySpacePartitionCell.ofBox(tree.getBounds(tree.getRoot()), tolerance),
            tolerance, links);
        return new BinarySpacePartitionLinks(links, tree.getLeafCount());
    }

    /**
    The links of a subdivision, each one open or covered
    @param polygons the ones that its builder received
    @throws IllegalArgumentException if their number is not the one of the subdivision, and as `ofTree`
    */
    /// BORROW: `polygons`: valid during the call.
    public static BinarySpacePartitionLinks ofSubdivision(BinarySpacePartitionSubdivision subdivision,
        ArrayList<ArrayList<Vector3Dd>> polygons)
    {
        if ( polygons.size() != subdivision.getPolygonCount() ) {
            throw new IllegalArgumentException("The polygons are not the ones of the subdivision");
        }
        final BinarySpacePartitionTree tree = subdivision.getTree();
        final BinarySpacePartitionLinks whole = ofTree(tree, subdivision.getTolerance());
        final ArrayList<BinarySpacePartitionLink> links = new ArrayList<>();
        for ( int i = 0; i < whole.getLinkCount(); i++ ) {
            addParts(whole.getLink(i), subdivision, polygons, links);
        }
        return new BinarySpacePartitionLinks(links, tree.getLeafCount());
    }

    private static void checkLeaves(BinarySpacePartitionTree tree)
    {
        final boolean[] areUsed = new boolean[tree.getLeafCount()];
        for ( int i = 0; i < tree.getNodeCount(); i++ ) {
            for ( int side = 0; side < 2; side++ ) {
                final BinarySpacePartitionElement child = tree.getChild(BinarySpacePartitionElement.ofNode(i), side);
                if ( child.isLeaf() && areUsed[child.getIndex()] ) {
                    throw new IllegalArgumentException("Several nodes share the leaf " + child.getIndex());
                }
                if ( child.isLeaf() ) {
                    areUsed[child.getIndex()] = true;
                }
            }
        }
    }

    private static void addLinks(BinarySpacePartitionTree tree, BinarySpacePartitionElement element,
        BinarySpacePartitionCell cell, double tolerance, ArrayList<BinarySpacePartitionLink> links)
    {
        if ( element.isLeaf() || cell.isEmpty() ) {
            return;
        }
        final InfinitePlane plane = tree.getPlaneOf(element);
        final ArrayList<Vector3Dd> section = cell.getSection(plane);
        if ( !section.isEmpty() ) {
            final Vector3Dd normal = plane.getCoefficients();
            final ArrayList<Piece> front = new ArrayList<>();
            addPieces(tree, tree.getChild(element, 0), section, normal, tolerance, front);
            for ( int i = 0; i < front.size(); i++ ) {
                final ArrayList<Piece> back = new ArrayList<>();
                addPieces(tree, tree.getChild(element, 1), front.get(i).corners(), normal.multiply(-1), tolerance,
                    back);
                for ( int j = 0; j < back.size(); j++ ) {
                    links.add(new BinarySpacePartitionLink(back.get(j).corners(), element.getIndex(),
                        front.get(i).leaf(), back.get(j).leaf(), new ArrayList<>()));
                }
            }
        }
        for ( int side = 0; side < 2; side++ ) {
            addLinks(tree, tree.getChild(element, side), cell.cut(tree, element, side), tolerance, links);
        }
    }

    /**
    Divides a polygon between the leaves of a branch
    @param inside to the side of the polygon where the branch is
    */
    private static void addPieces(BinarySpacePartitionTree tree, BinarySpacePartitionElement element,
        ArrayList<Vector3Dd> polygon, Vector3Dd inside, double tolerance, ArrayList<Piece> pieces)
    {
        if ( element.isLeaf() ) {
            pieces.add(new Piece(polygon, element.getIndex()));
            return;
        }
        final InfinitePlane plane = tree.getPlaneOf(element);
        final double length = plane.getCoefficients().length();
        final Vector3Dd normal = plane.getCoefficients().multiply(1/length);
        final double distance = -plane.getConstantCoefficient()/length;
        if ( isOnPlane(polygon, normal, distance, tolerance) ) {
            // The part of the other side has no volume here
            addPieces(tree, tree.getChild(element, normal.dotProduct(inside) > 0 ? 0 : 1), polygon, inside,
                tolerance, pieces);
            return;
        }
        final ArrayList<Vector3Dd> front =
            ReentrantPolygonClipper.clipToHalfSpace(polygon, normal.multiply(-1), -distance, tolerance);
        final ArrayList<Vector3Dd> back =
            ReentrantPolygonClipper.clipToHalfSpace(polygon, normal, distance, tolerance);
        if ( !front.isEmpty() ) {
            addPieces(tree, tree.getChild(element, 0), front, inside, tolerance, pieces);
        }
        if ( !back.isEmpty() ) {
            addPieces(tree, tree.getChild(element, 1), back, inside, tolerance, pieces);
        }
    }

    private static boolean isOnPlane(ArrayList<Vector3Dd> polygon, Vector3Dd normal, double distance,
        double tolerance)
    {
        for ( int i = 0; i < polygon.size(); i++ ) {
            if ( Math.abs(polygon.get(i).dotProduct(normal) - distance) > tolerance ) {
                return false;
            }
        }
        return true;
    }

    /** Divides a link by the edges of the polygons that are on it */
    private static void addParts(BinarySpacePartitionLink link, BinarySpacePartitionSubdivision subdivision,
        ArrayList<ArrayList<Vector3Dd>> polygons, ArrayList<BinarySpacePartitionLink> links)
    {
        final BinarySpacePartitionTree tree = subdivision.getTree();
        final int planeIndex = tree.getPlaneIndexOf(BinarySpacePartitionElement.ofNode(link.getNodeIndex()));
        final Vector3Dd normal = tree.getPlane(planeIndex).getCoefficients().normalized();
        final ArrayList<Integer> candidates = subdivision.getPolygonsOf(link.getLeaf(0));
        ArrayList<BinarySpacePartitionLink> parts = new ArrayList<>();
        parts.add(link);
        for ( int i = 0; i < candidates.size(); i++ ) {
            final int polygon = candidates.get(i);
            if ( subdivision.getPlaneIndexOf(polygon) != planeIndex ) {
                continue;
            }
            final ArrayList<BinarySpacePartitionLink> divided = new ArrayList<>();
            for ( int j = 0; j < parts.size(); j++ ) {
                divide(parts.get(j), polygon, polygons.get(polygon), normal, subdivision.getTolerance(), divided);
            }
            parts = divided;
        }
        links.addAll(parts);
    }

    private static void divide(BinarySpacePartitionLink link, int polygon, ArrayList<Vector3Dd> outline,
        Vector3Dd normal, double tolerance, ArrayList<BinarySpacePartitionLink> parts)
    {
        final ArrayList<ArrayList<Vector3Dd>> outer = new ArrayList<>();
        ArrayList<Vector3Dd> inner = link.getCorners();
        for ( int i = 0; i < outline.size() && !inner.isEmpty(); i++ ) {
            if ( outline.get(i).distance(outline.get((i + 1) % outline.size())) <= tolerance ) {
                continue;
            }
            final Vector3Dd out = _ConvexPolygon.edgeNormalOf(outline, i, normal);
            final double distance = outline.get(i).dotProduct(out);
            final ArrayList<Vector3Dd> part =
                ReentrantPolygonClipper.clipToHalfSpace(inner, out.multiply(-1), -distance, tolerance);
            if ( !part.isEmpty() ) {
                outer.add(part);
            }
            inner = ReentrantPolygonClipper.clipToHalfSpace(inner, out, distance, tolerance);
        }
        if ( inner.isEmpty() ) {
            // The polygon is out of the link, which stays whole
            parts.add(link);
            return;
        }
        final ArrayList<Integer> polygons = new ArrayList<>(link.getPolygons());
        polygons.add(polygon);
        parts.add(withCorners(link, inner, polygons));
        for ( int i = 0; i < outer.size(); i++ ) {
            parts.add(withCorners(link, outer.get(i), link.getPolygons()));
        }
    }

    private static BinarySpacePartitionLink withCorners(BinarySpacePartitionLink link, ArrayList<Vector3Dd> corners,
        ArrayList<Integer> polygons)
    {
        return new BinarySpacePartitionLink(corners, link.getNodeIndex(), link.getLeaf(0), link.getLeaf(1), polygons);
    }

    public int getLinkCount()
    {
        return links.size();
    }

    public BinarySpacePartitionLink getLink(int index)
    {
        return links.get(index);
    }

    /** The links of a leaf, from the lowest index: only to be read */
    public ArrayList<Integer> getLinksOf(int leaf)
    {
        return leafLinks.get(leaf);
    }

    /** The links that no polygon covers */
    public int getOpenLinkCount()
    {
        int count = 0;
        for ( int i = 0; i < links.size(); i++ ) {
            count += links.get(i).isOpen() ? 1 : 0;
        }
        return count;
    }
}
