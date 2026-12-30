//= References:                                                             =
//= [WALD2007] Wald, Ingo. "On fast Construction of SAH-based Bounding      =
//=     Volume Hierarchies". Proceedings of the 2007 IEEE Symposium on      =
//=     Interactive Ray Tracing, 2007, pp. 33-40.                           =

#include "vsdk/toolkit/common/Entity.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/memoryManagement/HeapArrayAllocator.h"
#include "vsdk/toolkit/mathCore/statistics/RaytraceStatistics.h"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/BinnedSahHierarchy.h"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/BinnedSahTraversal.h"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/BinnedSahTraversalWorkspace.h"
#include "vsdk/toolkit/common/dataStructures/ArrayListStorage.h"

/**
Axis aligned box of the build. The default box is the "negative box"
[+inf, -inf] of [WALD2007].3.4: enclosing it in another box leaves that box
unchanged, so bins and partitions grow without emptiness checks.
*/
class _BinnedSahBox {
  private:
    double minimum[3];
    double maximum[3];

  public:
    _BinnedSahBox()
    {
        for (int a = 0; a < 3; a++) {
            minimum[a] = 1e30;
            maximum[a] = -1e30;
        }
    }

    double getMinimum(int axis) const { return minimum[axis]; }
    double getMaximum(int axis) const { return maximum[axis]; }
    void setInterval(int axis, double low, double high)
    {
        minimum[axis] = low;
        maximum[axis] = high;
    }

    bool isEmpty() const
    {
        return minimum[0] > maximum[0] || minimum[1] > maximum[1] || minimum[2] > maximum[2];
    }

    void enclose(const _BinnedSahBox &other)
    {
        for (int a = 0; a < 3; a++) {
            minimum[a] = other.minimum[a] < minimum[a] ? other.minimum[a] : minimum[a];
            maximum[a] = other.maximum[a] > maximum[a] ? other.maximum[a] : maximum[a];
        }
    }

    /// BORROW: `pointRef`: valid during the call; never deleted here.
    void enclosePoint(const double *pointRef)
    {
        for (int a = 0; a < 3; a++) {
            minimum[a] = pointRef[a] < minimum[a] ? pointRef[a] : minimum[a];
            maximum[a] = pointRef[a] > maximum[a] ? pointRef[a] : maximum[a];
        }
    }

    double centroid(int axis) const
    {
        return 0.5 * (minimum[axis] + maximum[axis]);
    }

    double extent(int axis) const
    {
        return maximum[axis] - minimum[axis];
    }

    /** Half the surface area: the SAH cost of [WALD2007].3.1 drops the
    constant factors and only compares ratios */
    double halfArea() const
    {
        if (isEmpty()) {
            return 0.0;
        }
        const double dx = maximum[0] - minimum[0];
        const double dy = maximum[1] - minimum[1];
        const double dz = maximum[2] - minimum[2];
        return dx * dy + dy * dz + dz * dx;
    }
};

/** Pending node of the top-down build */
class _BinnedSahBuildTask {
  private:
    int node;
    int first;
    int count;
    int depth;

  public:
    int getNode() const { return node; }
    void setNode(int value) { node = value; }
    int getFirst() const { return first; }
    void setFirst(int value) { first = value; }
    int getCount() const { return count; }
    void setCount(int value) { count = value; }
    int getDepth() const { return depth; }
    void setDepth(int value) { depth = value; }
};

static void
setNodeBounds(java::ArrayList<double> &nodeBounds, int node, const _BinnedSahBox &box)
{
    for (int a = 0; a < 3; a++) {
        nodeBounds.get(6 * node + a) = box.getMinimum(a);
        nodeBounds.get(6 * node + 3 + a) = box.getMaximum(a);
    }
}

static void
setNodeLinks(java::ArrayList<int> &nodeLinks, int node, int leftOrFirst, int count)
{
    nodeLinks.get(2 * node) = leftOrFirst;
    nodeLinks.get(2 * node + 1) = count;
}

/** Appends a node with an empty box and no links; returns its index */
static int
addEmptyNode(java::ArrayList<double> &nodeBounds, java::ArrayList<int> &nodeLinks)
{
    const int node = (int)(nodeLinks.size() / 2);
    for (int k = 0; k < 6; k++) {
        nodeBounds.add(0.0);
    }
    nodeLinks.add(0);
    nodeLinks.add(0);
    setNodeBounds(nodeBounds, node, _BinnedSahBox());
    return node;
}

