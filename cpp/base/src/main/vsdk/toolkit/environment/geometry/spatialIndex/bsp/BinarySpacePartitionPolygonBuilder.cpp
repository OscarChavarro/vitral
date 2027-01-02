#include "java/lang/Double.h"
#include "java/lang/IllegalArgumentException.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonClippers/convexPolygonClipper/ReentrantPolygonClipper.h"
#include "vsdk/toolkit/environment/geometry/spatialIndex/bsp/BinarySpacePartitionPolygonBuilder.h"

constexpr double BinarySpacePartitionPolygonBuilder::DEFAULT_SPLIT_WEIGHT;

static const int ON = 0;
static const int FRONT = 1;
static const int BACK = 2;
static const int BOTH = 3;
// Two normals are the same one when the sine of their angle is less than this
static const double ANGLE_TOLERANCE = 1.0e-3;

BinarySpacePartitionPolygonBuilder::BinarySpacePartitionPolygonBuilder(const AxisAlignedBoundingBox &domain,
    double tolerance, double splitWeight):
    domain(domain), tolerance(tolerance), splitWeight(splitWeight), tree(new BinarySpacePartitionTree())
{
}

BinarySpacePartitionPolygonBuilder::~BinarySpacePartitionPolygonBuilder()
{
    delete tree;
}

BinarySpacePartitionSubdivision *
BinarySpacePartitionPolygonBuilder::build(const java::ArrayList<java::ArrayList<Vector3Dd>> &polygons,
    const AxisAlignedBoundingBox &domain, double tolerance, double splitWeight)
{
    return BinarySpacePartitionPolygonBuilder(domain, tolerance, splitWeight).build(polygons);
}

BinarySpacePartitionSubdivision *
BinarySpacePartitionPolygonBuilder::build(const java::ArrayList<java::ArrayList<Vector3Dd>> &polygons)
{
    const BinarySpacePartitionCell box = BinarySpacePartitionCell::ofBox(domain, tolerance);
    if ( box.isEmpty() ) {
        throw java::IllegalArgumentException("The domain of a subdivision is thinner than its tolerance");
    }
    findPlanes(polygons);
    Part *whole = new Part(box, -1, 0);
    for ( long i = 0; i < polygons.size(); i++ ) {
        whole->getInner().add(Fragment((int)i, polygons.get(i)));
    }

    // The front of each node goes first, and then the nodes have the order of a walk
    /// OWN: the parts, deleted in this function when they are divided.
    java::ArrayList<Part *> pending;
    pending.add(whole);
    while ( !pending.isEmpty() ) {
        Part *part = pending.remove(pending.size() - 1);
        divide(*part, pending);
        delete part;
    }
    finishTree();
    BinarySpacePartitionSubdivision *result =
        new BinarySpacePartitionSubdivision(tree, tolerance, polygonPlanes, leafPolygons);
    tree = nullptr;
    return result;
}

void
BinarySpacePartitionPolygonBuilder::finishTree()
{
    for ( long i = 0; i < nodePlanes.size(); i++ ) {
        tree->addNode(nodePlanes.get(i), nodeChildren.get(2*i), nodeChildren.get(2*i + 1), nodeBounds.get(i));
    }
    for ( long k = 0; k < leafBounds.size(); k++ ) {
        tree->addLeaf(leafBounds.get(k));
    }
    tree->finish();
}

// Planes
Vector3Dd
BinarySpacePartitionPolygonBuilder::doubleAreaOf(const java::ArrayList<Vector3Dd> &polygon)
{
    Vector3Dd sum;
    for ( long i = 2; i < polygon.size(); i++ ) {
        const Vector3Dd first = polygon.get(i - 1).subtract(polygon.get(0));
        sum = sum.add(first.crossProduct(polygon.get(i).subtract(polygon.get(0))));
    }
    return sum;
}

/**
The plane through the middle of a polygon. Its first component that is not zero is positive
*/
InfinitePlane
BinarySpacePartitionPolygonBuilder::planeOf(const java::ArrayList<Vector3Dd> &polygon, const Vector3Dd &doubleArea)
{
    Vector3Dd normal = doubleArea.normalized();
    for ( int axis = 0; axis < 3; axis++ ) {
        if ( java::Math::abs(normal.component(axis)) > ANGLE_TOLERANCE ) {
            normal = normal.component(axis) > 0 ? normal : normal.multiply(-1);
            break;
        }
    }
    Vector3Dd middle;
    for ( long i = 0; i < polygon.size(); i++ ) {
        middle = middle.add(polygon.get(i));
    }
    return InfinitePlane(normal, middle.multiply(1.0/polygon.size()));
}

