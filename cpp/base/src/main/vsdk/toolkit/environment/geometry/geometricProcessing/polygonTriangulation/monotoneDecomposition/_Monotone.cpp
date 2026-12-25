#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/planar/_PlanarPredicates.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/monotoneDecomposition/_Monotone.h"
/* Table to hold all the monotone polygons. Each monotone polygon is a */
/* circularly linked list */
java::ArrayList<_MonotoneChainNode> _Monotone::monotoneChainNodes;

/* chain init. information. This is used to decide which monotone polygon to */
/* split if there are several other polygons touching at the same vertex */
java::ArrayList<_VertexChain> _Monotone::vertexChains;

/* contains position of any vertex in the monotone chain for the polygon */
java::ArrayList<int> _Monotone::monotonePolygonEntryNode;

java::ArrayList<int> _Monotone::visitedTrapezoids;
java::ArrayList<int> _Monotone::reflexChain;

/* Trapezoids to be visited. Each one has PENDING_SIZE numbers: the monotone */
/* polygon, the trapezoid, the previous trapezoid and the direction. */
java::ArrayList<int> _Monotone::pendingTrapezoids;
static const int PENDING_SIZE = 4;

int _Monotone::nextChainNodeIndex;
int _Monotone::nextMonotonePolygonIndex;

/* A polygon with n vertices and h holes has n + 2*h - 2 triangles, so it has */
/* less than 2*n diagonals. Each diagonal adds one monotone polygon and two */
/* chain nodes. The vertices are numbered from 1. */
void _Monotone::prepareTables(int n) {
    long i;

    monotoneChainNodes.clear();
    monotoneChainNodes.ensureCapacity(5 * (long)n + 1);
    for (i = 0; i < 5 * (long)n + 1; i++) {
        monotoneChainNodes.add(_MonotoneChainNode());
    }

    vertexChains.clear();
    vertexChains.ensureCapacity((long)n + 1);
    reflexChain.clear();
    reflexChain.ensureCapacity((long)n + 1);
    for (i = 0; i < (long)n + 1; i++) {
        vertexChains.add(_VertexChain());
        reflexChain.add(0);
    }

    monotonePolygonEntryNode.clear();
    monotonePolygonEntryNode.ensureCapacity(2 * (long)n + 1);
    for (i = 0; i < 2 * (long)n + 1; i++) {
        monotonePolygonEntryNode.add(0);
    }

    pendingTrapezoids.clear();
    visitedTrapezoids.clear();
    visitedTrapezoids.ensureCapacity(_Construct::getTrapezoids().size());
    for (i = 0; i < _Construct::getTrapezoids().size(); i++) {
        visitedTrapezoids.add(0);
    }
}

int _Monotone::newMonotone(void)
/* return a new monotonePolygonEntryNode structure from the table */
{
    return ++nextMonotonePolygonIndex;
}

int _Monotone::newChainElement(void)
/* return a new chain element from the table */
{
    return ++nextChainNodeIndex;
}

/* Returns true if the edge from the base to a needs a smaller counterclockwise */
/* turn than the one to b, to reach the direction of the other point */
bool _Monotone::isCloserEdge(const Vector2Dd &base, const Vector2Dd &a,
                             const Vector2Dd &b, const Vector2Dd &other) {
    bool isSmallTurnA = _PlanarPredicates::orientation(base, a, other) >= 0;
    bool isSmallTurnB = _PlanarPredicates::orientation(base, b, other) >= 0;

    if (isSmallTurnA != isSmallTurnB)
        return isSmallTurnA;
    return _PlanarPredicates::orientation(base, b, a) > 0;
}

/* A vertex with diagonals belongs to several monotone polygons. Returns the */
/* slot of the edge of the vertex that starts the polygon where the diagonal */
/* to the other point is */
int _Monotone::findSlot(const _VertexChain &vertex, const Vector2Dd &other) {
    int slot = 0;

    for (int i = 1; i < vertex.getAdjacencySlotCount(); i++) {
        if (isCloserEdge(vertex.getPoint(),
                         vertexChains.get(vertex.getAdjacentVertexIndices()[i]).getPoint(),
                         vertexChains.get(vertex.getAdjacentVertexIndices()[slot]).getPoint(), other))
            slot = i;
    }
    return slot;
}

