//= References:                                                             =
//= [WALD2007] Wald, Ingo. "On fast Construction of SAH-based Bounding      =
//=     Volume Hierarchies". Proceedings of the 2007 IEEE Symposium on      =
//=     Interactive Ray Tracing, 2007, pp. 33-40.                           =

// Query of BinnedSahSpatialIndex, as a template over the type of the exact
// test: included by BinnedSahSpatialIndex.cpp (the PrimitiveRayTest instance
// behind `query`) and by callers of `queryWith` with their own final class.

#ifndef __BINNED_SAH_SPATIAL_INDEX_TXX__
#define __BINNED_SAH_SPATIAL_INDEX_TXX__

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/dataStructures/ArrayListStorage.h"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/BinnedSahTraversal.h"
#include "vsdk/toolkit/environment/geometry/spatialIndex/BinnedSahSpatialIndex.h"

/** Leaf visitor of one query: runs the caller's exact test */
template <class Test>
class _BinnedSahQueryVisitor {
  private:
    /// BORROW: test of the caller; valid during the call that makes this object; never deleted
    /// here.
    Test &test;
    const double minimumT;
    const bool anyHit;
    SpatialQueryResult result;
    long int tests;

  public:
    _BinnedSahQueryVisitor(Test &inTest, const double inMinimumT, const bool inAnyHit) :
        test(inTest), minimumT(inMinimumT), anyHit(inAnyHit), result(), tests(0)
    {
    }

    inline bool visit(const int primitive, double &inOutBestT)
    {
        double hitT;
        tests++;
        if ( test.test(primitive, minimumT, inOutBestT, &hitT) ) {
            inOutBestT = hitT;
            result = SpatialQueryResult(primitive, hitT);
            return anyHit;
        }
        return false;
    }

    /// BORROW: `orderRef`: primitive order array of the hierarchy; valid during the call.
    inline bool visitLeaf(const int *orderRef, int first, int count, double &inOutBestT, long int &entryTests)
    {
        return BinnedSahTraversal::visitPrimitives(*this, orderRef, first, count, inOutBestT, entryTests);
    }

    const SpatialQueryResult &getResult() const { return result; }
    long int getTests() const { return tests; }
};

/** Leaf visitor of one query by ranges: the test receives the positions of the leaf */
template <class RangeTest>
class _BinnedSahRangeVisitor {
  private:
    /// BORROW: test of the caller; valid during the call that makes this object; never deleted
    /// here.
    RangeTest &test;
    const double minimumT;
    const bool anyHit;
    bool found;
    int position;

  public:
    _BinnedSahRangeVisitor(RangeTest &inTest, const double inMinimumT, const bool inAnyHit) :
        test(inTest), minimumT(inMinimumT), anyHit(inAnyHit), found(false), position(-1)
    {
    }

    inline bool visitLeaf(const int *, const int first, const int count, double &inOutBestT, long int &entryTests)
    {
        entryTests += count;
        if ( test.testRange(first, count, minimumT, inOutBestT, anyHit, position) ) {
            found = true;
            return anyHit;
        }
        return false;
    }

    bool hasHit() const { return found; }
    int getPosition() const { return position; }
};

template <class RangeTest>
SpatialQueryResult
BinnedSahSpatialIndex::queryRangesWith(
    const Ray &ray,
    const double minimumT,
    const double maximumT,
    const SpatialQueryMode mode,
    RangeTest &test,
    SpatialIndexWorkspace &workspace) const
{
    _BinnedSahRangeVisitor<RangeTest> visitor(test, minimumT, mode == SpatialQueryMode::ANY_HIT);
    const int boundedCount = (int)hierarchy.getPrimitiveOrder().size();
    double bestT = maximumT;
    long int tests = 0;

    const int unboundedCount = (int)unboundedPrimitives.size();
    const bool stopped = unboundedCount > 0 &&
        visitor.visitLeaf(nullptr, boundedCount, unboundedCount, bestT, tests);
    if ( !stopped && hierarchy.getNodeCount() > 0 && boundedCount > 0 ) {
        long int nodeVisits = 0;
        BinnedSahTraversalWorkspace &stacks = workspace.getTraversal();
        if ( !BinnedSahTraversal::traverseNodes(
                 ArrayListStorage::data(hierarchy.getNodeBounds()),
                 ArrayListStorage::data(hierarchy.getNodeLinks()),
                 ArrayListStorage::data(hierarchy.getPrimitiveOrder()),
                 ray, visitor, bestT, nodeVisits, tests,
                 stacks.getNodeStack(BinnedSahTraversalWorkspace::INSTANCE_LEVEL),
                 stacks.getDistanceStack(BinnedSahTraversalWorkspace::INSTANCE_LEVEL)) ) {
            // Stack overflow, as in `queryWith`
            visitor.visitLeaf(nullptr, 0, boundedCount, bestT, tests);
        }
        workspace.addNodeVisits(nodeVisits);
    }
    workspace.addPrimitiveTests(tests);
    if ( !visitor.hasHit() ) {
        return SpatialQueryResult();
    }
    const int position = visitor.getPosition();
    return SpatialQueryResult(position < boundedCount
        ? hierarchy.getPrimitiveOrder().get(position) : unboundedPrimitives.get(position - boundedCount), bestT);
}

template <class Test>
SpatialQueryResult
BinnedSahSpatialIndex::queryWith(
    const Ray &ray,
    const double minimumT,
    const double maximumT,
    const SpatialQueryMode mode,
    Test &test,
    SpatialIndexWorkspace &workspace) const
{
    _BinnedSahQueryVisitor<Test> visitor(test, minimumT, mode == SpatialQueryMode::ANY_HIT);
    double bestT = maximumT;

    bool stopped = false;
    for ( long int i = 0; i < unboundedPrimitives.size() && !stopped; i++ ) {
        stopped = visitor.visit(unboundedPrimitives.get(i), bestT);
    }

    if ( !stopped && hierarchy.getNodeCount() > 0 && hierarchy.getPrimitiveOrder().size() > 0 ) {
        long int nodeVisits = 0;
        long int entryTests = 0;
        BinnedSahTraversalWorkspace &stacks = workspace.getTraversal();
        if ( !BinnedSahTraversal::traverseNodes(
                 ArrayListStorage::data(hierarchy.getNodeBounds()),
                 ArrayListStorage::data(hierarchy.getNodeLinks()),
                 ArrayListStorage::data(hierarchy.getPrimitiveOrder()),
                 ray, visitor, bestT, nodeVisits, entryTests,
                 stacks.getNodeStack(BinnedSahTraversalWorkspace::INSTANCE_LEVEL),
                 stacks.getDistanceStack(BinnedSahTraversalWorkspace::INSTANCE_LEVEL)) ) {
            // Stack overflow (not reachable while MAXIMUM_DEPTH < STACK_SIZE):
            // the bounded primitives are tested linearly instead
            for ( int primitive = 0; primitive < numberOfPrimitives; primitive++ ) {
                if ( unbounded.get(primitive) == 0 && visitor.visit(primitive, bestT) ) {
                    break;
                }
            }
        }
        workspace.addNodeVisits(nodeVisits);
    }

    workspace.addPrimitiveTests(visitor.getTests());
    return visitor.getResult();
}

#endif