/** The built nodes, from the scratch to arrays of the allocator of the exact
size: the arrays are the stored hierarchy, not a buffer */
/// BORROW: `allocatorRef`: valid during the call; never deleted here.
static void
freezeNodes(ArrayAllocator *allocatorRef,
    const java::ArrayList<double> &scratchBounds, const java::ArrayList<int> &scratchLinks,
    java::ArrayList<double> &nodeBounds, java::ArrayList<int> &nodeLinks)
{
    allocatorRef->allocateFloat64(nodeBounds, scratchBounds.size());
    for (long int i = 0; i < scratchBounds.size(); i++) {
        nodeBounds.get(i) = scratchBounds.get(i);
    }
    allocatorRef->allocateInt32(nodeLinks, scratchLinks.size());
    for (long int k = 0; k < scratchLinks.size(); k++) {
        nodeLinks.get(k) = scratchLinks.get(k);
    }
}

static int
binOf(double centroid, double lo, double scale)
{
    // [WALD2007].3.3 Triangle-to-bin projection binID = k1 (c - k0); the
    // clamp replaces the (1 - epsilon) factor for centroids on the upper
    // bound of the centroid box.
    int bin = (int)((centroid - lo) * scale);
    if (bin < 0) {
        bin = 0;
    }
    if (bin > BinnedSahHierarchy::BIN_COUNT - 1) {
        bin = BinnedSahHierarchy::BIN_COUNT - 1;
    }
    return bin;
}

static bool
findSplit(const java::ArrayList<_BinnedSahBox> &boxes,
    const java::ArrayList<int> &order, int first, int count,
    const _BinnedSahBox &centroidBox, int &outAxis, int &outBin, double &outCost)
{
    const int BINS = BinnedSahHierarchy::BIN_COUNT;
    bool found = false;
    for (int axis = 0; axis < 3; axis++) {
        const double extent = centroidBox.extent(axis);
        if (!(extent > 0.0)) {
            continue;
        }
        // [WALD2007].3.1 Bins of equal width over the centroid bounds; all
        // three axes are tried, [WALD2007] bins only the widest one.
        const double lo = centroidBox.getMinimum(axis);
        const double scale = (double)BINS / extent;

        // [WALD2007].3.4 Bin updates: count and full 3D bounds per bin,
        // starting from a negative box.
        _BinnedSahBox binBoxes[BinnedSahHierarchy::BIN_COUNT];
        int binCounts[BinnedSahHierarchy::BIN_COUNT];
        for (int b = 0; b < BINS; b++) {
            binCounts[b] = 0;
        }
        for (int i = first; i < first + count; i++) {
            const _BinnedSahBox &box = boxes.get(order.get(i));
            const int b = binOf(box.centroid(axis), lo, scale);
            binCounts[b]++;
            binBoxes[b].enclose(box);
        }

        // [WALD2007].3.5 Plane evaluations: sweep from the right, then from
        // the left; the cost of a split after bin `b` is
        // countLeft * areaLeft + countRight * areaRight ([WALD2007].3.1).
        // Partitions with an empty side are rejected.
        double rightArea[BinnedSahHierarchy::BIN_COUNT];
        int rightCount[BinnedSahHierarchy::BIN_COUNT];
        _BinnedSahBox accumulated;
        int accumulatedCount = 0;
        for (int b = BINS - 1; b > 0; b--) {
            accumulated.enclose(binBoxes[b]);
            accumulatedCount += binCounts[b];
            rightArea[b] = accumulated.halfArea();
            rightCount[b] = accumulatedCount;
        }
        accumulated = _BinnedSahBox();
        accumulatedCount = 0;
        for (int b = 0; b < BINS - 1; b++) {
            accumulated.enclose(binBoxes[b]);
            accumulatedCount += binCounts[b];
            if (accumulatedCount == 0 || rightCount[b + 1] == 0) {
                continue;
            }
            const double cost = (double)accumulatedCount * accumulated.halfArea() +
                (double)rightCount[b + 1] * rightArea[b + 1];
            if (!found || cost < outCost) {
                found = true;
                outCost = cost;
                outAxis = axis;
                outBin = b;
            }
        }
    }
    return found;
}

// Definitions of the integral constants, for uses that take their address.
const int BinnedSahHierarchy::BIN_COUNT;
const int BinnedSahHierarchy::MAXIMUM_DEPTH;
const int BinnedSahHierarchy::DEFAULT_MAXIMUM_LEAF_SIZE;
const int BinnedSahHierarchy::STACK_SIZE;

