#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/BinnedSahHierarchy.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"

namespace {

// Deterministic pseudo random numbers in [0, 1) (no platform rand()).
class TriangleAccelerationTestRandom {
  private:
    unsigned long state;
  public:
    explicit TriangleAccelerationTestRandom(unsigned long seed) : state(seed) {}
    double next()
    {
        state = (state * 1103515245UL + 12345UL) & 0x7fffffffUL;
        return (double)state / 2147483648.0;
    }
};

}

TEST(BinnedSahHierarchyTest, MaximumLeafSizeIsHonored) {
    // 1. Arrange
    java::ArrayList<double> boxes;
    TriangleAccelerationTestRandom random(5);
    BinnedSahHierarchy byDefault;
    BinnedSahHierarchy explicitDefault;
    for (int i = 0; i < 500; i++) {
        const double x = random.next() * 10, y = random.next() * 10, z = random.next() * 10;
        boxes.add(x); boxes.add(y); boxes.add(z);
        boxes.add(x + 0.1); boxes.add(y + 0.1); boxes.add(z + 0.1);
    }

    // Action
    byDefault.build(boxes);
    explicitDefault.build(boxes, BinnedSahHierarchy::DEFAULT_MAXIMUM_LEAF_SIZE);

    // Assert
    EXPECT_EQ(byDefault.getNodeCount(), explicitDefault.getNodeCount());

    // Action / Assert
    for (int leafSize = 1; leafSize <= 8; leafSize *= 2) {
        BinnedSahHierarchy hierarchy;
        hierarchy.build(boxes, leafSize);
        int largest = 0;
        for (long int i = 0; i < hierarchy.getNodeCount(); i++) {
            if (hierarchy.getCount((int)i) > largest) largest = hierarchy.getCount((int)i);
        }
        EXPECT_LE(largest, 2 * leafSize) << leafSize;
        if (leafSize == 1) {
            EXPECT_EQ(1, largest);
            EXPECT_EQ(2L * 500 - 1, hierarchy.getNodeCount());
        }
    }
}

namespace {

// Spheres of radius 0.5 with their centers on the x axis, at 0, 1, ..., n - 1
void
rowOfBoxes(const int n, java::ArrayList<double> &boxes)
{
    for (int i = 0; i < n; i++) {
        boxes.add(i - 0.5); boxes.add(-0.5); boxes.add(-0.5);
        boxes.add(i + 0.5); boxes.add(0.5); boxes.add(0.5);
    }
}

// Counts the visits of each primitive, and stops at a given one
class CountingVisitor : public BinnedSahStoppingLeafVisitor {
  public:
    java::ArrayList<int> visits;
    int last;
    CountingVisitor(const int n, const int inLast) : last(inLast)
    {
        for (int i = 0; i < n; i++) visits.add(0);
    }
    bool visit(int primitive, double &) override
    {
        visits.set(primitive, visits.get(primitive) + 1);
        return primitive == last;
    }
    int total() const
    {
        int sum = 0;
        for (int i = 0; i < visits.size(); i++) sum += visits.get(i);
        return sum;
    }
};

// Its first hit is the first of the row
class NearestVisitor : public BinnedSahLeafVisitor {
  public:
    int nearest;
    NearestVisitor() : nearest(-1) {}
    void visit(int primitive, double &inOutBestT) override
    {
        // The ray comes from (-10, 0, 0)
        const double t = primitive + 9.5;
        if (t < inOutBestT) {
            inOutBestT = t;
            nearest = primitive;
        }
    }
};

}