int _Monotone::makeNewMonotonePolygon(int mcur, int v0, int v1)
/* v0 and v1 are specified in anti-clockwise order with respect to
 * the current monotone polygon mcur. Split the current polygon into
 * two polygons using the diagonal (v0, v1)
 */
{
    int p;
    int q;
    int ip;
    int iq;
    int mnew;
    int i;
    int j;
    int nf0;
    int nf1;
    /// BORROW: `vp0Ref`, `vp1Ref`: `get`; valid in this function; never deleted here.
    _VertexChain *vp0Ref, *vp1Ref;

    if (v0 <= 0 || v1 <= 0) {
        return mcur;
    }

    vp0Ref = &vertexChains.get(v0);
    vp1Ref = &vertexChains.get(v1);

    if (vp0Ref->getAdjacencySlotCount() >= _VertexChain::SLOT_COUNT ||
        vp1Ref->getAdjacencySlotCount() >= _VertexChain::SLOT_COUNT ||
        nextMonotonePolygonIndex + 1 >= monotonePolygonEntryNode.size() ||
        nextChainNodeIndex + 2 >= monotoneChainNodes.size()) {
        _Construct::rejectContours();
    }

    mnew = newMonotone();

    ip = findSlot(*vp0Ref, vp1Ref->getPoint());
    iq = findSlot(*vp1Ref, vp0Ref->getPoint());

    p = vp0Ref->getChainNodeIndicesByAdjacency()[ip];
    q = vp1Ref->getChainNodeIndicesByAdjacency()[iq];

    /* At this stage, we have got the positions of v0 and v1 in the */
    /* desired chain. Now modify the linked lists */

    i = newChainElement(); /* for the new list */
    j = newChainElement();

    monotoneChainNodes.get(i).setVertexIndex(v0);
    monotoneChainNodes.get(j).setVertexIndex(v1);

    monotoneChainNodes.get(i).setNextNodeIndex(monotoneChainNodes.get(p).getNextNodeIndex());
    monotoneChainNodes.get(monotoneChainNodes.get(p).getNextNodeIndex()).setPreviousNodeIndex(i);
    monotoneChainNodes.get(i).setPreviousNodeIndex(j);
    monotoneChainNodes.get(j).setNextNodeIndex(i);
    monotoneChainNodes.get(j).setPreviousNodeIndex(monotoneChainNodes.get(q).getPreviousNodeIndex());
    monotoneChainNodes.get(monotoneChainNodes.get(q).getPreviousNodeIndex()).setNextNodeIndex(j);

    monotoneChainNodes.get(p).setNextNodeIndex(q);
    monotoneChainNodes.get(q).setPreviousNodeIndex(p);

    nf0 = vp0Ref->getAdjacencySlotCount();
    nf1 = vp1Ref->getAdjacencySlotCount();

    vp0Ref->getAdjacentVertexIndices()[ip] = v1;

    vp0Ref->getChainNodeIndicesByAdjacency()[nf0] = i;
    vp0Ref->getAdjacentVertexIndices()[nf0] = monotoneChainNodes.get(monotoneChainNodes.get(i).getNextNodeIndex()).getVertexIndex();
    vp1Ref->getChainNodeIndicesByAdjacency()[nf1] = j;
    vp1Ref->getAdjacentVertexIndices()[nf1] = v0;

    vp0Ref->setAdjacencySlotCount(vp0Ref->getAdjacencySlotCount() + 1);
    vp1Ref->setAdjacencySlotCount(vp1Ref->getAdjacencySlotCount() + 1);

    monotonePolygonEntryNode.get(mcur) = p;
    monotonePolygonEntryNode.get(mnew) = i;
    return mnew;
}

/* Main routine to get monotone polygons from the trapezoidation of
 * the polygon.
 */