void
BinarySpacePartitionPolygonBuilder::findPlanes(const java::ArrayList<java::ArrayList<Vector3Dd>> &polygons)
{
    java::ArrayList<int> order;
    java::ArrayList<Vector3Dd> doubleAreas;
    for ( int i = 0; i < polygons.size(); i++ ) {
        const Vector3Dd doubleArea = doubleAreaOf(polygons.get(i));
        if ( !(doubleArea.length() > tolerance*tolerance) ) {
            throw java::IllegalArgumentException(java::String::format("The polygon %d has no area", i));
        }
        doubleAreas.add(doubleArea);
        order.add(i);
        polygonPlanes.add(-1);
    }
    // Stable: of the ones with the same area, the first one
    order.sort([&doubleAreas](const int &first, const int &second) {
        return doubleAreas.get(first).length() > doubleAreas.get(second).length();
    });
    for ( long k = 0; k < order.size(); k++ ) {
        const int polygon = order.get(k);
        polygonPlanes.set(polygon, findPlane(polygon, polygons.get(polygon), doubleAreas.get(polygon)));
    }
}

int
BinarySpacePartitionPolygonBuilder::findPlane(int polygon, const java::ArrayList<Vector3Dd> &corners,
    const Vector3Dd &doubleArea)
{
    const Vector3Dd normal = doubleArea.normalized();
    for ( int i = 0; i < tree->getPlaneCount(); i++ ) {
        if ( tree->getPlane(i).getCoefficients().crossProduct(normal).length() < ANGLE_TOLERANCE &&
             sideOf(corners, tree->getPlane(i)) == ON ) {
            return i;
        }
    }
    const InfinitePlane plane = planeOf(corners, doubleArea);
    if ( sideOf(corners, plane) != ON ) {
        throw java::IllegalArgumentException(java::String::format("The polygon %d is not plane", polygon));
    }
    for ( long k = 0; k < corners.size(); k++ ) {
        for ( int axis = 0; axis < 3; axis++ ) {
            if ( corners.get(k).component(axis) < domain.getMin().component(axis) - tolerance ||
                 corners.get(k).component(axis) > domain.getMax().component(axis) + tolerance ) {
                throw java::IllegalArgumentException(
                    java::String::format("The polygon %d goes out of the domain", polygon));
            }
        }
    }
    return tree->addPlane(plane);
}

/**
`ON`, `FRONT` or `BACK` when all the corners are there, or `BOTH`
*/
int
BinarySpacePartitionPolygonBuilder::sideOf(const java::ArrayList<Vector3Dd> &corners,
    const InfinitePlane &plane) const
{
    const Vector3Dd normal = plane.getCoefficients();
    const double constant = plane.getConstantCoefficient();
    int sides = ON;
    for ( long i = 0; i < corners.size(); i++ ) {
        const double height = corners.get(i).dotProduct(normal) + constant;
        if ( height > tolerance ) {
            sides |= FRONT;
        }
        else if ( height < -tolerance ) {
            sides |= BACK;
        }
    }
    return sides;
}

// Division
void
BinarySpacePartitionPolygonBuilder::divide(const Part &part, java::ArrayList<Part *> &pending)
{
    java::ArrayList<int> candidates;
    for ( long i = 0; i < part.getInner().size(); i++ ) {
        const int candidate = polygonPlanes.get(part.getInner().get(i).getPolygon());
        if ( !candidates.contains(candidate) ) {
            candidates.add(candidate);
        }
    }
    while ( !candidates.isEmpty() ) {
        const int plane = takeBest(part, candidates);
        if ( !crosses(part.getCell(), tree->getPlane(plane)) ) {
            continue;
        }
        const BinarySpacePartitionCell front = part.getCell().cut(tree->getPlane(plane), plane, 0);
        const BinarySpacePartitionCell back = part.getCell().cut(tree->getPlane(plane), plane, 1);
        if ( !front.isEmpty() && !back.isEmpty() ) {
            split(part, plane, front, back, pending);
            return;
        }
    }
    addLeaf(part);
}

/**
The candidate of the lowest cost, which is not a candidate anymore
*/
int
BinarySpacePartitionPolygonBuilder::takeBest(const Part &part, java::ArrayList<int> &candidates) const
{
    long best = 0;
    double leastCost = java::Double::MAX_VALUE;
    for ( long i = 0; i < candidates.size(); i++ ) {
        const double cost = costOf(part, candidates.get(i));
        if ( cost < leastCost ) {
            leastCost = cost;
            best = i;
        }
    }
    return candidates.remove(best);
}

