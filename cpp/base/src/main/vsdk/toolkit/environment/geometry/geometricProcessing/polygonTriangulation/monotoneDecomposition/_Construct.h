#ifndef __CONSTRUCT__
#define __CONSTRUCT__

#include <cmath>
#include <cstdio>
#include <cstdlib>

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector2Dd.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/monotoneDecomposition/_TriangulationSegment.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/monotoneDecomposition/_TriangulationTrapezoid.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/monotoneDecomposition/_TriangulationTrapezoidQueryNode.h"
constexpr int T_X = 1;
constexpr int T_Y = 2;
constexpr int T_SINK = 3;

constexpr int SEGMENT_FIRST_ENDPOINT = 1;
constexpr int SEGMENT_LAST_ENDPOINT = 2;

constexpr int TRIANGULATION_INFINITY = 1 << 30;

constexpr int S_LEFT = 1;
constexpr int S_RIGHT = 2;

constexpr int ST_VALID = 1;
constexpr int ST_INVALID = 2;

/**
Trapezoidation T(S) of a set of segments and its query structure Q(S), built as
in the algorithm of [SEID1991].3.

Ownership and thread safety: the tables are static, as in the program they
come from. Their user is `MonotoneDecompositionTriangulator::triangulate`, that
empties them (`resetTrapezoids`, `resetTrapezoidQueryNodes`) when it ends, also
with an exception. They have no lock, and neither have those of `_Monotone` and
`_RandomSegmentOrder`: only one thread of the process can triangulate at a time.
*/
class _Construct {
  private:
    static int nextQueryNodeIndex;
    static int nextTrapezoidIndex;
    /// OWN: elements deleted in `_Construct::resetTrapezoidQueryNodes`.
    static java::ArrayList<_TriangulationTrapezoidQueryNode *> queryNodes;
    /// OWN: elements deleted in `_Construct::resetTrapezoids`.
    static java::ArrayList<_TriangulationTrapezoid *> trapezoids;
    static java::ArrayList<_TriangulationSegment> segments;

  public:
    /// BORROW (return): static table; its elements are deleted in `_Construct::resetTrapezoids`,
    /// never by the caller.
    static java::ArrayList<_TriangulationTrapezoid *> &getTrapezoids() { return trapezoids; }
    static java::ArrayList<_TriangulationSegment> &getSegments() { return segments; }
    static void resetTrapezoidQueryNodes();
    static void resetTrapezoids();
    static void prepareStorage(int nseg);

  private:
    /// ARENA (return): node of `_Construct::queryNodes`; deleted in
    /// `_Construct::resetTrapezoidQueryNodes`.
    static _TriangulationTrapezoidQueryNode *initQueryStructure(int segmentIndex);
    /// BORROW: `sRef`: valid during the call; never deleted here.
    static int traceSegment(_TriangulationSegment *sRef, int trapezoidIndex);
    static void traceContours(int nseg);

  public:
    /**
    Order of the points of [SEID1991].2: by y, and from left to right for the same
    y. It is exact, so two different points never have the same height.
    */
    /// BORROW: `firstPointRef`, `secondPointRef`: valid during the call; never deleted here.
    static bool greaterThan(Vector2Dd *firstPointRef, Vector2Dd *secondPointRef);
    /// BORROW: `firstPointRef`, `secondPointRef`: valid during the call; never deleted here.
    static bool equalTo(Vector2Dd *firstPointRef, Vector2Dd *secondPointRef);
    /// BORROW: `firstPointRef`, `secondPointRef`: valid during the call; never deleted here.
    static bool greaterThanEqualTo(Vector2Dd *firstPointRef,
                                   Vector2Dd *secondPointRef);
    /// BORROW: `firstPointRef`, `secondPointRef`: valid during the call; never deleted here.
    static bool lessThan(Vector2Dd *firstPointRef, Vector2Dd *secondPointRef);

    /**
    Decision of the X nodes of [SEID1991].3.
    */
    /// BORROW: `pointRef`: valid during the call; never deleted here.
    static bool isLeftOf(int segmentIndex, Vector2Dd *pointRef);

    /**
    @return true if the point is at the left of the line by the first two points,
    in any order, seen with the up direction up
    */
    /// BORROW: `aRef`, `bRef`, `pointRef`: valid during the call; never deleted here.
    static bool isLeftOf(Vector2Dd *aRef, Vector2Dd *bRef, Vector2Dd *pointRef);

    /**
    Steps 2 to 4 of [SEID1991].3. The order of the segments, step 1, has to be
    ready in _RandomSegmentOrder.
    */
    static int constructTrapezoids(int nseg);
    static _TriangulationSegment &segmentAt(int index);
    /**
    Throws a VSDKFatalException if there is no such trapezoid, which only happens
    when the contours are not valid.
    */
    /// ARENA (return): trapezoid of `_Construct::trapezoids`; deleted in
    /// `_Construct::resetTrapezoids`.
    static _TriangulationTrapezoid *trapezoidAt(int index);
    static void rejectContours();
    /// ARENA (return): node of `_Construct::queryNodes`; deleted in
    /// `_Construct::resetTrapezoidQueryNodes`.
    static _TriangulationTrapezoidQueryNode *allocateQueryNode();
    static int allocateTrapezoidIndex();
};

#endif