TEST(BinnedSahHierarchyTest, given_aVisitorWhichMayStop_when_traversed_then_eachCrossedBoxIsVisitedOnceUntilItStops) {
    // 1. Arrange
    const int n = 40;
    java::ArrayList<double> boxes;
    BinnedSahHierarchy hierarchy;
    const Ray alongTheRow(Vector3Dd(-10, 0, 0), Vector3Dd(1, 0, 0));
    const Ray above(Vector3Dd(-10, 0, 3), Vector3Dd(1, 0, 0));
    CountingVisitor all(n, -1);
    CountingVisitor stopped(n, 0);
    CountingVisitor missed(n, -1);
    double allBestT = 1e30, stoppedBestT = 1e30, missedBestT = 1e30;
    long int nodeVisits = 0, entryTests = 0;
    long int stoppedVisits = 0, stoppedTests = 0;
    long int missedVisits = 0, missedTests = 0;
    rowOfBoxes(n, boxes);
    hierarchy.build(boxes, 1);

    // Action
    const bool completed = hierarchy.traverse(alongTheRow, all, allBestT, nodeVisits, entryTests);
    hierarchy.traverse(alongTheRow, stopped, stoppedBestT, stoppedVisits, stoppedTests);
    hierarchy.traverse(above, missed, missedBestT, missedVisits, missedTests);

    // Assert
    EXPECT_TRUE(completed);
    for (int i = 0; i < n; i++) EXPECT_EQ(1, all.visits.get(i)) << i;
    EXPECT_EQ(n, entryTests);
    // The leaves are visited from the nearest one
    EXPECT_EQ(1, stopped.visits.get(0));
    EXPECT_LT(stopped.total(), n);
    EXPECT_LT(stoppedVisits, nodeVisits);
    EXPECT_EQ(0, missed.total());
    EXPECT_EQ(0, missedTests);
}

TEST(BinnedSahHierarchyTest, given_aRow_when_askingTheClosest_then_theOthersAreSkipped) {
    // 1. Arrange
    java::ArrayList<double> boxes;
    BinnedSahHierarchy hierarchy;
    NearestVisitor visitor;
    double bestT = 1e30;
    rowOfBoxes(40, boxes);
    hierarchy.build(boxes);

    // Action
    const bool completed =
        hierarchy.traverseClosest(Ray(Vector3Dd(-10, 0, 0), Vector3Dd(1, 0, 0)), visitor, bestT);

    // Assert
    EXPECT_TRUE(completed);
    EXPECT_EQ(0, visitor.nearest);
    EXPECT_EQ(9.5, bestT);
}

TEST(BinnedSahHierarchyTest, given_noPrimitives_when_traversed_then_nothingIsVisited) {
    // 1. Arrange
    BinnedSahHierarchy hierarchy;
    CountingVisitor visitor(1, -1);
    NearestVisitor nearest;
    const Ray ray(Vector3Dd(-10, 0, 0), Vector3Dd(1, 0, 0));
    double bestT = 7;
    long int nodeVisits = 0, entryTests = 0;
    hierarchy.build(java::ArrayList<double>());

    // Action
    const bool completed = hierarchy.traverse(ray, visitor, bestT, nodeVisits, entryTests);
    const bool closestCompleted = hierarchy.traverseClosest(ray, nearest, bestT);

    // Assert
    EXPECT_TRUE(completed);
    EXPECT_TRUE(closestCompleted);
    EXPECT_EQ(0, visitor.total());
    EXPECT_EQ(-1, nearest.nearest);
    EXPECT_EQ(7, bestT);
    EXPECT_EQ(0, nodeVisits);
    // Only the root, a leaf without primitives
    EXPECT_EQ(1, hierarchy.getNodeCount());
    EXPECT_EQ(1, hierarchy.getDepth());
}

TEST(BinnedSahHierarchyTest, given_morePrimitives_when_measured_then_theSizeGrowsWithTheNodes) {
    // 1. Arrange
    java::ArrayList<double> few;
    java::ArrayList<double> many;
    BinnedSahHierarchy small;
    BinnedSahHierarchy large;
    // Without boxes at the same place each primitive has its leaf: 2n - 1 nodes
    rowOfBoxes(10, few);
    rowOfBoxes(20, many);

    // Action
    const int emptySize = small.getSizeInBytes();
    small.build(few, 0);
    large.build(many, 0);

    // Assert
    ASSERT_EQ(19, small.getNodeCount());
    ASSERT_EQ(39, large.getNodeCount());
    // Per node: its box (6 doubles) and two links; and an integer per primitive
    EXPECT_EQ(emptySize + 19*(6*8 + 2*4) + 10*4, small.getSizeInBytes());
    EXPECT_EQ(emptySize + 39*(6*8 + 2*4) + 20*4, large.getSizeInBytes());
}
