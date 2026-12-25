#include <stddef.h>
#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/VSDKFatalException.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/planar/_PlanarPredicates.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/monotoneDecomposition/_Construct.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/monotoneDecomposition/_IncrementalSegmentInserter.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/monotoneDecomposition/_InsertionBatchSchedule.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/monotoneDecomposition/_RandomSegmentOrder.h"
ArrayList<_TriangulationTrapezoidQueryNode *> _Construct::queryNodes; /* Query structure */
ArrayList<_TriangulationTrapezoid *> _Construct::trapezoids;          /* Trapezoid structure */
ArrayList<_TriangulationSegment> _Construct::segments;             /* Segment table */

int _Construct::nextQueryNodeIndex;
int _Construct::nextTrapezoidIndex;

void _Construct::resetTrapezoidQueryNodes() {
    for (long i = 0; i < queryNodes.size(); i++) {
        delete queryNodes.get(i);
        queryNodes.get(i) = NULL;
    }
    nextQueryNodeIndex = 1;
}

void _Construct::resetTrapezoids() {
    for (long i = 0; i < trapezoids.size(); i++) {
        delete trapezoids.get(i);
        trapezoids.get(i) = NULL;
    }
    nextTrapezoidIndex = 1;
}

void _Construct::prepareStorage(int nseg) {
    // Keep 1-based indexing used by the original implementation.
    const int segCapacity = nseg + 1;
    const int trapCapacity = 16 * nseg + 16;
    const int queryCapacity = 32 * nseg + 32;

    // The ones of the previous polygon
    resetTrapezoids();
    resetTrapezoidQueryNodes();

    if (segments.size() != segCapacity) {
        segments.clear();
        segments.ensureCapacity(segCapacity);
        for (int i = 0; i < segCapacity; ++i) {
            segments.add(_TriangulationSegment());
        }
    }

    if (trapezoids.size() != trapCapacity) {
        trapezoids.clear();
        trapezoids.ensureCapacity(trapCapacity);
        for (int i = 0; i < trapCapacity; ++i) {
            trapezoids.add(NULL);
        }
    }

    if (queryNodes.size() != queryCapacity) {
        queryNodes.clear();
        queryNodes.ensureCapacity(queryCapacity);
        for (int i = 0; i < queryCapacity; ++i) {
            queryNodes.add(NULL);
        }
    }
}

BOOLEAN _Construct::greaterThan(Vector2Dd *firstPoint, Vector2Dd *secondPoint) {
    return firstPoint->y() > secondPoint->y() ||
           (firstPoint->y() == secondPoint->y() && firstPoint->x() > secondPoint->x());
}

BOOLEAN _Construct::lessThan(Vector2Dd *firstPoint, Vector2Dd *secondPoint) {
    return greaterThan(secondPoint, firstPoint);
}

BOOLEAN _Construct::greaterThanEqualTo(Vector2Dd *firstPoint,
                                    Vector2Dd *secondPoint) {
    return !greaterThan(secondPoint, firstPoint);
}

BOOLEAN _Construct::equalTo(Vector2Dd *firstPoint, Vector2Dd *secondPoint) {
    return firstPoint->x() == secondPoint->x() && firstPoint->y() == secondPoint->y();
}

BOOLEAN _Construct::isLeftOf(int segmentIndex, Vector2Dd *point) {
    _TriangulationSegment *s = &segments.get(segmentIndex);
    return isLeftOf(&s->getStartPoint(), &s->getEndPoint(), point);
}

BOOLEAN _Construct::isLeftOf(Vector2Dd *a, Vector2Dd *b, Vector2Dd *point) {
    if (greaterThan(b, a))
        return _PlanarPredicates::orientation(*a, *b, *point) > 0;
    return _PlanarPredicates::orientation(*b, *a, *point) > 0;
}

_TriangulationSegment &_Construct::segmentAt(int index) { return segments.get(index); }

_TriangulationTrapezoid *_Construct::trapezoidAt(int index) {
    if (index <= 0 || index >= trapezoids.size() || trapezoids.get(index) == NULL) {
        rejectContours();
    }
    return trapezoids.get(index);
}

void _Construct::rejectContours() {
    throw VSDKFatalException("The polygon has contours that cross, overlap or touch");
}

_TriangulationTrapezoidQueryNode *_Construct::allocateQueryNode() {
    if (nextQueryNodeIndex < queryNodes.size()) {
        queryNodes.get(nextQueryNodeIndex) = new _TriangulationTrapezoidQueryNode();
        return queryNodes.get(nextQueryNodeIndex++);
    }
    fprintf(stderr, "new TrapezoidQueryNode: Query-table overflow\n");
    return NULL;
}

int _Construct::allocateTrapezoidIndex() {
    if (nextTrapezoidIndex >= trapezoids.size()) {
        return -1;
    }
    return nextTrapezoidIndex++;
}