int _Monotone::monotonateTrapezoids(int n) {
    int i;
    int trapezoidStart;

    prepareTables(n);

    /* First locate a trapezoid which lies inside the polygon */
    /* and which is triangular */
    for (i = 0; i < _Construct::getTrapezoids().size(); i++) {
        if ( _Construct::getTrapezoids().get(i) && _Construct::getTrapezoids().get(i)->insidePolygon())
            break;
    }
    if (i == _Construct::getTrapezoids().size())
        return 0;
    trapezoidStart = i;

    /* Initialise the monotonePolygonEntryNode data-structure and start spanning all the */
    /* trapezoids within the polygon */

    for (i = 1; i <= n; i++) {
        monotoneChainNodes.get(i).setPreviousNodeIndex(_Construct::segmentAt(i).getPreviousSegmentIndex());
        monotoneChainNodes.get(i).setNextNodeIndex(_Construct::segmentAt(i).getNextSegmentIndex());
        monotoneChainNodes.get(i).setVertexIndex(i);
        vertexChains.get(i).setPoint(_Construct::segmentAt(i).getStartPoint());
        vertexChains.get(i).getAdjacentVertexIndices()[0] = _Construct::segmentAt(i).getNextSegmentIndex(); /* nextNodeIndex vertex */
        vertexChains.get(i).getChainNodeIndicesByAdjacency()[0] = i;                       /* locn. of nextNodeIndex vertex */
        vertexChains.get(i).setAdjacencySlotCount(1);
    }

    nextChainNodeIndex = n;
    nextMonotonePolygonIndex = 0;
    monotonePolygonEntryNode.get(0) = 1; /* position of any vertex in the first */
                /* chain  */

    /* traverse the polygon */
    if ( _Construct::trapezoidAt(trapezoidStart)->getUpperLeftTrapezoidIndex() > 0) {
        traversePolygon(trapezoidStart, _Construct::trapezoidAt(trapezoidStart)->getUpperLeftTrapezoidIndex(),
                        TR_FROM_UP);
    } else if ( _Construct::trapezoidAt(trapezoidStart)->getLowerLeftTrapezoidIndex() > 0) {
        traversePolygon(trapezoidStart, _Construct::trapezoidAt(trapezoidStart)->getLowerLeftTrapezoidIndex(),
                        TR_FROM_DN);
    }

    /* return the number of polygons created */
    return newMonotone();
}

/* Visits all the trapezoids of the polygon, in depth but without recursion: the */
/* ones that are added to the list by a trapezoid are visited in the same order, */
/* before the previous ones of the list */
void _Monotone::traversePolygon(int trnum, int from, int dir) {
    int next[PENDING_SIZE];
    long first;
    long last;
    int i;

    visitLater(0, trnum, from, dir);
    while (pendingTrapezoids.size() > 0) {
        first = pendingTrapezoids.size() - PENDING_SIZE;
        for (i = PENDING_SIZE - 1; i >= 0; i--) {
            next[i] = pendingTrapezoids.get(first + i);
            pendingTrapezoids.remove(first + i);
        }
        visitTrapezoid(next[0], next[1], next[2], next[3]);

        last = pendingTrapezoids.size() - PENDING_SIZE;
        for (; first < last; first += PENDING_SIZE, last -= PENDING_SIZE) {
            for (i = 0; i < PENDING_SIZE; i++) {
                int value = pendingTrapezoids.get(first + i);
                pendingTrapezoids.get(first + i) = pendingTrapezoids.get(last + i);
                pendingTrapezoids.get(last + i) = value;
            }
        }
    }
}

void _Monotone::visitLater(int mcur, int trnum, int from, int dir) {
    if (trnum > 0 && !visitedTrapezoids.get(trnum)) {
        pendingTrapezoids.add(mcur);
        pendingTrapezoids.add(trnum);
        pendingTrapezoids.add(from);
        pendingTrapezoids.add(dir);
    }
}