BinnedSahLeafVisitor::~BinnedSahLeafVisitor()
{
}

BinnedSahStoppingLeafVisitor::~BinnedSahStoppingLeafVisitor()
{
}

BinnedSahHierarchy::BinnedSahHierarchy() :
    arrayAllocatorRef(HeapArrayAllocator::getInstance())
{
}

void
BinnedSahHierarchy::setArrayAllocator(ArrayAllocator *inArrayAllocatorRef)
{
    arrayAllocatorRef = inArrayAllocatorRef;
}

ArrayAllocator *
BinnedSahHierarchy::getArrayAllocator() const
{
    return arrayAllocatorRef;
}

int
BinnedSahHierarchy::getSizeInBytes() const
{
    return (int)nodeBounds.size() * Entity::DOUBLE_SIZE_IN_BYTES +
        (int)(nodeLinks.size() + primitiveOrder.size()) * Entity::INT_SIZE_IN_BYTES +
        Entity::INT_SIZE_IN_BYTES + 4 * Entity::POINTER_SIZE_IN_BYTES;
}

void
BinnedSahHierarchy::build(const java::ArrayList<double> &boxValues,
    int maximumLeafSize)
{
    if (maximumLeafSize < 1) {
        maximumLeafSize = 1;
    }
    const int primitiveCount = (int)(boxValues.size() / 6);

    // [WALD2007].3.2 Initial setup: the box of every primitive, given by
    // the caller; the build only looks at these boxes.
    java::ArrayList<_BinnedSahBox> boxes(primitiveCount > 0 ? primitiveCount : 1);
    for (int i = 0; i < primitiveCount; i++) {
        _BinnedSahBox box;
        for (int a = 0; a < 3; a++) {
            box.setInterval(a, boxValues.get(6 * i + a), boxValues.get(6 * i + 3 + a));
        }
        boxes.add(box);
    }

    // [WALD2007].3.6 Nodes and primitive ids in two arrays, at most
    // 2N - 1 nodes, ids initialized to 0, 1, 2, ...
    arrayAllocatorRef->allocateInt32(primitiveOrder, primitiveCount);
    for (int i = 0; i < primitiveCount; i++) {
        primitiveOrder.get(i) = i;
    }

    // Built in heap scratch; `freezeNodes` moves the nodes to arrays of the
    // allocator, of the exact size.
    java::ArrayList<double> scratchBounds;
    java::ArrayList<int> scratchLinks;
    const int maximumNodes = primitiveCount > 0 ? 2 * primitiveCount - 1 : 1;
    scratchBounds.ensureCapacity(6 * maximumNodes);
    scratchLinks.ensureCapacity(2 * maximumNodes);
    addEmptyNode(scratchBounds, scratchLinks);
    if (primitiveCount == 0) {
        // One empty leaf: its negative box never passes the slab test.
        freezeNodes(arrayAllocatorRef, scratchBounds, scratchLinks, nodeBounds, nodeLinks);
        return;
    }

    java::ArrayList<_BinnedSahBuildTask> stack;
    _BinnedSahBuildTask task;
    task.setNode(0);
    task.setFirst(0);
    task.setCount(primitiveCount);
    task.setDepth(1);
    stack.add(task);

    java::ArrayList<int> scratch(primitiveCount);
    while (stack.size() > 0) {
        task = stack.get(stack.size() - 1);
        stack.remove(stack.size() - 1);

        // [WALD2007].3.2 Node bounds and centroid bounds of the range
        // (recomputed per node instead of tracked while partitioning).
        _BinnedSahBox bounds;
        _BinnedSahBox centroidBox;
        for (int i = task.getFirst(); i < task.getFirst() + task.getCount(); i++) {
            const _BinnedSahBox &box = boxes.get(primitiveOrder.get(i));
            bounds.enclose(box);
            double c[3];
            for (int a = 0; a < 3; a++) {
                c[a] = box.centroid(a);
            }
            centroidBox.enclosePoint(c);
        }
        setNodeBounds(scratchBounds, task.getNode(), bounds);
        setNodeLinks(scratchLinks, task.getNode(), task.getFirst(), task.getCount());

        // [WALD2007].3.8 Termination a): few primitives. The depth cap is
        // not in [WALD2007]: it bounds the traversal stack.
        if (task.getCount() <= maximumLeafSize || task.getDepth() >= MAXIMUM_DEPTH) {
            continue;
        }

        int axis = 0;
        int splitBin = 0;
        double splitCost = 0.0;
        int leftCount = 0;
        if (findSplit(boxes, primitiveOrder, task.getFirst(), task.getCount(),
                centroidBox, axis, splitBin, splitCost)) {
            const double leafCost = (double)task.getCount() * bounds.halfArea();
            // [WALD2007].3.8 Termination c): the split costs more than the
            // leaf (only for nodes small enough to stay a leaf).
            if (splitCost >= leafCost && task.getCount() <= 2 * maximumLeafSize) {
                continue;
            }
            // [WALD2007].3.6 ID list partitioning with a temporary array;
            // stable: members of bins [0, splitBin] first.
            const double lo = centroidBox.getMinimum(axis);
            const double scale = (double)BIN_COUNT / centroidBox.extent(axis);
            scratch.clear();
            for (int i = task.getFirst(); i < task.getFirst() + task.getCount(); i++) {
                const int p = primitiveOrder.get(i);
                if (binOf(boxes.get(p).centroid(axis), lo, scale) <= splitBin) {
                    primitiveOrder.get(task.getFirst() + leftCount) = p;
                    leftCount++;
                }
                else {
                    scratch.add(p);
                }
            }
            for (long int i = 0; i < scratch.size(); i++) {
                primitiveOrder.get(task.getFirst() + leftCount + i) = scratch.get(i);
            }
        }
        else {
            // Every centroid is the same point: [WALD2007].3.8 b) would make
            // a leaf; the range is split in halves so the leaf size stays
            // bounded.
            leftCount = task.getCount() / 2;
        }

        const int left = addEmptyNode(scratchBounds, scratchLinks);
        addEmptyNode(scratchBounds, scratchLinks);
        setNodeLinks(scratchLinks, task.getNode(), left, 0);

        // Right first, so the left subtree is flattened first (depth first).
        _BinnedSahBuildTask rightTask;
        rightTask.setNode(left + 1);
        rightTask.setFirst(task.getFirst() + leftCount);
        rightTask.setCount(task.getCount() - leftCount);
        rightTask.setDepth(task.getDepth() + 1);
        stack.add(rightTask);
        _BinnedSahBuildTask leftTask;
        leftTask.setNode(left);
        leftTask.setFirst(task.getFirst());
        leftTask.setCount(leftCount);
        leftTask.setDepth(task.getDepth() + 1);
        stack.add(leftTask);
    }
    freezeNodes(arrayAllocatorRef, scratchBounds, scratchLinks, nodeBounds, nodeLinks);
}