/* Initialise the query structure (Q) and the trapezoid table (T)
 * when the first segment is added to start the trapezoidation. The
 * query-tree starts out with 4 trapezoids, one S-node and 2 Y-nodes
 *
 *                4
 *   -----------------------------------
 *                \
 *      1          \        2
 *                  \
 *   -----------------------------------
 *                3
 */
_TriangulationTrapezoidQueryNode *_Construct::initQueryStructure(int segmentIndex) {
    // Step 2 of [SEID1991].3: T(S) and Q(S) for only one segment.
    _TriangulationTrapezoidQueryNode *i1;
    _TriangulationTrapezoidQueryNode *i2;
    _TriangulationTrapezoidQueryNode *i3;
    _TriangulationTrapezoidQueryNode *i4;
    _TriangulationTrapezoidQueryNode *i5;
    _TriangulationTrapezoidQueryNode *i6;
    _TriangulationTrapezoidQueryNode *i7;
    _TriangulationTrapezoidQueryNode *root;
    int t1;
    int t2;
    int t3;
    int t4;
    _TriangulationSegment *s = &segments.get(segmentIndex);

    nextQueryNodeIndex = 1;
    resetTrapezoids();
    resetTrapezoidQueryNodes();

    BOOLEAN isUpward = greaterThan(&s->getEndPoint(), &s->getStartPoint());
    i1 = allocateQueryNode();
    i1->setQueryNodeType(T_Y);
    i1->setSplitPoint(isUpward ? s->getEndPoint() : s->getStartPoint()); /* root */
    root = i1;

    i1->setRightChild(i2 = allocateQueryNode());
    i2->setQueryNodeType(T_SINK);
    i2->setParent(i1);

    i1->setLeftChild(i3 = allocateQueryNode());
    i3->setQueryNodeType(T_Y);
    i3->setSplitPoint(isUpward ? s->getStartPoint() : s->getEndPoint());
    i3->setParent(i1);

    i3->setLeftChild(i4 = allocateQueryNode());
    i4->setQueryNodeType(T_SINK);
    i4->setParent(i3);

    i3->setRightChild(i5 = allocateQueryNode());
    i5->setQueryNodeType(T_X);
    i5->setSegmentIndex(segmentIndex);
    i5->setParent(i3);

    i5->setLeftChild(i6 = allocateQueryNode());
    i6->setQueryNodeType(T_SINK);
    i6->setParent(i5);

    i5->setRightChild(i7 = allocateQueryNode());
    i7->setQueryNodeType(T_SINK);
    i7->setParent(i5);

    if (nextTrapezoidIndex >= trapezoids.size())
        return NULL;
    t1 = nextTrapezoidIndex++; /* middle left */
    trapezoids.get(t1) = new _TriangulationTrapezoid();
    if (nextTrapezoidIndex >= trapezoids.size())
        return NULL;
    t2 = nextTrapezoidIndex++; /* middle right */
    trapezoids.get(t2) = new _TriangulationTrapezoid();
    if (nextTrapezoidIndex >= trapezoids.size())
        return NULL;
    t3 = nextTrapezoidIndex++; /* bottom-most */
    trapezoids.get(t3) = new _TriangulationTrapezoid();
    if (nextTrapezoidIndex >= trapezoids.size())
        return NULL;
    t4 = nextTrapezoidIndex++; /* topmost */
    trapezoids.get(t4) = new _TriangulationTrapezoid();

    trapezoids.get(t4)->setLowerPoint(i1->getSplitPoint());
    trapezoids.get(t2)->setUpperPoint(trapezoids.get(t4)->getLowerPoint());
    trapezoids.get(t1)->setUpperPoint(trapezoids.get(t2)->getUpperPoint());
    trapezoids.get(t3)->setUpperPoint(i3->getSplitPoint());
    trapezoids.get(t2)->setLowerPoint(trapezoids.get(t3)->getUpperPoint());
    trapezoids.get(t1)->setLowerPoint(trapezoids.get(t2)->getLowerPoint());
    trapezoids.get(t4)->getUpperPoint().setY((double)(TRIANGULATION_INFINITY));
    trapezoids.get(t4)->getUpperPoint().setX((double)(TRIANGULATION_INFINITY));
    trapezoids.get(t3)->getLowerPoint().setY((double)-1 * (TRIANGULATION_INFINITY));
    trapezoids.get(t3)->getLowerPoint().setX((double)-1 * (TRIANGULATION_INFINITY));
    trapezoids.get(t2)->setLeftSegmentIndex(segmentIndex);
    trapezoids.get(t1)->setRightSegmentIndex(trapezoids.get(t2)->getLeftSegmentIndex());
    trapezoids.get(t2)->setUpperLeftTrapezoidIndex(t4);
    trapezoids.get(t1)->setUpperLeftTrapezoidIndex(trapezoids.get(t2)->getUpperLeftTrapezoidIndex());
    trapezoids.get(t2)->setLowerLeftTrapezoidIndex(t3);
    trapezoids.get(t1)->setLowerLeftTrapezoidIndex(trapezoids.get(t2)->getLowerLeftTrapezoidIndex());
    trapezoids.get(t3)->setUpperLeftTrapezoidIndex(t1);
    trapezoids.get(t4)->setLowerLeftTrapezoidIndex(trapezoids.get(t3)->getUpperLeftTrapezoidIndex());
    trapezoids.get(t3)->setUpperRightTrapezoidIndex(t2);
    trapezoids.get(t4)->setLowerRightTrapezoidIndex(trapezoids.get(t3)->getUpperRightTrapezoidIndex());

    trapezoids.get(t1)->setSinkNode(i6);
    trapezoids.get(t2)->setSinkNode(i7);
    trapezoids.get(t3)->setSinkNode(i4);
    trapezoids.get(t4)->setSinkNode(i2);

    trapezoids.get(t2)->setStatus(ST_VALID);
    trapezoids.get(t1)->setStatus(trapezoids.get(t2)->getStatus());
    trapezoids.get(t4)->setStatus(ST_VALID);
    trapezoids.get(t3)->setStatus(trapezoids.get(t4)->getStatus());

    i2->setTrapezoidIndex(t4);
    i4->setTrapezoidIndex(t3);
    i6->setTrapezoidIndex(t1);
    i7->setTrapezoidIndex(t2);

    s->setInserted(TRUE);
    return root;
}

