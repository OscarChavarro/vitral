#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Double.h"
#include "java/lang/IllegalArgumentException.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonClippers/convexPolygonClipper/ReentrantPolygonClipper.h"
#include "vsdk/toolkit/environment/geometry/spatialIndex/bsp/BinarySpacePartitionPolygonBuilder.h"

const double BinarySpacePartPolygonBuilder::DEFAULT_SPLIT_WEIGHT = 16;

static const int ON = 0;
static const int FRONT = 1;
static const int BACK = 2;
static const int BOTH = 3;
// Two normals are the same one when the sine of their angle is less than this
static const double ANGLE_TOLERANCE = 1.0e-3;

// The largest polygon goes first
class LargestAreaOrder: public Comparator<int> {
  private:
    /// BORROW: list of the caller; valid during the call that makes this object; never deleted here.
    const ArrayList<Vector3Dd> &doubleAreas;

  public:
    LargestAreaOrder(const ArrayList<Vector3Dd> &doubleAreas): doubleAreas(doubleAreas) {}

    virtual int compare(const int &first, const int &second) const
    {
        const double area1 = doubleAreas.get(first).length();
        const double area2 = doubleAreas.get(second).length();
        return area1 > area2 ? -1 : (area1 < area2 ? 1 : 0);
    }
};

BinarySpacePartPolygonBuilder::BinarySpacePartPolygonBuilder(const AxisAlignedBoundingBox &domain,
    double tolerance, double splitWeight):
    domain(domain), tolerance(tolerance), splitWeight(splitWeight), tree(new BinarySpacePartitionTree())
{
}

BinarySpacePartPolygonBuilder::~BinarySpacePartPolygonBuilder()
{
    delete tree;
}

BinarySpacePartitionSubdivision *
BinarySpacePartPolygonBuilder::build(const ArrayList<ArrayList<Vector3Dd> > &polygons,
    const AxisAlignedBoundingBox &domain, double tolerance, double splitWeight)
{
    BinarySpacePartPolygonBuilder builder(domain, tolerance, splitWeight);
    return builder.build(polygons);
}

BinarySpacePartitionSubdivision *
BinarySpacePartPolygonBuilder::build(const ArrayList<ArrayList<Vector3Dd> > &polygons)
{
    const BinarySpacePartitionCell box = BinarySpacePartitionCell::ofBox(domain, tolerance);
    if ( box.isEmpty() ) {
        throw IllegalArgumentException("The domain of a subdivision is thinner than its tolerance");
    }
    findPlanes(polygons);
    Part *whole = new Part(box, -1, 0);
    for ( long i = 0; i < polygons.size(); i++ ) {
        whole->getInner().add(Fragment((int)i, polygons.get(i)));
    }

    // The front of each node goes first, and then the nodes have the order of a walk
    /// OWN: the parts, deleted in this function when they are divided.
    ArrayList<Part *> pending;
    pending.add(whole);
    while ( !pending.isEmpty() ) {
        Part *part = pending.removeAt(pending.size() - 1);
        divide(*part, pending);
        delete part;
    }
    finishTree();
    BinarySpacePartitionSubdivision *result =
        new BinarySpacePartitionSubdivision(tree, tolerance, polygonPlanes, leafPolygons);
    tree = NULL;
    return result;
}