void _Monotone::visitTrapezoid(int mcur, int trnum, int from, int dir) {
    /// BORROW: result of `_Construct::trapezoidAt`; valid in this function; never deleted here.
    _TriangulationTrapezoid *trapezoidRef;
    int mnew;
    int v0;
    int v1;

    if (visitedTrapezoids.get(trnum))
        return;
    trapezoidRef = _Construct::trapezoidAt(trnum);

    visitedTrapezoids.get(trnum) = true;

    /* We have much more information available here. */
    /* rightSegmentIndex: goes upwards   */
    /* leftSegmentIndex: goes downwards */

    /* Initially assume that dir = TR_FROM_DN (from the leftChild) */
    /* Switch v0 and v1 if necessary afterwards */

    /* special cases for triangles with cusps at the opposite ends. */
    /* take care of this first */
    if ((trapezoidRef->getUpperLeftTrapezoidIndex() <= 0) && (trapezoidRef->getUpperRightTrapezoidIndex() <= 0)) {
        if ((trapezoidRef->getLowerLeftTrapezoidIndex() > 0) && (trapezoidRef->getLowerRightTrapezoidIndex() > 0)) {
            /* downward opening triangle */
            v0 = _Construct::trapezoidAt(trapezoidRef->getLowerRightTrapezoidIndex())->getLeftSegmentIndex();
            v1 = trapezoidRef->getLeftSegmentIndex();
            if (from == trapezoidRef->getLowerRightTrapezoidIndex()) {
                mnew = makeNewMonotonePolygon(mcur, v1, v0);
                visitLater(mcur, trapezoidRef->getLowerRightTrapezoidIndex(), trnum, TR_FROM_UP);
                visitLater(mnew, trapezoidRef->getLowerLeftTrapezoidIndex(), trnum, TR_FROM_UP);
            } else {
                mnew = makeNewMonotonePolygon(mcur, v0, v1);
                visitLater(mcur, trapezoidRef->getLowerLeftTrapezoidIndex(), trnum, TR_FROM_UP);
                visitLater(mnew, trapezoidRef->getLowerRightTrapezoidIndex(), trnum, TR_FROM_UP);
            }
        } else {
            visitLater(mcur, trapezoidRef->getUpperLeftTrapezoidIndex(), trnum, TR_FROM_DN);
            visitLater(mcur, trapezoidRef->getUpperRightTrapezoidIndex(), trnum, TR_FROM_DN);
            visitLater(mcur, trapezoidRef->getLowerLeftTrapezoidIndex(), trnum, TR_FROM_UP);
            visitLater(mcur, trapezoidRef->getLowerRightTrapezoidIndex(), trnum, TR_FROM_UP);
        }
    } else if ((trapezoidRef->getLowerLeftTrapezoidIndex() <= 0) && (trapezoidRef->getLowerRightTrapezoidIndex() <= 0)) {
        if ((trapezoidRef->getUpperLeftTrapezoidIndex() > 0) && (trapezoidRef->getUpperRightTrapezoidIndex() > 0)) {
            /* upward opening triangle */
            v0 = trapezoidRef->getRightSegmentIndex();
            v1 = _Construct::trapezoidAt(trapezoidRef->getUpperLeftTrapezoidIndex())->getRightSegmentIndex();
            if (from == trapezoidRef->getUpperRightTrapezoidIndex()) {
                mnew = makeNewMonotonePolygon(mcur, v1, v0);
                visitLater(mcur, trapezoidRef->getUpperRightTrapezoidIndex(), trnum, TR_FROM_DN);
                visitLater(mnew, trapezoidRef->getUpperLeftTrapezoidIndex(), trnum, TR_FROM_DN);
            } else {
                mnew = makeNewMonotonePolygon(mcur, v0, v1);
                visitLater(mcur, trapezoidRef->getUpperLeftTrapezoidIndex(), trnum, TR_FROM_DN);
                visitLater(mnew, trapezoidRef->getUpperRightTrapezoidIndex(), trnum, TR_FROM_DN);
            }
        } else {
            visitLater(mcur, trapezoidRef->getUpperLeftTrapezoidIndex(), trnum, TR_FROM_DN);
            visitLater(mcur, trapezoidRef->getUpperRightTrapezoidIndex(), trnum, TR_FROM_DN);
            visitLater(mcur, trapezoidRef->getLowerLeftTrapezoidIndex(), trnum, TR_FROM_UP);
            visitLater(mcur, trapezoidRef->getLowerRightTrapezoidIndex(), trnum, TR_FROM_UP);
        }
    } else if ((trapezoidRef->getUpperLeftTrapezoidIndex() > 0) && (trapezoidRef->getUpperRightTrapezoidIndex() > 0)) {
        if ((trapezoidRef->getLowerLeftTrapezoidIndex() > 0) && (trapezoidRef->getLowerRightTrapezoidIndex() > 0)) {
            /* downward + upward cusps */
            v0 = _Construct::trapezoidAt(trapezoidRef->getLowerRightTrapezoidIndex())->getLeftSegmentIndex();
            v1 = _Construct::trapezoidAt(trapezoidRef->getUpperLeftTrapezoidIndex())->getRightSegmentIndex();
            if (((dir == TR_FROM_DN) && (trapezoidRef->getLowerRightTrapezoidIndex() == from)) ||
                ((dir == TR_FROM_UP) && (trapezoidRef->getUpperRightTrapezoidIndex() == from))) {
                mnew = makeNewMonotonePolygon(mcur, v1, v0);
                visitLater(mcur, trapezoidRef->getUpperRightTrapezoidIndex(), trnum, TR_FROM_DN);
                visitLater(mcur, trapezoidRef->getLowerRightTrapezoidIndex(), trnum, TR_FROM_UP);
                visitLater(mnew, trapezoidRef->getUpperLeftTrapezoidIndex(), trnum, TR_FROM_DN);
                visitLater(mnew, trapezoidRef->getLowerLeftTrapezoidIndex(), trnum, TR_FROM_UP);
            } else {
                mnew = makeNewMonotonePolygon(mcur, v0, v1);
                visitLater(mcur, trapezoidRef->getUpperLeftTrapezoidIndex(), trnum, TR_FROM_DN);
                visitLater(mcur, trapezoidRef->getLowerLeftTrapezoidIndex(), trnum, TR_FROM_UP);
                visitLater(mnew, trapezoidRef->getUpperRightTrapezoidIndex(), trnum, TR_FROM_DN);
                visitLater(mnew, trapezoidRef->getLowerRightTrapezoidIndex(), trnum, TR_FROM_UP);
            }
        } else { /* only downward cusp */
            if (_Construct::equalTo(&trapezoidRef->getLowerPoint(),
                                    &_Construct::segmentAt(trapezoidRef->getLeftSegmentIndex()).getEndPoint())) {
                v0 = _Construct::trapezoidAt(trapezoidRef->getUpperLeftTrapezoidIndex())->getRightSegmentIndex();
                v1 = _Construct::segmentAt(trapezoidRef->getLeftSegmentIndex()).getNextSegmentIndex();

                if ((dir == TR_FROM_UP) && (trapezoidRef->getUpperLeftTrapezoidIndex() == from)) {
                    mnew = makeNewMonotonePolygon(mcur, v1, v0);
                    visitLater(mcur, trapezoidRef->getUpperLeftTrapezoidIndex(), trnum, TR_FROM_DN);
                    visitLater(mnew, trapezoidRef->getLowerLeftTrapezoidIndex(), trnum, TR_FROM_UP);
                    visitLater(mnew, trapezoidRef->getUpperRightTrapezoidIndex(), trnum, TR_FROM_DN);
                    visitLater(mnew, trapezoidRef->getLowerRightTrapezoidIndex(), trnum, TR_FROM_UP);
                } else {
                    mnew = makeNewMonotonePolygon(mcur, v0, v1);
                    visitLater(mcur, trapezoidRef->getUpperRightTrapezoidIndex(), trnum, TR_FROM_DN);
                    visitLater(mcur, trapezoidRef->getLowerLeftTrapezoidIndex(), trnum, TR_FROM_UP);
                    visitLater(mcur, trapezoidRef->getLowerRightTrapezoidIndex(), trnum, TR_FROM_UP);
                    visitLater(mnew, trapezoidRef->getUpperLeftTrapezoidIndex(), trnum, TR_FROM_DN);
                }
            } else {
                v0 = trapezoidRef->getRightSegmentIndex();
                v1 = _Construct::trapezoidAt(trapezoidRef->getUpperLeftTrapezoidIndex())->getRightSegmentIndex();
                if ((dir == TR_FROM_UP) && (trapezoidRef->getUpperRightTrapezoidIndex() == from)) {
                    mnew = makeNewMonotonePolygon(mcur, v1, v0);
                    visitLater(mcur, trapezoidRef->getUpperRightTrapezoidIndex(), trnum, TR_FROM_DN);
                    visitLater(mnew, trapezoidRef->getLowerRightTrapezoidIndex(), trnum, TR_FROM_UP);
                    visitLater(mnew, trapezoidRef->getLowerLeftTrapezoidIndex(), trnum, TR_FROM_UP);
                    visitLater(mnew, trapezoidRef->getUpperLeftTrapezoidIndex(), trnum, TR_FROM_DN);
                } else {
                    mnew = makeNewMonotonePolygon(mcur, v0, v1);
                    visitLater(mcur, trapezoidRef->getUpperLeftTrapezoidIndex(), trnum, TR_FROM_DN);
                    visitLater(mcur, trapezoidRef->getLowerLeftTrapezoidIndex(), trnum, TR_FROM_UP);
                    visitLater(mcur, trapezoidRef->getLowerRightTrapezoidIndex(), trnum, TR_FROM_UP);
                    visitLater(mnew, trapezoidRef->getUpperRightTrapezoidIndex(), trnum, TR_FROM_DN);
                }
            }
        }
    } else if ((trapezoidRef->getUpperLeftTrapezoidIndex() > 0) ||
               (trapezoidRef->getUpperRightTrapezoidIndex() > 0)) /* no downward cusp */
    {
        if ((trapezoidRef->getLowerLeftTrapezoidIndex() > 0) && (trapezoidRef->getLowerRightTrapezoidIndex() > 0)) /* only upward cusp */
        {
            if (_Construct::equalTo(&trapezoidRef->getUpperPoint(),
                                    &_Construct::segmentAt(trapezoidRef->getLeftSegmentIndex()).getStartPoint())) {
                v0 = _Construct::trapezoidAt(trapezoidRef->getLowerRightTrapezoidIndex())->getLeftSegmentIndex();
                v1 = trapezoidRef->getLeftSegmentIndex();
                if (!((dir == TR_FROM_DN) && (trapezoidRef->getLowerLeftTrapezoidIndex() == from))) {
                    mnew = makeNewMonotonePolygon(mcur, v1, v0);
                    visitLater(mcur, trapezoidRef->getUpperRightTrapezoidIndex(), trnum, TR_FROM_DN);
                    visitLater(mcur, trapezoidRef->getLowerRightTrapezoidIndex(), trnum, TR_FROM_UP);
                    visitLater(mcur, trapezoidRef->getUpperLeftTrapezoidIndex(), trnum, TR_FROM_DN);
                    visitLater(mnew, trapezoidRef->getLowerLeftTrapezoidIndex(), trnum, TR_FROM_UP);
                } else {
                    mnew = makeNewMonotonePolygon(mcur, v0, v1);
                    visitLater(mcur, trapezoidRef->getLowerLeftTrapezoidIndex(), trnum, TR_FROM_UP);
                    visitLater(mnew, trapezoidRef->getUpperLeftTrapezoidIndex(), trnum, TR_FROM_DN);
                    visitLater(mnew, trapezoidRef->getUpperRightTrapezoidIndex(), trnum, TR_FROM_DN);
                    visitLater(mnew, trapezoidRef->getLowerRightTrapezoidIndex(), trnum, TR_FROM_UP);
                }
            } else {
                v0 = _Construct::trapezoidAt(trapezoidRef->getLowerRightTrapezoidIndex())->getLeftSegmentIndex();
                v1 = _Construct::segmentAt(trapezoidRef->getRightSegmentIndex()).getNextSegmentIndex();

                if ((dir == TR_FROM_DN) && (trapezoidRef->getLowerRightTrapezoidIndex() == from)) {
                    mnew = makeNewMonotonePolygon(mcur, v1, v0);
                    visitLater(mcur, trapezoidRef->getLowerRightTrapezoidIndex(), trnum, TR_FROM_UP);
                    visitLater(mnew, trapezoidRef->getUpperRightTrapezoidIndex(), trnum, TR_FROM_DN);
                    visitLater(mnew, trapezoidRef->getUpperLeftTrapezoidIndex(), trnum, TR_FROM_DN);
                    visitLater(mnew, trapezoidRef->getLowerLeftTrapezoidIndex(), trnum, TR_FROM_UP);
                } else {
                    mnew = makeNewMonotonePolygon(mcur, v0, v1);
                    visitLater(mcur, trapezoidRef->getUpperLeftTrapezoidIndex(), trnum, TR_FROM_DN);
                    visitLater(mcur, trapezoidRef->getLowerLeftTrapezoidIndex(), trnum, TR_FROM_UP);
                    visitLater(mcur, trapezoidRef->getUpperRightTrapezoidIndex(), trnum, TR_FROM_DN);
                    visitLater(mnew, trapezoidRef->getLowerRightTrapezoidIndex(), trnum, TR_FROM_UP);
                }
            }
        } else /* no cusp */
        {
            if ( _Construct::equalTo(&trapezoidRef->getUpperPoint(),
                                     &_Construct::segmentAt(trapezoidRef->getLeftSegmentIndex()).getStartPoint()) &&
                 _Construct::equalTo(&trapezoidRef->getLowerPoint(),
                                     &_Construct::segmentAt(trapezoidRef->getRightSegmentIndex()).getStartPoint())) {
                v0 = trapezoidRef->getRightSegmentIndex();
                v1 = trapezoidRef->getLeftSegmentIndex();
                if (dir == TR_FROM_UP) {
                    mnew = makeNewMonotonePolygon(mcur, v1, v0);
                    visitLater(mcur, trapezoidRef->getUpperLeftTrapezoidIndex(), trnum, TR_FROM_DN);
                    visitLater(mcur, trapezoidRef->getUpperRightTrapezoidIndex(), trnum, TR_FROM_DN);
                    visitLater(mnew, trapezoidRef->getLowerRightTrapezoidIndex(), trnum, TR_FROM_UP);
                    visitLater(mnew, trapezoidRef->getLowerLeftTrapezoidIndex(), trnum, TR_FROM_UP);
                } else {
                    mnew = makeNewMonotonePolygon(mcur, v0, v1);
                    visitLater(mcur, trapezoidRef->getLowerRightTrapezoidIndex(), trnum, TR_FROM_UP);
                    visitLater(mcur, trapezoidRef->getLowerLeftTrapezoidIndex(), trnum, TR_FROM_UP);
                    visitLater(mnew, trapezoidRef->getUpperLeftTrapezoidIndex(), trnum, TR_FROM_DN);
                    visitLater(mnew, trapezoidRef->getUpperRightTrapezoidIndex(), trnum, TR_FROM_DN);
                }
            } else if ( _Construct::equalTo(
                           &trapezoidRef->getUpperPoint(),
                           &_Construct::segmentAt(trapezoidRef->getRightSegmentIndex()).getEndPoint()) &&
                        _Construct::equalTo(
                           &trapezoidRef->getLowerPoint(),
                           &_Construct::segmentAt(trapezoidRef->getLeftSegmentIndex()).getEndPoint())) {
                v0 = _Construct::segmentAt(trapezoidRef->getRightSegmentIndex()).getNextSegmentIndex();
                v1 = _Construct::segmentAt(trapezoidRef->getLeftSegmentIndex()).getNextSegmentIndex();

                if (dir == TR_FROM_UP) {
                    mnew = makeNewMonotonePolygon(mcur, v1, v0);
                    visitLater(mcur, trapezoidRef->getUpperLeftTrapezoidIndex(), trnum, TR_FROM_DN);
                    visitLater(mcur, trapezoidRef->getUpperRightTrapezoidIndex(), trnum, TR_FROM_DN);
                    visitLater(mnew, trapezoidRef->getLowerRightTrapezoidIndex(), trnum, TR_FROM_UP);
                    visitLater(mnew, trapezoidRef->getLowerLeftTrapezoidIndex(), trnum, TR_FROM_UP);
                } else {
                    mnew = makeNewMonotonePolygon(mcur, v0, v1);
                    visitLater(mcur, trapezoidRef->getLowerRightTrapezoidIndex(), trnum, TR_FROM_UP);
                    visitLater(mcur, trapezoidRef->getLowerLeftTrapezoidIndex(), trnum, TR_FROM_UP);
                    visitLater(mnew, trapezoidRef->getUpperLeftTrapezoidIndex(), trnum, TR_FROM_DN);
                    visitLater(mnew, trapezoidRef->getUpperRightTrapezoidIndex(), trnum, TR_FROM_DN);
                }
            } else /* no split possible */
            {
                visitLater(mcur, trapezoidRef->getUpperLeftTrapezoidIndex(), trnum, TR_FROM_DN);
                visitLater(mcur, trapezoidRef->getLowerLeftTrapezoidIndex(), trnum, TR_FROM_UP);
                visitLater(mcur, trapezoidRef->getUpperRightTrapezoidIndex(), trnum, TR_FROM_DN);
                visitLater(mcur, trapezoidRef->getLowerRightTrapezoidIndex(), trnum, TR_FROM_UP);
            }
        }
    }
}

