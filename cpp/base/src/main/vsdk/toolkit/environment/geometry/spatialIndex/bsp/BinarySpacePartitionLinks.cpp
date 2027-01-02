#include "java/lang/IllegalArgumentException.h"
#include "java/lang/Math.h"
#include "java/lang/String.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonClippers/convexPolygonClipper/ReentrantPolygonClipper.h"
#include "vsdk/toolkit/environment/geometry/spatialIndex/bsp/BinarySpacePartitionLinks.h"
#include "vsdk/toolkit/environment/geometry/spatialIndex/bsp/_ConvexPolygon.h"

BinarySpacePartitionLinks::BinarySpacePartitionLinks(const java::ArrayList<BinarySpacePartitionLink> &links,
    int leafCount): links(links)
{
    for ( int i = 0; i < leafCount; i++ ) {
        leafLinks.add(java::ArrayList<int>());
    }
    for ( int i = 0; i < links.size(); i++ ) {
        leafLinks.get(links.get(i).getLeaf(0)).add(i);
        leafLinks.get(links.get(i).getLeaf(1)).add(i);
    }
}

BinarySpacePartitionLinks
BinarySpacePartitionLinks::ofTree(const BinarySpacePartitionTree &tree, double tolerance)
{
    checkLeaves(tree);
    java::ArrayList<BinarySpacePartitionLink> links;
    addLinks(tree, tree.getRoot(), BinarySpacePartitionCell::ofBox(tree.getBounds(tree.getRoot()), tolerance),
        tolerance, links);
    return BinarySpacePartitionLinks(links, tree.getLeafCount());
}

BinarySpacePartitionLinks
BinarySpacePartitionLinks::ofSubdivision(const BinarySpacePartitionSubdivision &subdivision,
    const java::ArrayList<java::ArrayList<Vector3Dd>> &polygons)
{
    if ( polygons.size() != subdivision.getPolygonCount() ) {
        throw java::IllegalArgumentException("The polygons are not the ones of the subdivision");
    }
    const BinarySpacePartitionTree &tree = subdivision.getTree();
    const BinarySpacePartitionLinks whole = ofTree(tree, subdivision.getTolerance());
    java::ArrayList<BinarySpacePartitionLink> links;
    for ( int i = 0; i < whole.getLinkCount(); i++ ) {
        addParts(whole.getLink(i), subdivision, polygons, links);
    }
    return BinarySpacePartitionLinks(links, tree.getLeafCount());
}

void
BinarySpacePartitionLinks::checkLeaves(const BinarySpacePartitionTree &tree)
{
    java::ArrayList<int> uses;
    for ( int i = 0; i < tree.getLeafCount(); i++ ) {
        uses.add(0);
    }
    for ( int i = 0; i < tree.getNodeCount(); i++ ) {
        for ( int side = 0; side < 2; side++ ) {
            const BinarySpacePartitionElement child = tree.getChild(BinarySpacePartitionElement::ofNode(i), side);
            if ( child.isLeaf() && uses.get(child.getIndex()) > 0 ) {
                throw java::IllegalArgumentException(
                    java::String::format("Several nodes share the leaf %d", child.getIndex()));
            }
            if ( child.isLeaf() ) {
                uses.set(child.getIndex(), 1);
            }
        }
    }
}