void
BinarySpacePartPolygonBuilder::finishTree()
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
BinarySpacePartPolygonBuilder::doubleAreaOf(const ArrayList<Vector3Dd> &polygon)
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
BinarySpacePartPolygonBuilder::planeOf(const ArrayList<Vector3Dd> &polygon, const Vector3Dd &doubleArea)
{
    Vector3Dd normal = doubleArea.normalized();
    for ( int axis = 0; axis < 3; axis++ ) {
        if ( Math::abs(normal.component(axis)) > ANGLE_TOLERANCE ) {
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
BinarySpacePartPolygonBuilder::findPlanes(const ArrayList<ArrayList<Vector3Dd> > &polygons)
{
    ArrayList<int> order;
    ArrayList<Vector3Dd> doubleAreas;
    for ( int i = 0; i < polygons.size(); i++ ) {
        const Vector3Dd doubleArea = doubleAreaOf(polygons.get(i));
        if ( !(doubleArea.length() > tolerance*tolerance) ) {
            throw IllegalArgumentException(String("The polygon ") + String::valueOf(i) + " has no area");
        }
        doubleAreas.add(doubleArea);
        order.add(i);
        polygonPlanes.add(-1);
    }
    // Stable: of the ones with the same area, the first one
    order.sort(LargestAreaOrder(doubleAreas));
    for ( long k = 0; k < order.size(); k++ ) {
        const int polygon = order.get(k);
        polygonPlanes.set(polygon, findPlane(polygon, polygons.get(polygon), doubleAreas.get(polygon)));
    }
}

int
BinarySpacePartPolygonBuilder::findPlane(int polygon, const ArrayList<Vector3Dd> &corners,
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
        throw IllegalArgumentException(String("The polygon ") + String::valueOf(polygon) + " is not plane");
    }
    for ( long k = 0; k < corners.size(); k++ ) {
        for ( int axis = 0; axis < 3; axis++ ) {
            if ( corners.get(k).component(axis) < domain.getMin().component(axis) - tolerance ||
                 corners.get(k).component(axis) > domain.getMax().component(axis) + tolerance ) {
                throw IllegalArgumentException(
                    String("The polygon ") + String::valueOf(polygon) + " goes out of the domain");
            }
        }
    }
    return tree->addPlane(plane);
}

/**
`ON`, `FRONT` or `BACK` when all the corners are there, or `BOTH`
*/
int
BinarySpacePartPolygonBuilder::sideOf(const ArrayList<Vector3Dd> &corners,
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
BinarySpacePartPolygonBuilder::divide(const Part &part, ArrayList<Part *> &pending)
{
    ArrayList<int> candidates;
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
BinarySpacePartPolygonBuilder::takeBest(const Part &part, ArrayList<int> &candidates) const
{
    long best = 0;
    double leastCost = Double::MAX_VALUE;
    for ( long i = 0; i < candidates.size(); i++ ) {
        const double cost = costOf(part, candidates.get(i));
        if ( cost < leastCost ) {
            leastCost = cost;
            best = i;
        }
    }
    return candidates.removeAt(best);
}

double
BinarySpacePartPolygonBuilder::costOf(const Part &part, int plane) const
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
    return splitWeight*cuts + Math::abs((double)difference) - done;
}

BOOLEAN
BinarySpacePartPolygonBuilder::crosses(const BinarySpacePartitionCell &cell, const InfinitePlane &plane) const
{
    int sides = ON;
    for ( int i = 0; i < cell.getWallCount(); i++ ) {
        sides |= sideOf(cell.getWallPolygon(i), plane);
    }
    return sides == BOTH;
}

void
BinarySpacePartPolygonBuilder::split(const Part &part, int plane, const BinarySpacePartitionCell &front,
    const BinarySpacePartitionCell &back, ArrayList<Part *> &pending)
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
        const BOOLEAN isOn = polygonPlanes.get(fragment.getPolygon()) == plane ||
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
BinarySpacePartPolygonBuilder::clip(const Fragment &fragment, const InfinitePlane &plane, int side,
    ArrayList<Fragment> &result) const
{
    const int where = sideOf(fragment.getCorners(), plane);
    if ( where == (side == 0 ? FRONT : BACK) ) {
        result.add(fragment);
    }
    else if ( where == BOTH ) {
        const double sign = side == 0 ? -1 : 1;
        const ArrayList<Vector3Dd> corners = ReentrantPolygonClipper::clipToHalfSpace(fragment.getCorners(),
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
BinarySpacePartPolygonBuilder::addLeaf(const Part &part)
{
    setChild(part, BinarySpacePartitionElement::ofLeaf((int)leafBounds.size()));
    leafBounds.add(part.getCell().getBounds());
    ArrayList<int> found;
    addPolygons(part.getInner(), found);
    addPolygons(part.getBorder(), found);
    found.sort(_NaturalOrderComparator<int>());
    leafPolygons.add(found);
}

void
BinarySpacePartPolygonBuilder::addPolygons(const ArrayList<Fragment> &fragments,
    ArrayList<int> &found)
{
    for ( long i = 0; i < fragments.size(); i++ ) {
        if ( !found.contains(fragments.get(i).getPolygon()) ) {
            found.add(fragments.get(i).getPolygon());
        }
    }
}

void
BinarySpacePartPolygonBuilder::setChild(const Part &part, const BinarySpacePartitionElement &child)
{
    if ( part.getParentNode() >= 0 ) {
        nodeChildren.set(2L*part.getParentNode() + part.getSide(), child);
    }
}