double
BinarySpacePartitionPolygonBuilder::costOf(const Part &part, int plane) const
{
    int cuts = 0;
    int done = 0;
    int difference = 0;
    for ( long i = 0; i < part.getInner().size(); i++ ) {
        const Fragment &fragment = part.getInner().get(i);
        const int side = polygonPlanes.get(fragment.getPolygon()) == plane ? ON :
            sideOf(fragment.getCorners(), tree->getPlane(plane));
        if ( side == ON ) {
            done++;
        }
        else if ( side == BOTH ) {
            cuts++;
        }
        else {
            difference += side == FRONT ? 1 : -1;
        }
    }
    return splitWeight*cuts + java::Math::abs(difference) - done;
}

bool
BinarySpacePartitionPolygonBuilder::crosses(const BinarySpacePartitionCell &cell, const InfinitePlane &plane) const
{
    int sides = ON;
    for ( int i = 0; i < cell.getWallCount(); i++ ) {
        sides |= sideOf(cell.getWallPolygon(i), plane);
    }
    return sides == BOTH;
}

void
BinarySpacePartitionPolygonBuilder::split(const Part &part, int plane, const BinarySpacePartitionCell &front,
    const BinarySpacePartitionCell &back, java::ArrayList<Part *> &pending)
{
    const int node = (int)nodePlanes.size();
    setChild(part, BinarySpacePartitionElement::ofNode(node));
    nodePlanes.add(plane);
    nodeChildren.add(BinarySpacePartitionElement());
    nodeChildren.add(BinarySpacePartitionElement());
    nodeBounds.add(part.getCell().getBounds());

    Part *sides[2];
    sides[0] = new Part(front, node, 0);
    sides[1] = new Part(back, node, 1);
    for ( long i = 0; i < part.getInner().size(); i++ ) {
        const Fragment &fragment = part.getInner().get(i);
        const bool isOn = polygonPlanes.get(fragment.getPolygon()) == plane ||
            sideOf(fragment.getCorners(), tree->getPlane(plane)) == ON;
        for ( int side = 0; side < 2; side++ ) {
            if ( isOn ) {
                sides[side]->getBorder().add(fragment);
            }
            else {
                clip(fragment, tree->getPlane(plane), side, sides[side]->getInner());
            }
        }
    }
    for ( long k = 0; k < part.getBorder().size(); k++ ) {
        for ( int side = 0; side < 2; side++ ) {
            clip(part.getBorder().get(k), tree->getPlane(plane), side, sides[side]->getBorder());
        }
    }
    pending.add(sides[1]);
    pending.add(sides[0]);
}

/**
Adds the part of a fragment at a side of a plane, when it has one
*/
void
BinarySpacePartitionPolygonBuilder::clip(const Fragment &fragment, const InfinitePlane &plane, int side,
    java::ArrayList<Fragment> &result) const
{
    const int where = sideOf(fragment.getCorners(), plane);
    if ( where == (side == 0 ? FRONT : BACK) ) {
        result.add(fragment);
    }
    else if ( where == BOTH ) {
        const double sign = side == 0 ? -1 : 1;
        const java::ArrayList<Vector3Dd> corners = ReentrantPolygonClipper::clipToHalfSpace(fragment.getCorners(),
            plane.getCoefficients().multiply(sign), -sign*plane.getConstantCoefficient(), tolerance);
        if ( !corners.isEmpty() ) {
            result.add(Fragment(fragment.getPolygon(), corners));
        }
    }
}

/**
What still is inside of a leaf has a plane that only touches it, so it is on its walls
*/
void
BinarySpacePartitionPolygonBuilder::addLeaf(const Part &part)
{
    setChild(part, BinarySpacePartitionElement::ofLeaf((int)leafBounds.size()));
    leafBounds.add(part.getCell().getBounds());
    java::ArrayList<int> found;
    addPolygons(part.getInner(), found);
    addPolygons(part.getBorder(), found);
    found.sort([](const int &first, const int &second) { return first < second; });
    leafPolygons.add(found);
}

void
BinarySpacePartitionPolygonBuilder::addPolygons(const java::ArrayList<Fragment> &fragments,
    java::ArrayList<int> &found)
{
    for ( long i = 0; i < fragments.size(); i++ ) {
        if ( !found.contains(fragments.get(i).getPolygon()) ) {
            found.add(fragments.get(i).getPolygon());
        }
    }
}

void
BinarySpacePartitionPolygonBuilder::setChild(const Part &part, const BinarySpacePartitionElement &child)
{
    if ( part.getParentNode() >= 0 ) {
        nodeChildren.set(2L*part.getParentNode() + part.getSide(), child);
    }
}