/* Returns the trapezoid that contains the end of the segment, next to the */
/* segment. As the segment does not cross the ones of S, it only leaves each */
/* trapezoid through its lower side, or through its upper one if the segment */
/* goes up. */
int _Construct::traceSegment(_TriangulationSegment *s, int trapezoidIndex) {
    BOOLEAN isUpward = greaterThan(&s->getEndPoint(), &s->getStartPoint());
    int current = trapezoidIndex;

    for (long steps = 0; steps < trapezoids.size(); steps++) {
        _TriangulationTrapezoid *t = trapezoidAt(current);
        Vector2Dd *side = isUpward ? &t->getUpperPoint() : &t->getLowerPoint();
        BOOLEAN isBeyond = isUpward ? greaterThan(&s->getEndPoint(), side)
                                 : greaterThan(side, &s->getEndPoint());
        if (!isBeyond) {
            return current;
        }
        int left = isUpward ? t->getUpperLeftTrapezoidIndex() : t->getLowerLeftTrapezoidIndex();
        int right = isUpward ? t->getUpperRightTrapezoidIndex() : t->getLowerRightTrapezoidIndex();
        if (left > 0 && right > 0) {
            /* The two neighbours meet at the vertex of this side */
            current = isLeftOf(&s->getStartPoint(), &s->getEndPoint(), side) ? right : left;
        } else {
            current = (left > 0) ? left : right;
        }
    }
    rejectContours();
    return 0;
}

/* Step 3.2 of [SEID1991].3: traces the contours through T(S), to find the */
/* trapezoids of the endpoints of the segments that are not inserted yet. The */
/* query structure is only used where a trace starts: at a vertex of T(S), */
/* from the trapezoid that the previous trace found for it, or at the first */
/* vertex of a contour, as in the theorem 3. */
void _Construct::traceContours(int nseg) {
    int last;
    int first;
    int i;

    for (first = 1; first <= nseg; first = last + 1) {
        last = segments.get(first).getPreviousSegmentIndex();
        int current = 0;
        for (i = first; i <= last; i++) {
            _TriangulationSegment *s = &segments.get(i);
            if (s->isInserted()) {
                current = 0;
                continue;
            }
            if (current == 0) {
                current = s->getStartPointQueryNode()->locateEndpoint(&s->getStartPoint(), &s->getEndPoint());
            }
            s->setStartPointQueryNode(trapezoidAt(current)->getSinkNode());
            current = traceSegment(s, current);
            s->setEndPointQueryNode(trapezoidAt(current)->getSinkNode());
        }
    }
}

int _Construct::constructTrapezoids(int nseg) {
    int i;
    int h;
    int logStar;
    _TriangulationTrapezoidQueryNode *root;

    prepareStorage(nseg);

    root = initQueryStructure(_RandomSegmentOrder::chooseSegment());

    for (i = 1; i <= nseg; i++) {
        segments.get(i).setEndPointQueryNode(root);
        segments.get(i).setStartPointQueryNode(segments.get(i).getEndPointQueryNode());
    }

    /* Step 3 */
    logStar = _InsertionBatchSchedule::mathLogStarN(nseg);
    for (h = 1; h <= logStar; h++) {
        /* Step 3.1 */
        for (i = _InsertionBatchSchedule::mathN(nseg, h - 1) + 1;
             i <= _InsertionBatchSchedule::mathN(nseg, h); i++)
            _IncrementalSegmentInserter::addSegment(
                    _RandomSegmentOrder::chooseSegment());
        traceContours(nseg);
    }

    /* Step 4 */
    for (i = _InsertionBatchSchedule::mathN(nseg, logStar) + 1; i <= nseg; i++)
        _IncrementalSegmentInserter::addSegment(
                _RandomSegmentOrder::chooseSegment());

    return 0;
}