void
BinarySpacePartitionLinks::addLinks(const BinarySpacePartitionTree &tree, const BinarySpacePartitionElement &element,
    const BinarySpacePartitionCell &cell, double tolerance, java::ArrayList<BinarySpacePartitionLink> &links)
{
    if ( element.isLeaf() || cell.isEmpty() ) {
        return;
    }
    const InfinitePlane &plane = tree.getPlaneOf(element);
    const java::ArrayList<Vector3Dd> section = cell.getSection(plane);
    if ( !section.isEmpty() ) {
        const Vector3Dd normal = plane.getCoefficients();
        java::ArrayList<java::ArrayList<Vector3Dd>> front;
        java::ArrayList<int> frontLeaves;
        addPieces(tree, tree.getChild(element, 0), section, normal, tolerance, front, frontLeaves);
        for ( int i = 0; i < front.size(); i++ ) {
            java::ArrayList<java::ArrayList<Vector3Dd>> back;
            java::ArrayList<int> backLeaves;
            addPieces(tree, tree.getChild(element, 1), front.get(i), normal.multiply(-1), tolerance, back,
                backLeaves);
            for ( int j = 0; j < back.size(); j++ ) {
                links.add(BinarySpacePartitionLink(back.get(j), element.getIndex(), frontLeaves.get(i),
                    backLeaves.get(j), java::ArrayList<int>()));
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
@param pieces the parts of the polygon, each one with its leaf in `leaves`
*/
void
BinarySpacePartitionLinks::addPieces(const BinarySpacePartitionTree &tree, const BinarySpacePartitionElement &element,
    const java::ArrayList<Vector3Dd> &polygon, const Vector3Dd &inside, double tolerance,
    java::ArrayList<java::ArrayList<Vector3Dd>> &pieces, java::ArrayList<int> &leaves)
{
    if ( element.isLeaf() ) {
        pieces.add(polygon);
        leaves.add(element.getIndex());
        return;
    }
    const InfinitePlane &plane = tree.getPlaneOf(element);
    const double length = plane.getCoefficients().length();
    const Vector3Dd normal = plane.getCoefficients().multiply(1/length);
    const double distance = -plane.getConstantCoefficient()/length;
    if ( isOnPlane(polygon, normal, distance, tolerance) ) {
        // The part of the other side has no volume here
        addPieces(tree, tree.getChild(element, normal.dotProduct(inside) > 0 ? 0 : 1), polygon, inside, tolerance,
            pieces, leaves);
        return;
    }
    const java::ArrayList<Vector3Dd> front =
        ReentrantPolygonClipper::clipToHalfSpace(polygon, normal.multiply(-1), -distance, tolerance);
    const java::ArrayList<Vector3Dd> back =
        ReentrantPolygonClipper::clipToHalfSpace(polygon, normal, distance, tolerance);
    if ( !front.isEmpty() ) {
        addPieces(tree, tree.getChild(element, 0), front, inside, tolerance, pieces, leaves);
    }
    if ( !back.isEmpty() ) {
        addPieces(tree, tree.getChild(element, 1), back, inside, tolerance, pieces, leaves);
    }
}

bool
BinarySpacePartitionLinks::isOnPlane(const java::ArrayList<Vector3Dd> &polygon, const Vector3Dd &normal,
    double distance, double tolerance)
{
    for ( int i = 0; i < polygon.size(); i++ ) {
        if ( java::Math::abs(polygon.get(i).dotProduct(normal) - distance) > tolerance ) {
            return false;
        }
    }
    return true;
}

/** Divides a link by the edges of the polygons that are on it */
void
BinarySpacePartitionLinks::addParts(const BinarySpacePartitionLink &link,
    const BinarySpacePartitionSubdivision &subdivision, const java::ArrayList<java::ArrayList<Vector3Dd>> &polygons,
    java::ArrayList<BinarySpacePartitionLink> &links)
{
    const BinarySpacePartitionTree &tree = subdivision.getTree();
    const int planeIndex = tree.getPlaneIndexOf(BinarySpacePartitionElement::ofNode(link.getNodeIndex()));
    const Vector3Dd normal = tree.getPlane(planeIndex).getCoefficients().normalized();
    const java::ArrayList<int> &candidates = subdivision.getPolygonsOf(link.getLeaf(0));
    java::ArrayList<BinarySpacePartitionLink> parts;
    parts.add(link);
    for ( int i = 0; i < candidates.size(); i++ ) {
        const int polygon = candidates.get(i);
        if ( subdivision.getPlaneIndexOf(polygon) != planeIndex ) {
            continue;
        }
        java::ArrayList<BinarySpacePartitionLink> divided;
        for ( int j = 0; j < parts.size(); j++ ) {
            divide(parts.get(j), polygon, polygons.get(polygon), normal, subdivision.getTolerance(), divided);
        }
        parts = divided;
    }
    for ( int k = 0; k < parts.size(); k++ ) {
        links.add(parts.get(k));
    }
}

void
BinarySpacePartitionLinks::divide(const BinarySpacePartitionLink &link, int polygon,
    const java::ArrayList<Vector3Dd> &outline, const Vector3Dd &normal, double tolerance,
    java::ArrayList<BinarySpacePartitionLink> &parts)
{
    java::ArrayList<java::ArrayList<Vector3Dd>> outer;
    java::ArrayList<Vector3Dd> inner = link.getCorners();
    for ( int i = 0; i < outline.size() && !inner.isEmpty(); i++ ) {
        if ( outline.get(i).distance(outline.get((i + 1) % outline.size())) <= tolerance ) {
            continue;
        }
        const Vector3Dd out = _ConvexPolygon::edgeNormalOf(outline, i, normal);
        const double distance = outline.get(i).dotProduct(out);
        const java::ArrayList<Vector3Dd> part =
            ReentrantPolygonClipper::clipToHalfSpace(inner, out.multiply(-1), -distance, tolerance);
        if ( !part.isEmpty() ) {
            outer.add(part);
        }
        inner = ReentrantPolygonClipper::clipToHalfSpace(inner, out, distance, tolerance);
    }
    if ( inner.isEmpty() ) {
        // The polygon is out of the link, which stays whole
        parts.add(link);
        return;
    }
    java::ArrayList<int> polygons = link.getPolygons();
    polygons.add(polygon);
    parts.add(withCorners(link, inner, polygons));
    for ( int k = 0; k < outer.size(); k++ ) {
        parts.add(withCorners(link, outer.get(k), link.getPolygons()));
    }
}

BinarySpacePartitionLink
BinarySpacePartitionLinks::withCorners(const BinarySpacePartitionLink &link, const java::ArrayList<Vector3Dd> &corners,
    const java::ArrayList<int> &polygons)
{
    return BinarySpacePartitionLink(corners, link.getNodeIndex(), link.getLeaf(0), link.getLeaf(1), polygons);
}

int
BinarySpacePartitionLinks::getOpenLinkCount() const
{
    int count = 0;
    for ( int i = 0; i < links.size(); i++ ) {
        count += links.get(i).isOpen() ? 1 : 0;
    }
    return count;
}