/* For each monotone polygon, find the ymax and ymin (to determine the */
/* two y-monotone chains) and pass on this monotone polygon for greedy */
/* triangulation. */
/* Take care not to triangulate duplicate monotone polygons */
int _Monotone::triangulateMonotonePolygons(int numberOfVertices,
                                           int numberOfMonotonePolygons,
                                           java::ArrayList<Triangle> &op) {
    int i;
    Vector2Dd yMaxPoint;
    Vector2Dd yMinPoint;
    int p;
    int vfirst;
    int posmax;
    int v;
    int vcount;
    bool processed;

    op.clear();
    for (i = 0; i < numberOfMonotonePolygons; i++) {
        vcount = 1;
        processed = false;
        vfirst = monotoneChainNodes.get(monotonePolygonEntryNode.get(i)).getVertexIndex();
        yMaxPoint = yMinPoint = vertexChains.get(vfirst).getPoint();
        posmax = monotonePolygonEntryNode.get(i);
        monotoneChainNodes.get(monotonePolygonEntryNode.get(i)).setMarked(true);
        p = monotoneChainNodes.get(monotonePolygonEntryNode.get(i)).getNextNodeIndex();
        while ((v = monotoneChainNodes.get(p).getVertexIndex()) != vfirst) {
            if (monotoneChainNodes.get(p).isMarked()) {
                processed = true;
                break; /* break from while */
            } else
                monotoneChainNodes.get(p).setMarked(true);

            if (_Construct::greaterThan(&vertexChains.get(v).getPoint(), &yMaxPoint)) {
                yMaxPoint = vertexChains.get(v).getPoint();
                posmax = p;
            }
            if (_Construct::lessThan(&vertexChains.get(v).getPoint(), &yMinPoint)) {
                yMinPoint = vertexChains.get(v).getPoint();
            }
            p = monotoneChainNodes.get(p).getNextNodeIndex();
            vcount++;
        }

        if (processed) /* Go to nextNodeIndex polygon */
            continue;

        if (vcount == 3) /* already a triangle */
        {
            addTriangle(numberOfVertices, monotoneChainNodes.get(p).getVertexIndex(),
                        monotoneChainNodes.get(monotoneChainNodes.get(p).getNextNodeIndex()).getVertexIndex(),
                        monotoneChainNodes.get(monotoneChainNodes.get(p).getPreviousNodeIndex()).getVertexIndex(), op);
        } else /* triangulate the polygon */
        {
            v = monotoneChainNodes.get(monotoneChainNodes.get(posmax).getNextNodeIndex()).getVertexIndex();
            if (_Construct::equalTo(&vertexChains.get(v).getPoint(),
                                    &yMinPoint)) { /* LHS is a single line */
                triangulateSinglePolygon(numberOfVertices, posmax, TRI_LHS, op);
            } else
                triangulateSinglePolygon(numberOfVertices, posmax, TRI_RHS, op);
        }
    }

    return static_cast<int>(op.size());
}