void
BinnedSahHierarchy::renumberPrimitives(const java::ArrayList<int> &primitiveIds)
{
    for (long int i = 0; i < primitiveOrder.size(); i++) {
        primitiveOrder.get(i) = primitiveIds.get(primitiveOrder.get(i));
    }
}

namespace {

/** Adapts a closest hit visitor, which never stops, to the shared loop */
class NeverStoppingVisitor {
  private:
    /// BORROW: visitor of the caller; valid during the call that makes this object; never deleted
    /// here.
    BinnedSahLeafVisitor &visitor;
  public:
    explicit NeverStoppingVisitor(BinnedSahLeafVisitor &inVisitor) : visitor(inVisitor) {}
    bool visit(int primitive, double &inOutBestT)
    {
        visitor.visit(primitive, inOutBestT);
        return false;
    }
    /// BORROW: `orderRef`: valid during the call; never deleted here.
    bool visitLeaf(const int *orderRef, int first, int count, double &inOutBestT, long int &entryTests)
    {
        return BinnedSahTraversal::visitPrimitives(*this, orderRef, first, count, inOutBestT, entryTests);
    }
};

/** Adapts the visitor interface that may stop the traversal to the shared loop */
class StoppingVisitor {
  private:
    /// BORROW: visitor of the caller; valid during the call that makes this object; never deleted
    /// here.
    BinnedSahStoppingLeafVisitor &visitor;
  public:
    explicit StoppingVisitor(BinnedSahStoppingLeafVisitor &inVisitor) : visitor(inVisitor) {}
    bool visit(int primitive, double &inOutBestT) { return visitor.visit(primitive, inOutBestT); }
    /// BORROW: `orderRef`: valid during the call; never deleted here.
    bool visitLeaf(const int *orderRef, int first, int count, double &inOutBestT, long int &entryTests)
    {
        return BinnedSahTraversal::visitPrimitives(*this, orderRef, first, count, inOutBestT, entryTests);
    }
};

}

