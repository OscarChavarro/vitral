//= References:                                                             =
//= [WALD2007] Wald, Ingo. "On fast Construction of SAH-based Bounding      =
//=     Volume Hierarchies". Proceedings of the 2007 IEEE Symposium on      =
//=     Interactive Ray Tracing, 2007, pp. 33-40.                           =

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/environment/geometry/spatialIndex/bsp/_BinarySpacePartitionBuilder.h"

_BinarySpacePartitionBuilder::_BinarySpacePartitionBuilder(const ArrayList<double> &boxes,
    int maximumLeafSize, BinarySpacePartitionTree &tree):
    boxes(boxes), tree(tree), maximumLeafSize(Math::max(maximumLeafSize, 1))
{
}

static double
areaOf(double x, double y, double z)
{
    return x*y + y*z + z*x;
}

/**
Tries the planes across an axis, from the first box of the part to the last one
*/
void
_BinarySpacePartitionBuilder::tryAxis(const Part &part, int axis, double *leastCostRef, int *bestAxisRef,
    double *bestPlaceRef) const
{
    // What a visit to a node costs, in tests of a primitive, and what is saved if a side is empty
    const double VISIT_COST = 1;
    const double EMPTY_SIDE_FACTOR = 0.8;
    const double low = part.getSpace().getMin().component(axis);
    const double high = part.getSpace().getMax().component(axis);
    const long count = part.getBoxes().size();
    double first = high;
    double last = low;
    long i;
    for ( i = 0; i < count; i++ ) {
        first = Math::min(first, getMinimum(part.getBoxes().get(i), axis));
        last = Math::max(last, getMaximum(part.getBoxes().get(i), axis));
    }
    first = Math::max(first, low);
    last = Math::min(last, high);
    const double step = (last - first)/(PLANES - 1);
    if ( !(step > 0) ) {
        return;
    }

    // How many boxes start and end between each plane and the one before
    int starts[PLANES + 1];
    int ends[PLANES + 1];
    int k;
    for ( k = 0; k <= PLANES; k++ ) {
        starts[k] = 0;
        ends[k] = 0;
    }
    for ( i = 0; i < count; i++ ) {
        const double start = (getMinimum(part.getBoxes().get(i), axis) - first)/step;
        const double end = (getMaximum(part.getBoxes().get(i), axis) - first)/step;
        starts[(int)Math::ceil(Math::max(0.0, Math::min(start, (double)PLANES)))]++;
        ends[(int)Math::ceil(Math::max(0.0, Math::min(end, (double)PLANES)))]++;
    }
    const double across = part.getSpace().extent((axis + 1) % 3);
    const double up = part.getSpace().extent((axis + 2) % 3);
    const double area = areaOf(high - low, across, up);
    // Without area no plane is better, and the division stops a program of Turbo C++ 3.0
    if ( area == 0 ) {
        return;
    }
    int behind = 0;
    int ended = 0;
    for ( k = 0; k < PLANES; k++ ) {
        behind += starts[k];
        ended += ends[k];
        const double place = first + k*step;
        if ( place <= low || place >= high ) {
            continue;
        }
        const int behindHere = k == 0 ? 0 : behind;
        const int inFrontHere = k == PLANES - 1 ? 0 : (int)count - ended;
        const double tests = (areaOf(place - low, across, up)*behindHere +
            areaOf(high - place, across, up)*inFrontHere)/area;
        const double cost = VISIT_COST + (behindHere == 0 || inFrontHere == 0 ? EMPTY_SIDE_FACTOR : 1)*tests;
        if ( cost < *leastCostRef ) {
            *leastCostRef = cost;
            *bestAxisRef = axis;
            *bestPlaceRef = place;
        }
    }
}

void
_BinarySpacePartitionBuilder::choosePlane(Part &part) const
{
    if ( part.getBoxes().size() <= maximumLeafSize ) {
        return;
    }
    double leastCost = (double)part.getBoxes().size();
    int axis = -1;
    double place = 0;
    for ( int i = 0; i < 3; i++ ) {
        tryAxis(part, i, &leastCost, &axis, &place);
    }
    if ( axis >= 0 ) {
        part.divide(axis, place);
    }
}

void
_BinarySpacePartitionBuilder::build(const AxisAlignedBoundingBox &space)
{
    Part *whole = new Part(space);
    for ( int i = 0; i < boxes.size()/6; i++ ) {
        if ( getMinimum(i, 0) <= getMaximum(i, 0) && getMinimum(i, 1) <= getMaximum(i, 1) &&
             getMinimum(i, 2) <= getMaximum(i, 2) ) {
            whole->add(i);
        }
    }
    // More levels than these are for boxes that no plane can separate
    int levels = 8;
    for ( long rest = whole->getBoxes().size(); rest > 0; rest /= 2 ) {
        levels += 1 + (int)(rest % 2);
    }
    choosePlane(*whole);
    if ( !whole->isDivided() ) {
        delete whole;
        tree.addLeaf(space);
        tree.finish();
        return;
    }

    // The parts of a level, which are nodes in the order of their numbers
    /// OWN: the parts, deleted in this function when they are in the tree.
    ArrayList<Part *> parts;
    parts.add(whole);
    int nodeCount = 1;
    for ( int level = 1; !parts.isEmpty(); level++ ) {
        ArrayList<Part *> nextParts;
        for ( long i = 0; i < parts.size(); i++ ) {
            const Part &part = *parts.get(i);
            const int axis = part.getAxis();
            const Vector3Dd &low = part.getSpace().getMin();
            const Vector3Dd &high = part.getSpace().getMax();
            Part *sides[2];
            sides[0] = new Part(AxisAlignedBoundingBox(low.withComponent(axis, part.getPlace()), high));
            sides[1] = new Part(AxisAlignedBoundingBox(low, high.withComponent(axis, part.getPlace())));
            for ( long k = 0; k < part.getBoxes().size(); k++ ) {
                const int box = part.getBoxes().get(k);
                if ( getMaximum(box, axis) > part.getPlace() ) {
                    sides[0]->add(box);
                }
                if ( getMinimum(box, axis) < part.getPlace() || getMaximum(box, axis) <= part.getPlace() ) {
                    sides[1]->add(box);
                }
            }
            BinarySpacePartitionElement children[2];
            for ( int side = 0; side < 2; side++ ) {
                if ( level < levels ) {
                    choosePlane(*sides[side]);
                }
                if ( sides[side]->isDivided() ) {
                    children[side] = BinarySpacePartitionElement::ofNode(nodeCount++);
                    nextParts.add(sides[side]);
                } else {
                    children[side] = BinarySpacePartitionElement::ofLeaf(tree.addLeaf(sides[side]->getSpace()));
                    delete sides[side];
                }
            }
            const Vector3Dd normal = Vector3Dd().withComponent(axis, 1);
            const int plane = tree.addPlane(InfinitePlane(normal.x(), normal.y(), normal.z(), -part.getPlace()));
            tree.addNode(plane, children[0], children[1], part.getSpace());
            delete parts.get(i);
        }
        parts = nextParts;
    }
    tree.finish();
}