void _Monotone::addTriangle(int numberOfVertices, int v0, int v1, int v2,
                            java::ArrayList<Triangle> &op) {
    if (op.size() >= 2 * (long)numberOfVertices) {
        _Construct::rejectContours();
    }
    Triangle triangle;
    triangle.add(v0);
    triangle.add(v1);
    triangle.add(v2);
    op.add(triangle);
}

/* A greedy corner-cutting algorithm to triangulate a y-monotone
 * polygon in O(n) time.
 * Joseph O-Rourke, Computational Geometry in C.
 */
int _Monotone::triangulateSinglePolygon(int nvert, int posmax, int side,
                                        java::ArrayList<Triangle> &op) {
    // Third stage: one of the two monotone chains of the polygon is a single edge,
    // so the convex corners of the other one are cut.
    int v;
    java::ArrayList<int> &rc = reflexChain;
    int ri = 0;
    int endv;
    int tmp;
    int chainNodeIndicesByAdjacency;

    if (side == TRI_RHS) /* RHS segment is a single segment */
    {
        rc.get(0) = monotoneChainNodes.get(posmax).getVertexIndex();
        tmp = monotoneChainNodes.get(posmax).getNextNodeIndex();
        rc.get(1) = monotoneChainNodes.get(tmp).getVertexIndex();
        ri = 1;

        chainNodeIndicesByAdjacency = monotoneChainNodes.get(tmp).getNextNodeIndex();
        v = monotoneChainNodes.get(chainNodeIndicesByAdjacency).getVertexIndex();

        if ((endv = monotoneChainNodes.get(monotoneChainNodes.get(posmax).getPreviousNodeIndex()).getVertexIndex()) == 0)
            endv = nvert;
    } else /* LHS is a single segment */
    {
        tmp = monotoneChainNodes.get(posmax).getNextNodeIndex();
        rc.get(0) = monotoneChainNodes.get(tmp).getVertexIndex();
        tmp = monotoneChainNodes.get(tmp).getNextNodeIndex();
        rc.get(1) = monotoneChainNodes.get(tmp).getVertexIndex();
        ri = 1;

        chainNodeIndicesByAdjacency = monotoneChainNodes.get(tmp).getNextNodeIndex();
        v = monotoneChainNodes.get(chainNodeIndicesByAdjacency).getVertexIndex();

        endv = monotoneChainNodes.get(posmax).getVertexIndex();
    }

    while ((v != endv) || (ri > 1)) {
        if (ri >= nvert) {
            _Construct::rejectContours();
        }
        if (ri > 0) /* reflex chain is non-empty */
        {
            if ( _PlanarPredicates::orientation(vertexChains.get(v).getPoint(), vertexChains.get(rc.get(ri - 1)).getPoint(), vertexChains.get(rc.get(ri)).getPoint()) > 0) { /* convex corner: cut if off */
                addTriangle(nvert, rc.get(ri - 1), rc.get(ri), v, op);
                ri--;
            } else /* non-convex */
            {      /* add v to the chain */
                ri++;
                rc.get(ri) = v;
                chainNodeIndicesByAdjacency = monotoneChainNodes.get(chainNodeIndicesByAdjacency).getNextNodeIndex();
                v = monotoneChainNodes.get(chainNodeIndicesByAdjacency).getVertexIndex();
            }
        } else /* reflex-chain empty: add v to the */
        {      /* reflex chain and advance it  */
            rc.get(++ri) = v;
            chainNodeIndicesByAdjacency = monotoneChainNodes.get(chainNodeIndicesByAdjacency).getNextNodeIndex();
            v = monotoneChainNodes.get(chainNodeIndicesByAdjacency).getVertexIndex();
        }
    } /* end-while */

    if (ri < 1) {
        _Construct::rejectContours();
    }

    /* reached the bottom vertex. Add in the triangle formed */
    addTriangle(nvert, rc.get(ri - 1), rc.get(ri), v, op);

    return 0;
}