bool
BinnedSahHierarchy::traverseClosest(const Ray &ray, BinnedSahLeafVisitor &visitor,
    double &inOutBestT) const
{
    return traverseClosest(ray, visitor, inOutBestT, nullptr,
        BinnedSahTraversalWorkspace::INSTANCE_LEVEL);
}

bool
BinnedSahHierarchy::traverseClosest(const Ray &ray, BinnedSahLeafVisitor &visitor,
    double &inOutBestT, BinnedSahTraversalWorkspace *workspaceRef, int level) const
{
    if (nodeLinks.size() == 0 || primitiveOrder.size() == 0) {
        return true;
    }
    BinnedSahTraversalWorkspace temporary;
    BinnedSahTraversalWorkspace &scratch = workspaceRef != nullptr ? *workspaceRef : temporary;
    // Counted locally, reported once: no shared write per node.
    long int nodeVisits = 0;
    long int entryTests = 0;
    NeverStoppingVisitor loopVisitor(visitor);
    const bool completed = BinnedSahTraversal::traverseNodes(ArrayListStorage::data(nodeBounds), ArrayListStorage::data(nodeLinks),
        ArrayListStorage::data(primitiveOrder), ray,
        loopVisitor, inOutBestT, nodeVisits, entryTests,
        scratch.getNodeStack(level), scratch.getDistanceStack(level));
    RaytraceStatistics::recordInstanceLevelTraversal(scratch.getStatistics(),
        nodeVisits, entryTests);
    return completed;
}

bool
BinnedSahHierarchy::traverse(const Ray &ray, BinnedSahStoppingLeafVisitor &visitor,
    double &inOutBestT, long int &nodeVisits, long int &entryTests) const
{
    return traverse(ray, visitor, inOutBestT, nodeVisits, entryTests, nullptr,
        BinnedSahTraversalWorkspace::INSTANCE_LEVEL);
}

bool
BinnedSahHierarchy::traverse(const Ray &ray, BinnedSahStoppingLeafVisitor &visitor,
    double &inOutBestT, long int &nodeVisits, long int &entryTests,
    BinnedSahTraversalWorkspace *workspaceRef, int level) const
{
    if (nodeLinks.size() == 0 || primitiveOrder.size() == 0) {
        return true;
    }
    BinnedSahTraversalWorkspace temporary;
    BinnedSahTraversalWorkspace &scratch = workspaceRef != nullptr ? *workspaceRef : temporary;
    StoppingVisitor loopVisitor(visitor);
    return BinnedSahTraversal::traverseNodes(ArrayListStorage::data(nodeBounds), ArrayListStorage::data(nodeLinks),
        ArrayListStorage::data(primitiveOrder), ray, loopVisitor,
        inOutBestT, nodeVisits, entryTests,
        scratch.getNodeStack(level), scratch.getDistanceStack(level));
}

const java::ArrayList<double> &
BinnedSahHierarchy::getNodeBounds() const
{
    return nodeBounds;
}

const java::ArrayList<int> &
BinnedSahHierarchy::getNodeLinks() const
{
    return nodeLinks;
}

const java::ArrayList<int> &
BinnedSahHierarchy::getPrimitiveOrder() const
{
    return primitiveOrder;
}

int
BinnedSahHierarchy::getLeftOrFirst(int node) const
{
    return nodeLinks.get(2 * node);
}

int
BinnedSahHierarchy::getCount(int node) const
{
    return nodeLinks.get(2 * node + 1);
}

long int
BinnedSahHierarchy::getNodeCount() const
{
    return nodeLinks.size() / 2;
}

int
BinnedSahHierarchy::getDepth() const
{
    if (nodeLinks.size() == 0) {
        return 0;
    }
    java::ArrayList<int> pendingNodes;
    java::ArrayList<int> pendingDepths;
    pendingNodes.add(0);
    pendingDepths.add(1);
    int maximum = 0;
    while (pendingNodes.size() > 0) {
        const long int last = pendingNodes.size() - 1;
        const int node = pendingNodes.get(last);
        const int d = pendingDepths.get(last);
        pendingNodes.remove(last);
        pendingDepths.remove(last);
        if (d > maximum) {
            maximum = d;
        }
        // Only the root of an empty hierarchy is a leaf without primitives.
        if (getCount(node) == 0 && getNodeCount() > 1) {
            pendingNodes.add(getLeftOrFirst(node));
            pendingDepths.add(d + 1);
            pendingNodes.add(getLeftOrFirst(node) + 1);
            pendingDepths.add(d + 1);
        }
    }
    return maximum;
}
