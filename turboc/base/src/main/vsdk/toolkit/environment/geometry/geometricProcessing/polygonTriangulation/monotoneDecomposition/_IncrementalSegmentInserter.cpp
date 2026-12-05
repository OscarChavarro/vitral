// References: [SEID1991] Seidel, R. "A simple and Fast Randomized Algorithm
// for Computing Trapezoidal Decompositions and for Triangulating Polygons".

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/monotoneDecomposition/_Construct.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/monotoneDecomposition/_IncrementalSegmentInserter.h"
void _IncrementalSegmentInserter::normalizeSegmentForInsertion(_TriangulationSegment &segment,
                                                               BOOLEAN &isSwapped) {
    isSwapped = FALSE;
    if (_Construct::greaterThan(&segment.endPoint, &segment.startPoint)) {
        Vector2Dd swapPoint = segment.startPoint;
        _TriangulationTrapezoidQueryNode *tmp = segment.startPointQueryNode;
        segment.startPoint = segment.endPoint;
        segment.endPoint = swapPoint;
        segment.startPointQueryNode = segment.endPointQueryNode;
        segment.endPointQueryNode = tmp;
        isSwapped = TRUE;
    }
}

void _IncrementalSegmentInserter::updateLowerNeighbourLinksAfterSplit(
    int splitTrapIndex, int originalUpperTrapIndex) {
    int tmpDownIndex;

<<<<<<< Updated upstream
    if (((tmpDownIndex = _Construct::trapezoidAt(splitTrapIndex)->lowerLeftTrapezoidIndex) > 0) &&
        (_Construct::trapezoidAt(tmpDownIndex)->upperLeftTrapezoidIndex == originalUpperTrapIndex))
        _Construct::trapezoidAt(tmpDownIndex)->upperLeftTrapezoidIndex = splitTrapIndex;
    if (((tmpDownIndex = _Construct::trapezoidAt(splitTrapIndex)->lowerLeftTrapezoidIndex) > 0) &&
        (_Construct::trapezoidAt(tmpDownIndex)->upperRightTrapezoidIndex == originalUpperTrapIndex))
        _Construct::trapezoidAt(tmpDownIndex)->upperRightTrapezoidIndex = splitTrapIndex;

    if (((tmpDownIndex = _Construct::trapezoidAt(splitTrapIndex)->lowerRightTrapezoidIndex) > 0) &&
        (_Construct::trapezoidAt(tmpDownIndex)->upperLeftTrapezoidIndex == originalUpperTrapIndex))
        _Construct::trapezoidAt(tmpDownIndex)->upperLeftTrapezoidIndex = splitTrapIndex;
    if (((tmpDownIndex = _Construct::trapezoidAt(splitTrapIndex)->lowerRightTrapezoidIndex) > 0) &&
        (_Construct::trapezoidAt(tmpDownIndex)->upperRightTrapezoidIndex == originalUpperTrapIndex))
        _Construct::trapezoidAt(tmpDownIndex)->upperRightTrapezoidIndex = splitTrapIndex;
=======
    if (((tmpDownIndex = _Construct::trapezoids.get(splitTrapIndex)->lowerLeftTrapezoidIndex) > 0) &&
        (_Construct::trapezoids.get(tmpDownIndex)->upperLeftTrapezoidIndex == originalUpperTrapIndex))
        _Construct::trapezoids.get(tmpDownIndex)->upperLeftTrapezoidIndex = splitTrapIndex;
    if (((tmpDownIndex = _Construct::trapezoids.get(splitTrapIndex)->lowerLeftTrapezoidIndex) > 0) &&
        (_Construct::trapezoids.get(tmpDownIndex)->upperRightTrapezoidIndex == originalUpperTrapIndex))
        _Construct::trapezoids.get(tmpDownIndex)->upperRightTrapezoidIndex = splitTrapIndex;

    if (((tmpDownIndex = _Construct::trapezoids.get(splitTrapIndex)->lowerRightTrapezoidIndex) > 0) &&
        (_Construct::trapezoids.get(tmpDownIndex)->upperLeftTrapezoidIndex == originalUpperTrapIndex))
        _Construct::trapezoids.get(tmpDownIndex)->upperLeftTrapezoidIndex = splitTrapIndex;
    if (((tmpDownIndex = _Construct::trapezoids.get(splitTrapIndex)->lowerRightTrapezoidIndex) > 0) &&
        (_Construct::trapezoids.get(tmpDownIndex)->upperRightTrapezoidIndex == originalUpperTrapIndex))
        _Construct::trapezoids.get(tmpDownIndex)->upperRightTrapezoidIndex = splitTrapIndex;
>>>>>>> Stashed changes
}

int _IncrementalSegmentInserter::splitTrapezoidAtEndpoint(int segmentIndex,
                                                          _TriangulationSegment &segment,
                                                          BOOLEAN useFirstEndpoint) {
    _TriangulationTrapezoidQueryNode *upperSinkNode;
    _TriangulationTrapezoidQueryNode *lowerSinkNode;
    _TriangulationTrapezoidQueryNode *querySplitNode;
    Vector2Dd *endpoint = useFirstEndpoint ? &segment.startPoint : &segment.endPoint;
    Vector2Dd *otherEndpoint = useFirstEndpoint ? &segment.endPoint : &segment.startPoint;

    int upperTrapezoid = (useFirstEndpoint ? segment.startPointQueryNode : segment.endPointQueryNode)
                             ->locateEndpoint(endpoint, otherEndpoint);
    int splitTrapIndex = _Construct::allocateTrapezoidIndex();
    if (splitTrapIndex < 0)
        return -1;

    _Construct::trapezoids.get(splitTrapIndex) = new _TriangulationTrapezoid();
<<<<<<< Updated upstream
    _Construct::trapezoidAt(splitTrapIndex)->status = ST_VALID;
    (*_Construct::trapezoidAt(splitTrapIndex)) = (*_Construct::trapezoidAt(upperTrapezoid));

    _Construct::trapezoidAt(upperTrapezoid)->lowerPoint.y = _Construct::trapezoidAt(splitTrapIndex)->upperPoint.y =
        endpoint->y;
    _Construct::trapezoidAt(upperTrapezoid)->lowerPoint.x = _Construct::trapezoidAt(splitTrapIndex)->upperPoint.x =
        endpoint->x;

    _Construct::trapezoidAt(upperTrapezoid)->lowerLeftTrapezoidIndex = splitTrapIndex;
    _Construct::trapezoidAt(upperTrapezoid)->lowerRightTrapezoidIndex = 0;
    _Construct::trapezoidAt(splitTrapIndex)->upperLeftTrapezoidIndex = upperTrapezoid;
    _Construct::trapezoidAt(splitTrapIndex)->upperRightTrapezoidIndex = 0;
=======
    _Construct::trapezoids.get(splitTrapIndex)->status = ST_VALID;
    (*_Construct::trapezoids.get(splitTrapIndex)) = (*_Construct::trapezoids.get(upperTrapezoid));

    _Construct::trapezoids.get(upperTrapezoid)->lowerPoint.y = _Construct::trapezoids.get(splitTrapIndex)->upperPoint.y =
        endpoint->y;
    _Construct::trapezoids.get(upperTrapezoid)->lowerPoint.x = _Construct::trapezoids.get(splitTrapIndex)->upperPoint.x =
        endpoint->x;

    _Construct::trapezoids.get(upperTrapezoid)->lowerLeftTrapezoidIndex = splitTrapIndex;
    _Construct::trapezoids.get(upperTrapezoid)->lowerRightTrapezoidIndex = 0;
    _Construct::trapezoids.get(splitTrapIndex)->upperLeftTrapezoidIndex = upperTrapezoid;
    _Construct::trapezoids.get(splitTrapIndex)->upperRightTrapezoidIndex = 0;
>>>>>>> Stashed changes

    updateLowerNeighbourLinksAfterSplit(splitTrapIndex, upperTrapezoid);

    upperSinkNode = _Construct::allocateQueryNode();
    lowerSinkNode = _Construct::allocateQueryNode();
<<<<<<< Updated upstream
    querySplitNode = _Construct::trapezoidAt(upperTrapezoid)->sinkNode;
=======
    querySplitNode = _Construct::trapezoids.get(upperTrapezoid)->sinkNode;
>>>>>>> Stashed changes

    querySplitNode->queryNodeType = T_Y;
    querySplitNode->splitPoint = *endpoint;
    querySplitNode->segmentIndex = segmentIndex;
    querySplitNode->leftChild = lowerSinkNode;
    querySplitNode->rightChild = upperSinkNode;

    upperSinkNode->queryNodeType = T_SINK;
    upperSinkNode->trapezoidIndex = upperTrapezoid;
    upperSinkNode->parent = querySplitNode;

    lowerSinkNode->queryNodeType = T_SINK;
    lowerSinkNode->trapezoidIndex = splitTrapIndex;
    lowerSinkNode->parent = querySplitNode;

<<<<<<< Updated upstream
    _Construct::trapezoidAt(upperTrapezoid)->sinkNode = upperSinkNode;
    _Construct::trapezoidAt(splitTrapIndex)->sinkNode = lowerSinkNode;
=======
    _Construct::trapezoids.get(upperTrapezoid)->sinkNode = upperSinkNode;
    _Construct::trapezoids.get(splitTrapIndex)->sinkNode = lowerSinkNode;
>>>>>>> Stashed changes

    // Preserve original contract from pre-refactor code:
    // - first endpoint insertion returns the new lower trapezoid (tl)
    // - second endpoint insertion returns the upper trapezoid (tu)
    // This is required by addSegment traversal logic (tfirst/tlast semantics).
    return useFirstEndpoint ? splitTrapIndex : upperTrapezoid;
}

int _IncrementalSegmentInserter::locateOrInsertEndpointTrapezoid(
        int segmentIndex, _TriangulationSegment &segment, BOOLEAN useFirstEndpoint,
        BOOLEAN endpointAlreadyInserted, BOOLEAN &wasEndpointInserted) {
    Vector2Dd *endpoint = useFirstEndpoint ? &segment.startPoint : &segment.endPoint;
    Vector2Dd *otherEndpoint = useFirstEndpoint ? &segment.endPoint : &segment.startPoint;

    wasEndpointInserted = FALSE;
    if (endpointAlreadyInserted) {
        return (useFirstEndpoint ? segment.startPointQueryNode : segment.endPointQueryNode)
            ->locateEndpoint(endpoint, otherEndpoint);
    }

    wasEndpointInserted = TRUE;
    return splitTrapezoidAtEndpoint(segmentIndex, segment, useFirstEndpoint);
}

<<<<<<< Updated upstream
=======
BOOLEAN
_IncrementalSegmentInserter::isLeftOf(int segmentIndex, Vector2Dd *queryPoint) {
    // [SEID1991].3 X-node decision primitive: point vs segment sided-ness.
    _TriangulationSegment *s = &_Construct::segments.get(segmentIndex);
    double area;

    if (_Construct::greaterThan(&s->endPoint, &s->startPoint)) /* segments. going upwards */
    {
        if (_Construct::fpEqual(s->endPoint.y, queryPoint->y)) {
            if (queryPoint->x < s->endPoint.x)
                area = 1.0;
            else
                area = -1.0;
        } else if (_Construct::fpEqual(s->startPoint.y, queryPoint->y)) {
            if (queryPoint->x < s->startPoint.x)
                area = 1.0;
            else
                area = -1.0;
        } else
            area = _Construct::cross(s->startPoint, s->endPoint, (*queryPoint));
    } else /* v0 > v1 */
    {
        if (_Construct::fpEqual(s->endPoint.y, queryPoint->y)) {
            if (queryPoint->x < s->endPoint.x)
                area = 1.0;
            else
                area = -1.0;
        } else if (_Construct::fpEqual(s->startPoint.y, queryPoint->y)) {
            if (queryPoint->x < s->startPoint.x)
                area = 1.0;
            else
                area = -1.0;
        } else
            area = _Construct::cross(s->endPoint, s->startPoint, (*queryPoint));
    }

    if (area > 0.0)
        return TRUE;
    else
        return FALSE;
}

>>>>>>> Stashed changes
/* Returns true if the corresponding endpoint of the given segment is */
/* already inserted into the segment tree. Use the simple test of */
/* whether the segment which shares this endpoint is already inserted */
BOOLEAN _IncrementalSegmentInserter::inserted(int segmentIndex, int whichpt) {
    if (whichpt == SEGMENT_FIRST_ENDPOINT)
        return _Construct::segments.get(_Construct::segments.get(segmentIndex).previousSegmentIndex).hasBeenInserted;
    else
        return _Construct::segments.get(_Construct::segments.get(segmentIndex).nextSegmentIndex).hasBeenInserted;
}

/* Thread in the segment into the existing trapezoidation. The
 * limiting trapezoids are given by tfirst and tlast (which are the
 * trapezoids containing the two endpoints of the segment. Merges all
 * possible trapezoids which flank this segment and have been recently
 * divided because of its insertion
 */
int
_IncrementalSegmentInserter::mergeTrapezoids(int segmentIndex, int tfirst, int tlast,
                                             int side) {
    // [SEID1991].3 Merge contiguous trapezoids with compatible boundaries.
    int t;
    int tnext;
    BOOLEAN cond;
    _TriangulationTrapezoidQueryNode *ptnext;

    /* First merge polys on the LHS */
    t = tfirst;
<<<<<<< Updated upstream
    while ((t > 0) && _Construct::greaterThanEqualTo(&_Construct::trapezoidAt(t)->lowerPoint, &_Construct::trapezoidAt(tlast)->lowerPoint)) {
        if (side == S_LEFT)
            cond = ((((tnext = _Construct::trapezoidAt(t)->lowerLeftTrapezoidIndex) > 0) &&
                     (_Construct::trapezoidAt(tnext)->rightSegmentIndex == segmentIndex)) ||
                    (((tnext = _Construct::trapezoidAt(t)->lowerRightTrapezoidIndex) > 0) &&
                     (_Construct::trapezoidAt(tnext)->rightSegmentIndex == segmentIndex)));
        else
            cond = ((((tnext = _Construct::trapezoidAt(t)->lowerLeftTrapezoidIndex) > 0) &&
                     (_Construct::trapezoidAt(tnext)->leftSegmentIndex == segmentIndex)) ||
                    (((tnext = _Construct::trapezoidAt(t)->lowerRightTrapezoidIndex) > 0) &&
                     (_Construct::trapezoidAt(tnext)->leftSegmentIndex == segmentIndex)));

        if (cond) {
            if ((_Construct::trapezoidAt(t)->leftSegmentIndex == _Construct::trapezoidAt(tnext)->leftSegmentIndex) &&
                (_Construct::trapezoidAt(t)->rightSegmentIndex == _Construct::trapezoidAt(tnext)->rightSegmentIndex)) /* good neighbours */
            {                                     /* merge them */
                /* Use the upper node as the new node i.e. t */

                ptnext = _Construct::trapezoidAt(tnext)->sinkNode->parent;

                if ( ptnext->leftChild == _Construct::trapezoidAt(tnext)->sinkNode)
                    ptnext->leftChild = _Construct::trapezoidAt(t)->sinkNode;
                else
                    ptnext->rightChild = _Construct::trapezoidAt(t)->sinkNode; /* redirect parent */

                /* Change the upper neighbours of the lower trapezoids */

                if ((_Construct::trapezoidAt(t)->lowerLeftTrapezoidIndex = _Construct::trapezoidAt(tnext)->lowerLeftTrapezoidIndex) > 0) {
                    if ( _Construct::trapezoidAt(_Construct::trapezoidAt(t)->lowerLeftTrapezoidIndex)->upperLeftTrapezoidIndex == tnext)
                        _Construct::trapezoidAt(_Construct::trapezoidAt(t)->lowerLeftTrapezoidIndex)->upperLeftTrapezoidIndex = t;
                    else if ( _Construct::trapezoidAt(_Construct::trapezoidAt(t)->lowerLeftTrapezoidIndex)->upperRightTrapezoidIndex == tnext)
                            _Construct::trapezoidAt(_Construct::trapezoidAt(t)->lowerLeftTrapezoidIndex)->upperRightTrapezoidIndex = t;
                }

                if ((_Construct::trapezoidAt(t)->lowerRightTrapezoidIndex = _Construct::trapezoidAt(tnext)->lowerRightTrapezoidIndex) > 0) {
                    if ( _Construct::trapezoidAt(_Construct::trapezoidAt(t)->lowerRightTrapezoidIndex)->upperLeftTrapezoidIndex == tnext)
                        _Construct::trapezoidAt(_Construct::trapezoidAt(t)->lowerRightTrapezoidIndex)->upperLeftTrapezoidIndex = t;
                    else if ( _Construct::trapezoidAt(_Construct::trapezoidAt(t)->lowerRightTrapezoidIndex)->upperRightTrapezoidIndex == tnext)
                            _Construct::trapezoidAt(_Construct::trapezoidAt(t)->lowerRightTrapezoidIndex)->upperRightTrapezoidIndex = t;
                }

                _Construct::trapezoidAt(t)->lowerPoint = _Construct::trapezoidAt(tnext)->lowerPoint;
                _Construct::trapezoidAt(tnext)->status = ST_INVALID; /* invalidate the lower */
=======
    while ((t > 0) && _Construct::greaterThanEqualTo(&_Construct::trapezoids.get(t)->lowerPoint, &_Construct::trapezoids.get(tlast)->lowerPoint)) {
        if (side == S_LEFT)
            cond = ((((tnext = _Construct::trapezoids.get(t)->lowerLeftTrapezoidIndex) > 0) &&
                     (_Construct::trapezoids.get(tnext)->rightSegmentIndex == segmentIndex)) ||
                    (((tnext = _Construct::trapezoids.get(t)->lowerRightTrapezoidIndex) > 0) &&
                     (_Construct::trapezoids.get(tnext)->rightSegmentIndex == segmentIndex)));
        else
            cond = ((((tnext = _Construct::trapezoids.get(t)->lowerLeftTrapezoidIndex) > 0) &&
                     (_Construct::trapezoids.get(tnext)->leftSegmentIndex == segmentIndex)) ||
                    (((tnext = _Construct::trapezoids.get(t)->lowerRightTrapezoidIndex) > 0) &&
                     (_Construct::trapezoids.get(tnext)->leftSegmentIndex == segmentIndex)));

        if (cond) {
            if ((_Construct::trapezoids.get(t)->leftSegmentIndex == _Construct::trapezoids.get(tnext)->leftSegmentIndex) &&
                (_Construct::trapezoids.get(t)->rightSegmentIndex == _Construct::trapezoids.get(tnext)->rightSegmentIndex)) /* good neighbours */
            {                                     /* merge them */
                /* Use the upper node as the new node i.e. t */

                ptnext = _Construct::trapezoids.get(tnext)->sinkNode->parent;

                if ( ptnext->leftChild == _Construct::trapezoids.get(tnext)->sinkNode)
                    ptnext->leftChild = _Construct::trapezoids.get(t)->sinkNode;
                else
                    ptnext->rightChild = _Construct::trapezoids.get(t)->sinkNode; /* redirect parent */

                /* Change the upper neighbours of the lower trapezoids */

                if ((_Construct::trapezoids.get(t)->lowerLeftTrapezoidIndex = _Construct::trapezoids.get(tnext)->lowerLeftTrapezoidIndex) > 0) {
                    if ( _Construct::trapezoids.get(_Construct::trapezoids.get(t)->lowerLeftTrapezoidIndex)->upperLeftTrapezoidIndex == tnext)
                        _Construct::trapezoids.get(_Construct::trapezoids.get(t)->lowerLeftTrapezoidIndex)->upperLeftTrapezoidIndex = t;
                    else if ( _Construct::trapezoids.get(_Construct::trapezoids.get(t)->lowerLeftTrapezoidIndex)->upperRightTrapezoidIndex == tnext)
                            _Construct::trapezoids.get(_Construct::trapezoids.get(t)->lowerLeftTrapezoidIndex)->upperRightTrapezoidIndex = t;
                }

                if ((_Construct::trapezoids.get(t)->lowerRightTrapezoidIndex = _Construct::trapezoids.get(tnext)->lowerRightTrapezoidIndex) > 0) {
                    if ( _Construct::trapezoids.get(_Construct::trapezoids.get(t)->lowerRightTrapezoidIndex)->upperLeftTrapezoidIndex == tnext)
                        _Construct::trapezoids.get(_Construct::trapezoids.get(t)->lowerRightTrapezoidIndex)->upperLeftTrapezoidIndex = t;
                    else if ( _Construct::trapezoids.get(_Construct::trapezoids.get(t)->lowerRightTrapezoidIndex)->upperRightTrapezoidIndex == tnext)
                            _Construct::trapezoids.get(_Construct::trapezoids.get(t)->lowerRightTrapezoidIndex)->upperRightTrapezoidIndex = t;
                }

                _Construct::trapezoids.get(t)->lowerPoint = _Construct::trapezoids.get(tnext)->lowerPoint;
                _Construct::trapezoids.get(tnext)->status = ST_INVALID; /* invalidate the lower */
>>>>>>> Stashed changes
                                               /* trapezium */
            } else                             /* not good neighbours */
                t = tnext;
        } else /* do not satisfy the outer if */
            t = tnext;

    } /* end-while */

    return 0;
}

/* Add in the new segment into the trapezoidation and update Q and T
 * structures. First locate the two endpoints of the segment in the
 * Q-structure. Then start from the topmost trapezoid and go down to
 * the  lower trapezoid dividing all the trapezoids in between .
 */
int
_IncrementalSegmentInserter::addSegment(int segmentIndex) {
    // [SEID1991].3 Incremental threading of one segment through T(S).
    _TriangulationSegment s;
    /*Segment *so = &Construct::segments[segmentIndex];*/
    _TriangulationTrapezoidQueryNode *sk;
    int tfirst;
    int tlast /*, tnext*/;
    int tfirstr = 0;
    int tlastr = 0;
    int tfirstl;
    int tlastl;
    _TriangulationTrapezoidQueryNode *i1;
    _TriangulationTrapezoidQueryNode *i2;
    int t;
    int tn;
    int tribot = 0;
    BOOLEAN isSwapped = FALSE;
    int tmptriseg;

    s = _Construct::segments.get(segmentIndex);
    normalizeSegmentForInsertion(s, isSwapped);

    BOOLEAN insertedFirstEndpoint;
    const BOOLEAN endpoint0AlreadyInserted =
        (isSwapped) ? inserted(segmentIndex, SEGMENT_LAST_ENDPOINT)
                    : inserted(segmentIndex, SEGMENT_FIRST_ENDPOINT);
    tfirst = locateOrInsertEndpointTrapezoid(segmentIndex, s, TRUE,
                                             endpoint0AlreadyInserted,
                                             insertedFirstEndpoint);
    if (tfirst < 0)
        return -1;

    BOOLEAN insertedLastEndpoint;
    const BOOLEAN endpoint1AlreadyInserted =
        (isSwapped) ? inserted(segmentIndex, SEGMENT_FIRST_ENDPOINT)
                    : inserted(segmentIndex, SEGMENT_LAST_ENDPOINT);
    tlast = locateOrInsertEndpointTrapezoid(segmentIndex, s, FALSE,
                                            endpoint1AlreadyInserted,
                                            insertedLastEndpoint);
    if (tlast < 0)
        return -1;
    tribot = insertedLastEndpoint ? 0 : 1;

    /* Thread the segment into the query tree creating a new X-node */
    /* First, split all the trapezoids which are intersected by s into */
    /* two */

    t = tfirst; /* topmost trapezoid */

<<<<<<< Updated upstream
    while ((t > 0) && _Construct::greaterThanEqualTo(&_Construct::trapezoidAt(t)->lowerPoint, &_Construct::trapezoidAt(tlast)->lowerPoint))
=======
    while ((t > 0) && _Construct::greaterThanEqualTo(&_Construct::trapezoids.get(t)->lowerPoint, &_Construct::trapezoids.get(tlast)->lowerPoint))
>>>>>>> Stashed changes
    /* traverse from top to bot */
    {
        int savedTrapezoidIndex;
        int savedNewTrapezoidIndex;
<<<<<<< Updated upstream
        sk = _Construct::trapezoidAt(t)->sinkNode;
=======
        sk = _Construct::trapezoids.get(t)->sinkNode;
>>>>>>> Stashed changes
        i1 = _Construct::allocateQueryNode(); /* left trapezoid sinkNode */
        i2 = _Construct::allocateQueryNode(); /* right trapezoid sinkNode */

        sk->queryNodeType = T_X;
        sk->segmentIndex = segmentIndex;
        sk->leftChild = i1;
        sk->rightChild = i2;

        i1->queryNodeType = T_SINK; /* left trapezoid (use existing one) */
        i1->trapezoidIndex = t;
        i1->parent = sk;

        i2->queryNodeType = T_SINK; /* right trapezoid (allocate new) */
        tn = _Construct::allocateTrapezoidIndex();
        if (tn < 0)
            return -1;
        _Construct::trapezoids.get(tn) = new _TriangulationTrapezoid();
        i2->trapezoidIndex = tn;
<<<<<<< Updated upstream
        _Construct::trapezoidAt(tn)->status = ST_VALID;
=======
        _Construct::trapezoids.get(tn)->status = ST_VALID;
>>>>>>> Stashed changes
        i2->parent = sk;

        if (t == tfirst)
            tfirstr = tn;
<<<<<<< Updated upstream
        if (_Construct::equalTo(&_Construct::trapezoidAt(t)->lowerPoint, &_Construct::trapezoidAt(tlast)->lowerPoint))
            tlastr = tn;

        (*_Construct::trapezoidAt(tn)) = (*_Construct::trapezoidAt(t));
        _Construct::trapezoidAt(t)->sinkNode = i1;
        _Construct::trapezoidAt(tn)->sinkNode = i2;
=======
        if (_Construct::equalTo(&_Construct::trapezoids.get(t)->lowerPoint, &_Construct::trapezoids.get(tlast)->lowerPoint))
            tlastr = tn;

        (*_Construct::trapezoids.get(tn)) = (*_Construct::trapezoids.get(t));
        _Construct::trapezoids.get(t)->sinkNode = i1;
        _Construct::trapezoids.get(tn)->sinkNode = i2;
>>>>>>> Stashed changes
        savedTrapezoidIndex = t;
        savedNewTrapezoidIndex = tn;

        /* error */

<<<<<<< Updated upstream
        if ((_Construct::trapezoidAt(t)->lowerLeftTrapezoidIndex <= 0) && (_Construct::trapezoidAt(t)->lowerRightTrapezoidIndex <= 0)) /* case cannot arise */
=======
        if ((_Construct::trapezoids.get(t)->lowerLeftTrapezoidIndex <= 0) && (_Construct::trapezoids.get(t)->lowerRightTrapezoidIndex <= 0)) /* case cannot arise */
>>>>>>> Stashed changes
        {
            fprintf(stderr, "addSegment: error\n");
            break;
        }

        /* only one trapezoid below. partition t into two and make the */
        /* two resulting trapezoids t and tn as the upper neighbours of */
        /* the sole lower trapezoid */

<<<<<<< Updated upstream
        else if ((_Construct::trapezoidAt(t)->lowerLeftTrapezoidIndex > 0) &&
                 (_Construct::trapezoidAt(t)->lowerRightTrapezoidIndex <= 0)) { /* Only one trapezoid below */
            if ((_Construct::trapezoidAt(t)->upperLeftTrapezoidIndex > 0) &&
                (_Construct::trapezoidAt(t)->upperRightTrapezoidIndex > 0)) {    /* continuation of a chain from abv. */
                if ( _Construct::trapezoidAt(t)->savedUpperNeighborIndex > 0) /* three upper neighbours */
                {
                    if ( _Construct::trapezoidAt(t)->savedUpperNeighborSide == S_LEFT) {
                        _Construct::trapezoidAt(tn)->upperLeftTrapezoidIndex = _Construct::trapezoidAt(t)->upperRightTrapezoidIndex;
                        _Construct::trapezoidAt(t)->upperRightTrapezoidIndex = -1;
                        _Construct::trapezoidAt(tn)->upperRightTrapezoidIndex = _Construct::trapezoidAt(t)->savedUpperNeighborIndex;

                        _Construct::trapezoidAt(_Construct::trapezoidAt(t)->upperLeftTrapezoidIndex)->lowerLeftTrapezoidIndex = t;
                        _Construct::trapezoidAt(_Construct::trapezoidAt(tn)->upperLeftTrapezoidIndex)->lowerLeftTrapezoidIndex = tn;
                        _Construct::trapezoidAt(_Construct::trapezoidAt(tn)->upperRightTrapezoidIndex)->lowerLeftTrapezoidIndex = tn;
                    } else /* intersects in the right */
                    {
                        _Construct::trapezoidAt(tn)->upperRightTrapezoidIndex = -1;
                        _Construct::trapezoidAt(tn)->upperLeftTrapezoidIndex = _Construct::trapezoidAt(t)->upperRightTrapezoidIndex;
                        _Construct::trapezoidAt(t)->upperRightTrapezoidIndex = _Construct::trapezoidAt(t)->upperLeftTrapezoidIndex;
                        _Construct::trapezoidAt(t)->upperLeftTrapezoidIndex = _Construct::trapezoidAt(t)->savedUpperNeighborIndex;

                        _Construct::trapezoidAt(_Construct::trapezoidAt(t)->upperLeftTrapezoidIndex)->lowerLeftTrapezoidIndex = t;
                        _Construct::trapezoidAt(_Construct::trapezoidAt(t)->upperRightTrapezoidIndex)->lowerLeftTrapezoidIndex = t;
                        _Construct::trapezoidAt(_Construct::trapezoidAt(tn)->upperLeftTrapezoidIndex)->lowerLeftTrapezoidIndex = tn;
                    }

                    _Construct::trapezoidAt(t)->savedUpperNeighborIndex = _Construct::trapezoidAt(tn)->savedUpperNeighborIndex = 0;
                } else /* No usave.... simple case */
                {
                    _Construct::trapezoidAt(tn)->upperLeftTrapezoidIndex = _Construct::trapezoidAt(t)->upperRightTrapezoidIndex;
                    _Construct::trapezoidAt(t)->upperRightTrapezoidIndex = _Construct::trapezoidAt(tn)->upperRightTrapezoidIndex = -1;
                    _Construct::trapezoidAt(_Construct::trapezoidAt(tn)->upperLeftTrapezoidIndex)->lowerLeftTrapezoidIndex = tn;
                }
            } else { /* fresh segments. or upward cusp */
                int tmpUpperIndex = _Construct::trapezoidAt(t)->upperLeftTrapezoidIndex;
                int td0;
                int td1;

                td0 = _Construct::trapezoidAt(tmpUpperIndex)->lowerLeftTrapezoidIndex;
                td1 = _Construct::trapezoidAt(tmpUpperIndex)->lowerRightTrapezoidIndex;
                if (td0 > 0 && td1 > 0) { /* upward cusp */
                    if ((_Construct::trapezoidAt(td0)->rightSegmentIndex > 0) &&
                        !_Construct::isLeftOf(_Construct::trapezoidAt(td0)->rightSegmentIndex, &s.endPoint)) {
                        _Construct::trapezoidAt(t)->upperLeftTrapezoidIndex = _Construct::trapezoidAt(t)->upperRightTrapezoidIndex = _Construct::trapezoidAt(tn)->upperRightTrapezoidIndex = -1;
                        _Construct::trapezoidAt(_Construct::trapezoidAt(tn)->upperLeftTrapezoidIndex)->lowerRightTrapezoidIndex = tn;
                    } else /* cusp going leftwards */
                    {
                        _Construct::trapezoidAt(tn)->upperLeftTrapezoidIndex = _Construct::trapezoidAt(tn)->upperRightTrapezoidIndex = _Construct::trapezoidAt(t)->upperRightTrapezoidIndex = -1;
                        _Construct::trapezoidAt(_Construct::trapezoidAt(t)->upperLeftTrapezoidIndex)->lowerLeftTrapezoidIndex = t;
                    }
                } else /* fresh segment */
                {
                    _Construct::trapezoidAt(_Construct::trapezoidAt(t)->upperLeftTrapezoidIndex)->lowerLeftTrapezoidIndex = t;
                    _Construct::trapezoidAt(_Construct::trapezoidAt(t)->upperLeftTrapezoidIndex)->lowerRightTrapezoidIndex = tn;
                }
            }

            if ( _Construct::equalTo(&_Construct::trapezoidAt(t)->lowerPoint, &_Construct::trapezoidAt(tlast)->lowerPoint) &&
=======
        else if ((_Construct::trapezoids.get(t)->lowerLeftTrapezoidIndex > 0) &&
                 (_Construct::trapezoids.get(t)->lowerRightTrapezoidIndex <= 0)) { /* Only one trapezoid below */
            if ((_Construct::trapezoids.get(t)->upperLeftTrapezoidIndex > 0) &&
                (_Construct::trapezoids.get(t)->upperRightTrapezoidIndex > 0)) {    /* continuation of a chain from abv. */
                if ( _Construct::trapezoids.get(t)->savedUpperNeighborIndex > 0) /* three upper neighbours */
                {
                    if ( _Construct::trapezoids.get(t)->savedUpperNeighborSide == S_LEFT) {
                        _Construct::trapezoids.get(tn)->upperLeftTrapezoidIndex = _Construct::trapezoids.get(t)->upperRightTrapezoidIndex;
                        _Construct::trapezoids.get(t)->upperRightTrapezoidIndex = -1;
                        _Construct::trapezoids.get(tn)->upperRightTrapezoidIndex = _Construct::trapezoids.get(t)->savedUpperNeighborIndex;

                        _Construct::trapezoids.get(_Construct::trapezoids.get(t)->upperLeftTrapezoidIndex)->lowerLeftTrapezoidIndex = t;
                        _Construct::trapezoids.get(_Construct::trapezoids.get(tn)->upperLeftTrapezoidIndex)->lowerLeftTrapezoidIndex = tn;
                        _Construct::trapezoids.get(_Construct::trapezoids.get(tn)->upperRightTrapezoidIndex)->lowerLeftTrapezoidIndex = tn;
                    } else /* intersects in the right */
                    {
                        _Construct::trapezoids.get(tn)->upperRightTrapezoidIndex = -1;
                        _Construct::trapezoids.get(tn)->upperLeftTrapezoidIndex = _Construct::trapezoids.get(t)->upperRightTrapezoidIndex;
                        _Construct::trapezoids.get(t)->upperRightTrapezoidIndex = _Construct::trapezoids.get(t)->upperLeftTrapezoidIndex;
                        _Construct::trapezoids.get(t)->upperLeftTrapezoidIndex = _Construct::trapezoids.get(t)->savedUpperNeighborIndex;

                        _Construct::trapezoids.get(_Construct::trapezoids.get(t)->upperLeftTrapezoidIndex)->lowerLeftTrapezoidIndex = t;
                        _Construct::trapezoids.get(_Construct::trapezoids.get(t)->upperRightTrapezoidIndex)->lowerLeftTrapezoidIndex = t;
                        _Construct::trapezoids.get(_Construct::trapezoids.get(tn)->upperLeftTrapezoidIndex)->lowerLeftTrapezoidIndex = tn;
                    }

                    _Construct::trapezoids.get(t)->savedUpperNeighborIndex = _Construct::trapezoids.get(tn)->savedUpperNeighborIndex = 0;
                } else /* No usave.... simple case */
                {
                    _Construct::trapezoids.get(tn)->upperLeftTrapezoidIndex = _Construct::trapezoids.get(t)->upperRightTrapezoidIndex;
                    _Construct::trapezoids.get(t)->upperRightTrapezoidIndex = _Construct::trapezoids.get(tn)->upperRightTrapezoidIndex = -1;
                    _Construct::trapezoids.get(_Construct::trapezoids.get(tn)->upperLeftTrapezoidIndex)->lowerLeftTrapezoidIndex = tn;
                }
            } else { /* fresh segments. or upward cusp */
                int tmpUpperIndex = _Construct::trapezoids.get(t)->upperLeftTrapezoidIndex;
                int td0;
                int td1;

                td0 = _Construct::trapezoids.get(tmpUpperIndex)->lowerLeftTrapezoidIndex;
                td1 = _Construct::trapezoids.get(tmpUpperIndex)->lowerRightTrapezoidIndex;
                if (td0 > 0 && td1 > 0) { /* upward cusp */
                    if ((_Construct::trapezoids.get(td0)->rightSegmentIndex > 0) &&
                        !isLeftOf(_Construct::trapezoids.get(td0)->rightSegmentIndex, &s.endPoint)) {
                        _Construct::trapezoids.get(t)->upperLeftTrapezoidIndex = _Construct::trapezoids.get(t)->upperRightTrapezoidIndex = _Construct::trapezoids.get(tn)->upperRightTrapezoidIndex = -1;
                        _Construct::trapezoids.get(_Construct::trapezoids.get(tn)->upperLeftTrapezoidIndex)->lowerRightTrapezoidIndex = tn;
                    } else /* cusp going leftwards */
                    {
                        _Construct::trapezoids.get(tn)->upperLeftTrapezoidIndex = _Construct::trapezoids.get(tn)->upperRightTrapezoidIndex = _Construct::trapezoids.get(t)->upperRightTrapezoidIndex = -1;
                        _Construct::trapezoids.get(_Construct::trapezoids.get(t)->upperLeftTrapezoidIndex)->lowerLeftTrapezoidIndex = t;
                    }
                } else /* fresh segment */
                {
                    _Construct::trapezoids.get(_Construct::trapezoids.get(t)->upperLeftTrapezoidIndex)->lowerLeftTrapezoidIndex = t;
                    _Construct::trapezoids.get(_Construct::trapezoids.get(t)->upperLeftTrapezoidIndex)->lowerRightTrapezoidIndex = tn;
                }
            }

            if ( _Construct::fpEqual(_Construct::trapezoids.get(t)->lowerPoint.y, _Construct::trapezoids.get(tlast)->lowerPoint.y) &&
                 _Construct::fpEqual(_Construct::trapezoids.get(t)->lowerPoint.x, _Construct::trapezoids.get(tlast)->lowerPoint.x) &&
>>>>>>> Stashed changes
                 tribot) { /* bottom forms a triangle */

                if (isSwapped)
                    tmptriseg = _Construct::segments.get(segmentIndex).previousSegmentIndex;
                else
                    tmptriseg = _Construct::segments.get(segmentIndex).nextSegmentIndex;

                if ((tmptriseg > 0) && _Construct::isLeftOf(tmptriseg, &s.startPoint)) {
                    /* L-R downward cusp */
<<<<<<< Updated upstream
                    _Construct::trapezoidAt(_Construct::trapezoidAt(t)->lowerLeftTrapezoidIndex)->upperLeftTrapezoidIndex = t;
                    _Construct::trapezoidAt(tn)->lowerLeftTrapezoidIndex = _Construct::trapezoidAt(tn)->lowerRightTrapezoidIndex = -1;
                } else {
                    /* R-L downward cusp */
                    _Construct::trapezoidAt(_Construct::trapezoidAt(tn)->lowerLeftTrapezoidIndex)->upperRightTrapezoidIndex = tn;
                    _Construct::trapezoidAt(t)->lowerLeftTrapezoidIndex = _Construct::trapezoidAt(t)->lowerRightTrapezoidIndex = -1;
                }
            } else {
                if ((_Construct::trapezoidAt(_Construct::trapezoidAt(t)->lowerLeftTrapezoidIndex)->upperLeftTrapezoidIndex > 0) && (_Construct::trapezoidAt(_Construct::trapezoidAt(t)->lowerLeftTrapezoidIndex)->upperRightTrapezoidIndex > 0)) {
                    if ( _Construct::trapezoidAt(_Construct::trapezoidAt(t)->lowerLeftTrapezoidIndex)->upperLeftTrapezoidIndex == t) /* passes thru LHS */
                    {
                        _Construct::trapezoidAt(_Construct::trapezoidAt(t)->lowerLeftTrapezoidIndex)->savedUpperNeighborIndex = _Construct::trapezoidAt(_Construct::trapezoidAt(t)->lowerLeftTrapezoidIndex)->upperRightTrapezoidIndex;
                        _Construct::trapezoidAt(_Construct::trapezoidAt(t)->lowerLeftTrapezoidIndex)->savedUpperNeighborSide = S_LEFT;
                    } else {
                        _Construct::trapezoidAt(_Construct::trapezoidAt(t)->lowerLeftTrapezoidIndex)->savedUpperNeighborIndex = _Construct::trapezoidAt(_Construct::trapezoidAt(t)->lowerLeftTrapezoidIndex)->upperLeftTrapezoidIndex;
                        _Construct::trapezoidAt(_Construct::trapezoidAt(t)->lowerLeftTrapezoidIndex)->savedUpperNeighborSide = S_RIGHT;
                    }
                }
                _Construct::trapezoidAt(_Construct::trapezoidAt(t)->lowerLeftTrapezoidIndex)->upperLeftTrapezoidIndex = t;
                _Construct::trapezoidAt(_Construct::trapezoidAt(t)->lowerLeftTrapezoidIndex)->upperRightTrapezoidIndex = tn;
            }

            t = _Construct::trapezoidAt(t)->lowerLeftTrapezoidIndex;
        }

        else if ((_Construct::trapezoidAt(t)->lowerLeftTrapezoidIndex <= 0) &&
                 (_Construct::trapezoidAt(t)->lowerRightTrapezoidIndex > 0)) { /* Only one trapezoid below */
            if ((_Construct::trapezoidAt(t)->upperLeftTrapezoidIndex > 0) &&
                (_Construct::trapezoidAt(t)->upperRightTrapezoidIndex > 0)) {    /* continuation of a chain from abv. */
                if ( _Construct::trapezoidAt(t)->savedUpperNeighborIndex > 0) /* three upper neighbours */
                {
                    if ( _Construct::trapezoidAt(t)->savedUpperNeighborSide == S_LEFT) {
                        _Construct::trapezoidAt(tn)->upperLeftTrapezoidIndex = _Construct::trapezoidAt(t)->upperRightTrapezoidIndex;
                        _Construct::trapezoidAt(t)->upperRightTrapezoidIndex = -1;
                        _Construct::trapezoidAt(tn)->upperRightTrapezoidIndex = _Construct::trapezoidAt(t)->savedUpperNeighborIndex;

                        _Construct::trapezoidAt(_Construct::trapezoidAt(t)->upperLeftTrapezoidIndex)->lowerLeftTrapezoidIndex = t;
                        _Construct::trapezoidAt(_Construct::trapezoidAt(tn)->upperLeftTrapezoidIndex)->lowerLeftTrapezoidIndex = tn;
                        _Construct::trapezoidAt(_Construct::trapezoidAt(tn)->upperRightTrapezoidIndex)->lowerLeftTrapezoidIndex = tn;
                    } else /* intersects in the right */
                    {
                        _Construct::trapezoidAt(tn)->upperRightTrapezoidIndex = -1;
                        _Construct::trapezoidAt(tn)->upperLeftTrapezoidIndex = _Construct::trapezoidAt(t)->upperRightTrapezoidIndex;
                        _Construct::trapezoidAt(t)->upperRightTrapezoidIndex = _Construct::trapezoidAt(t)->upperLeftTrapezoidIndex;
                        _Construct::trapezoidAt(t)->upperLeftTrapezoidIndex = _Construct::trapezoidAt(t)->savedUpperNeighborIndex;

                        _Construct::trapezoidAt(_Construct::trapezoidAt(t)->upperLeftTrapezoidIndex)->lowerLeftTrapezoidIndex = t;
                        _Construct::trapezoidAt(_Construct::trapezoidAt(t)->upperRightTrapezoidIndex)->lowerLeftTrapezoidIndex = t;
                        _Construct::trapezoidAt(_Construct::trapezoidAt(tn)->upperLeftTrapezoidIndex)->lowerLeftTrapezoidIndex = tn;
                    }

                    _Construct::trapezoidAt(t)->savedUpperNeighborIndex = _Construct::trapezoidAt(tn)->savedUpperNeighborIndex = 0;
                } else /* No usave.... simple case */
                {
                    _Construct::trapezoidAt(tn)->upperLeftTrapezoidIndex = _Construct::trapezoidAt(t)->upperRightTrapezoidIndex;
                    _Construct::trapezoidAt(t)->upperRightTrapezoidIndex = _Construct::trapezoidAt(tn)->upperRightTrapezoidIndex = -1;
                    _Construct::trapezoidAt(_Construct::trapezoidAt(tn)->upperLeftTrapezoidIndex)->lowerLeftTrapezoidIndex = tn;
                }
            } else { /* fresh segments. or upward cusp */
                int tmpUpperIndex = _Construct::trapezoidAt(t)->upperLeftTrapezoidIndex;
                int td0;
                int td1;

                td0 = _Construct::trapezoidAt(tmpUpperIndex)->lowerLeftTrapezoidIndex;
                td1 = _Construct::trapezoidAt(tmpUpperIndex)->lowerRightTrapezoidIndex;
                if (td0 > 0 && td1 > 0) { /* upward cusp */
                    if ((_Construct::trapezoidAt(td0)->rightSegmentIndex > 0) &&
                        !_Construct::isLeftOf(_Construct::trapezoidAt(td0)->rightSegmentIndex, &s.endPoint)) {
                        _Construct::trapezoidAt(t)->upperLeftTrapezoidIndex = _Construct::trapezoidAt(t)->upperRightTrapezoidIndex = _Construct::trapezoidAt(tn)->upperRightTrapezoidIndex = -1;
                        _Construct::trapezoidAt(_Construct::trapezoidAt(tn)->upperLeftTrapezoidIndex)->lowerRightTrapezoidIndex = tn;
                    } else {
                        _Construct::trapezoidAt(tn)->upperLeftTrapezoidIndex = _Construct::trapezoidAt(tn)->upperRightTrapezoidIndex = _Construct::trapezoidAt(t)->upperRightTrapezoidIndex = -1;
                        _Construct::trapezoidAt(_Construct::trapezoidAt(t)->upperLeftTrapezoidIndex)->lowerLeftTrapezoidIndex = t;
                    }
                } else /* fresh segment */
                {
                    _Construct::trapezoidAt(_Construct::trapezoidAt(t)->upperLeftTrapezoidIndex)->lowerLeftTrapezoidIndex = t;
                    _Construct::trapezoidAt(_Construct::trapezoidAt(t)->upperLeftTrapezoidIndex)->lowerRightTrapezoidIndex = tn;
                }
            }

            if ( _Construct::equalTo(&_Construct::trapezoidAt(t)->lowerPoint, &_Construct::trapezoidAt(tlast)->lowerPoint) &&
=======
                    _Construct::trapezoids.get(_Construct::trapezoids.get(t)->lowerLeftTrapezoidIndex)->upperLeftTrapezoidIndex = t;
                    _Construct::trapezoids.get(tn)->lowerLeftTrapezoidIndex = _Construct::trapezoids.get(tn)->lowerRightTrapezoidIndex = -1;
                } else {
                    /* R-L downward cusp */
                    _Construct::trapezoids.get(_Construct::trapezoids.get(tn)->lowerLeftTrapezoidIndex)->upperRightTrapezoidIndex = tn;
                    _Construct::trapezoids.get(t)->lowerLeftTrapezoidIndex = _Construct::trapezoids.get(t)->lowerRightTrapezoidIndex = -1;
                }
            } else {
                if ((_Construct::trapezoids.get(_Construct::trapezoids.get(t)->lowerLeftTrapezoidIndex)->upperLeftTrapezoidIndex > 0) && (_Construct::trapezoids.get(_Construct::trapezoids.get(t)->lowerLeftTrapezoidIndex)->upperRightTrapezoidIndex > 0)) {
                    if ( _Construct::trapezoids.get(_Construct::trapezoids.get(t)->lowerLeftTrapezoidIndex)->upperLeftTrapezoidIndex == t) /* passes thru LHS */
                    {
                        _Construct::trapezoids.get(_Construct::trapezoids.get(t)->lowerLeftTrapezoidIndex)->savedUpperNeighborIndex = _Construct::trapezoids.get(_Construct::trapezoids.get(t)->lowerLeftTrapezoidIndex)->upperRightTrapezoidIndex;
                        _Construct::trapezoids.get(_Construct::trapezoids.get(t)->lowerLeftTrapezoidIndex)->savedUpperNeighborSide = S_LEFT;
                    } else {
                        _Construct::trapezoids.get(_Construct::trapezoids.get(t)->lowerLeftTrapezoidIndex)->savedUpperNeighborIndex = _Construct::trapezoids.get(_Construct::trapezoids.get(t)->lowerLeftTrapezoidIndex)->upperLeftTrapezoidIndex;
                        _Construct::trapezoids.get(_Construct::trapezoids.get(t)->lowerLeftTrapezoidIndex)->savedUpperNeighborSide = S_RIGHT;
                    }
                }
                _Construct::trapezoids.get(_Construct::trapezoids.get(t)->lowerLeftTrapezoidIndex)->upperLeftTrapezoidIndex = t;
                _Construct::trapezoids.get(_Construct::trapezoids.get(t)->lowerLeftTrapezoidIndex)->upperRightTrapezoidIndex = tn;
            }

            t = _Construct::trapezoids.get(t)->lowerLeftTrapezoidIndex;
        }

        else if ((_Construct::trapezoids.get(t)->lowerLeftTrapezoidIndex <= 0) &&
                 (_Construct::trapezoids.get(t)->lowerRightTrapezoidIndex > 0)) { /* Only one trapezoid below */
            if ((_Construct::trapezoids.get(t)->upperLeftTrapezoidIndex > 0) &&
                (_Construct::trapezoids.get(t)->upperRightTrapezoidIndex > 0)) {    /* continuation of a chain from abv. */
                if ( _Construct::trapezoids.get(t)->savedUpperNeighborIndex > 0) /* three upper neighbours */
                {
                    if ( _Construct::trapezoids.get(t)->savedUpperNeighborSide == S_LEFT) {
                        _Construct::trapezoids.get(tn)->upperLeftTrapezoidIndex = _Construct::trapezoids.get(t)->upperRightTrapezoidIndex;
                        _Construct::trapezoids.get(t)->upperRightTrapezoidIndex = -1;
                        _Construct::trapezoids.get(tn)->upperRightTrapezoidIndex = _Construct::trapezoids.get(t)->savedUpperNeighborIndex;

                        _Construct::trapezoids.get(_Construct::trapezoids.get(t)->upperLeftTrapezoidIndex)->lowerLeftTrapezoidIndex = t;
                        _Construct::trapezoids.get(_Construct::trapezoids.get(tn)->upperLeftTrapezoidIndex)->lowerLeftTrapezoidIndex = tn;
                        _Construct::trapezoids.get(_Construct::trapezoids.get(tn)->upperRightTrapezoidIndex)->lowerLeftTrapezoidIndex = tn;
                    } else /* intersects in the right */
                    {
                        _Construct::trapezoids.get(tn)->upperRightTrapezoidIndex = -1;
                        _Construct::trapezoids.get(tn)->upperLeftTrapezoidIndex = _Construct::trapezoids.get(t)->upperRightTrapezoidIndex;
                        _Construct::trapezoids.get(t)->upperRightTrapezoidIndex = _Construct::trapezoids.get(t)->upperLeftTrapezoidIndex;
                        _Construct::trapezoids.get(t)->upperLeftTrapezoidIndex = _Construct::trapezoids.get(t)->savedUpperNeighborIndex;

                        _Construct::trapezoids.get(_Construct::trapezoids.get(t)->upperLeftTrapezoidIndex)->lowerLeftTrapezoidIndex = t;
                        _Construct::trapezoids.get(_Construct::trapezoids.get(t)->upperRightTrapezoidIndex)->lowerLeftTrapezoidIndex = t;
                        _Construct::trapezoids.get(_Construct::trapezoids.get(tn)->upperLeftTrapezoidIndex)->lowerLeftTrapezoidIndex = tn;
                    }

                    _Construct::trapezoids.get(t)->savedUpperNeighborIndex = _Construct::trapezoids.get(tn)->savedUpperNeighborIndex = 0;
                } else /* No usave.... simple case */
                {
                    _Construct::trapezoids.get(tn)->upperLeftTrapezoidIndex = _Construct::trapezoids.get(t)->upperRightTrapezoidIndex;
                    _Construct::trapezoids.get(t)->upperRightTrapezoidIndex = _Construct::trapezoids.get(tn)->upperRightTrapezoidIndex = -1;
                    _Construct::trapezoids.get(_Construct::trapezoids.get(tn)->upperLeftTrapezoidIndex)->lowerLeftTrapezoidIndex = tn;
                }
            } else { /* fresh segments. or upward cusp */
                int tmpUpperIndex = _Construct::trapezoids.get(t)->upperLeftTrapezoidIndex;
                int td0;
                int td1;

                td0 = _Construct::trapezoids.get(tmpUpperIndex)->lowerLeftTrapezoidIndex;
                td1 = _Construct::trapezoids.get(tmpUpperIndex)->lowerRightTrapezoidIndex;
                if (td0 > 0 && td1 > 0) { /* upward cusp */
                    if ((_Construct::trapezoids.get(td0)->rightSegmentIndex > 0) &&
                        !isLeftOf(_Construct::trapezoids.get(td0)->rightSegmentIndex, &s.endPoint)) {
                        _Construct::trapezoids.get(t)->upperLeftTrapezoidIndex = _Construct::trapezoids.get(t)->upperRightTrapezoidIndex = _Construct::trapezoids.get(tn)->upperRightTrapezoidIndex = -1;
                        _Construct::trapezoids.get(_Construct::trapezoids.get(tn)->upperLeftTrapezoidIndex)->lowerRightTrapezoidIndex = tn;
                    } else {
                        _Construct::trapezoids.get(tn)->upperLeftTrapezoidIndex = _Construct::trapezoids.get(tn)->upperRightTrapezoidIndex = _Construct::trapezoids.get(t)->upperRightTrapezoidIndex = -1;
                        _Construct::trapezoids.get(_Construct::trapezoids.get(t)->upperLeftTrapezoidIndex)->lowerLeftTrapezoidIndex = t;
                    }
                } else /* fresh segment */
                {
                    _Construct::trapezoids.get(_Construct::trapezoids.get(t)->upperLeftTrapezoidIndex)->lowerLeftTrapezoidIndex = t;
                    _Construct::trapezoids.get(_Construct::trapezoids.get(t)->upperLeftTrapezoidIndex)->lowerRightTrapezoidIndex = tn;
                }
            }

            if ( _Construct::fpEqual(_Construct::trapezoids.get(t)->lowerPoint.y, _Construct::trapezoids.get(tlast)->lowerPoint.y) &&
                 _Construct::fpEqual(_Construct::trapezoids.get(t)->lowerPoint.x, _Construct::trapezoids.get(tlast)->lowerPoint.x) &&
>>>>>>> Stashed changes
                 tribot) { /* bottom forms a triangle */
                int tmpseg = 1;

                if (isSwapped)
                    tmptriseg = _Construct::segments.get(segmentIndex).previousSegmentIndex;
                else
                    tmptriseg = _Construct::segments.get(segmentIndex).nextSegmentIndex;

                if ((tmpseg > 0) && _Construct::isLeftOf(tmpseg, &s.startPoint)) {
                    /* L-R downward cusp */
<<<<<<< Updated upstream
                    _Construct::trapezoidAt(_Construct::trapezoidAt(t)->lowerRightTrapezoidIndex)->upperLeftTrapezoidIndex = t;
                    _Construct::trapezoidAt(tn)->lowerLeftTrapezoidIndex = _Construct::trapezoidAt(tn)->lowerRightTrapezoidIndex = -1;
                } else {
                    /* R-L downward cusp */
                    _Construct::trapezoidAt(_Construct::trapezoidAt(tn)->lowerRightTrapezoidIndex)->upperRightTrapezoidIndex = tn;
                    _Construct::trapezoidAt(t)->lowerLeftTrapezoidIndex = _Construct::trapezoidAt(t)->lowerRightTrapezoidIndex = -1;
                }
            } else {
                if ((_Construct::trapezoidAt(_Construct::trapezoidAt(t)->lowerRightTrapezoidIndex)->upperLeftTrapezoidIndex > 0) && (_Construct::trapezoidAt(_Construct::trapezoidAt(t)->lowerRightTrapezoidIndex)->upperRightTrapezoidIndex > 0)) {
                    if ( _Construct::trapezoidAt(_Construct::trapezoidAt(t)->lowerRightTrapezoidIndex)->upperLeftTrapezoidIndex == t) /* passes thru LHS */
                    {
                        _Construct::trapezoidAt(_Construct::trapezoidAt(t)->lowerRightTrapezoidIndex)->savedUpperNeighborIndex = _Construct::trapezoidAt(_Construct::trapezoidAt(t)->lowerRightTrapezoidIndex)->upperRightTrapezoidIndex;
                        _Construct::trapezoidAt(_Construct::trapezoidAt(t)->lowerRightTrapezoidIndex)->savedUpperNeighborSide = S_LEFT;
                    } else {
                        _Construct::trapezoidAt(_Construct::trapezoidAt(t)->lowerRightTrapezoidIndex)->savedUpperNeighborIndex = _Construct::trapezoidAt(_Construct::trapezoidAt(t)->lowerRightTrapezoidIndex)->upperLeftTrapezoidIndex;
                        _Construct::trapezoidAt(_Construct::trapezoidAt(t)->lowerRightTrapezoidIndex)->savedUpperNeighborSide = S_RIGHT;
                    }
                }
                _Construct::trapezoidAt(_Construct::trapezoidAt(t)->lowerRightTrapezoidIndex)->upperLeftTrapezoidIndex = t;
                _Construct::trapezoidAt(_Construct::trapezoidAt(t)->lowerRightTrapezoidIndex)->upperRightTrapezoidIndex = tn;
            }

            t = _Construct::trapezoidAt(t)->lowerRightTrapezoidIndex;
=======
                    _Construct::trapezoids.get(_Construct::trapezoids.get(t)->lowerRightTrapezoidIndex)->upperLeftTrapezoidIndex = t;
                    _Construct::trapezoids.get(tn)->lowerLeftTrapezoidIndex = _Construct::trapezoids.get(tn)->lowerRightTrapezoidIndex = -1;
                } else {
                    /* R-L downward cusp */
                    _Construct::trapezoids.get(_Construct::trapezoids.get(tn)->lowerRightTrapezoidIndex)->upperRightTrapezoidIndex = tn;
                    _Construct::trapezoids.get(t)->lowerLeftTrapezoidIndex = _Construct::trapezoids.get(t)->lowerRightTrapezoidIndex = -1;
                }
            } else {
                if ((_Construct::trapezoids.get(_Construct::trapezoids.get(t)->lowerRightTrapezoidIndex)->upperLeftTrapezoidIndex > 0) && (_Construct::trapezoids.get(_Construct::trapezoids.get(t)->lowerRightTrapezoidIndex)->upperRightTrapezoidIndex > 0)) {
                    if ( _Construct::trapezoids.get(_Construct::trapezoids.get(t)->lowerRightTrapezoidIndex)->upperLeftTrapezoidIndex == t) /* passes thru LHS */
                    {
                        _Construct::trapezoids.get(_Construct::trapezoids.get(t)->lowerRightTrapezoidIndex)->savedUpperNeighborIndex = _Construct::trapezoids.get(_Construct::trapezoids.get(t)->lowerRightTrapezoidIndex)->upperRightTrapezoidIndex;
                        _Construct::trapezoids.get(_Construct::trapezoids.get(t)->lowerRightTrapezoidIndex)->savedUpperNeighborSide = S_LEFT;
                    } else {
                        _Construct::trapezoids.get(_Construct::trapezoids.get(t)->lowerRightTrapezoidIndex)->savedUpperNeighborIndex = _Construct::trapezoids.get(_Construct::trapezoids.get(t)->lowerRightTrapezoidIndex)->upperLeftTrapezoidIndex;
                        _Construct::trapezoids.get(_Construct::trapezoids.get(t)->lowerRightTrapezoidIndex)->savedUpperNeighborSide = S_RIGHT;
                    }
                }
                _Construct::trapezoids.get(_Construct::trapezoids.get(t)->lowerRightTrapezoidIndex)->upperLeftTrapezoidIndex = t;
                _Construct::trapezoids.get(_Construct::trapezoids.get(t)->lowerRightTrapezoidIndex)->upperRightTrapezoidIndex = tn;
            }

            t = _Construct::trapezoids.get(t)->lowerRightTrapezoidIndex;
>>>>>>> Stashed changes
        }

        /* two trapezoids below. Find out which one is intersected by */
        /* this segment and proceed down that one */

        else {
            /*int tmpseg = Construct::trapezoids[Construct::trapezoids[t]->lowerLeftTrapezoidIndex]->rightSegmentIndex;*/
            int tnext;
            BOOLEAN isD0;

<<<<<<< Updated upstream
            /* The two lower neighbours meet at the lower point */
            isD0 = !_Construct::isLeftOf(&s.startPoint, &s.endPoint,
                                         &_Construct::trapezoidAt(t)->lowerPoint);
=======
            isD0 = FALSE;
            if (_Construct::fpEqual(_Construct::trapezoids.get(t)->lowerPoint.y, s.startPoint.y)) {
                if ( _Construct::trapezoids.get(t)->lowerPoint.x > s.startPoint.x)
                    isD0 = TRUE;
            } else {
                tmpPoint.y = y0 = _Construct::trapezoids.get(t)->lowerPoint.y;
                yt = (y0 - s.startPoint.y) / (s.endPoint.y - s.startPoint.y);
                tmpPoint.x = s.startPoint.x + yt * (s.endPoint.x - s.startPoint.x);

                if (_Construct::lessThan(&tmpPoint, &_Construct::trapezoids.get(t)->lowerPoint))
                    isD0 = TRUE;
            }
>>>>>>> Stashed changes

            /* check continuity from the top so that the lower-neighbour */
            /* values are properly filled for the upper trapezoid */

<<<<<<< Updated upstream
            if ((_Construct::trapezoidAt(t)->upperLeftTrapezoidIndex > 0) &&
                (_Construct::trapezoidAt(t)->upperRightTrapezoidIndex > 0)) {    /* continuation of a chain from abv. */
                if ( _Construct::trapezoidAt(t)->savedUpperNeighborIndex > 0) /* three upper neighbours */
                {
                    if ( _Construct::trapezoidAt(t)->savedUpperNeighborSide == S_LEFT) {
                        _Construct::trapezoidAt(tn)->upperLeftTrapezoidIndex = _Construct::trapezoidAt(t)->upperRightTrapezoidIndex;
                        _Construct::trapezoidAt(t)->upperRightTrapezoidIndex = -1;
                        _Construct::trapezoidAt(tn)->upperRightTrapezoidIndex = _Construct::trapezoidAt(t)->savedUpperNeighborIndex;

                        _Construct::trapezoidAt(_Construct::trapezoidAt(t)->upperLeftTrapezoidIndex)->lowerLeftTrapezoidIndex = t;
                        _Construct::trapezoidAt(_Construct::trapezoidAt(tn)->upperLeftTrapezoidIndex)->lowerLeftTrapezoidIndex = tn;
                        _Construct::trapezoidAt(_Construct::trapezoidAt(tn)->upperRightTrapezoidIndex)->lowerLeftTrapezoidIndex = tn;
                    } else /* intersects in the right */
                    {
                        _Construct::trapezoidAt(tn)->upperRightTrapezoidIndex = -1;
                        _Construct::trapezoidAt(tn)->upperLeftTrapezoidIndex = _Construct::trapezoidAt(t)->upperRightTrapezoidIndex;
                        _Construct::trapezoidAt(t)->upperRightTrapezoidIndex = _Construct::trapezoidAt(t)->upperLeftTrapezoidIndex;
                        _Construct::trapezoidAt(t)->upperLeftTrapezoidIndex = _Construct::trapezoidAt(t)->savedUpperNeighborIndex;

                        _Construct::trapezoidAt(_Construct::trapezoidAt(t)->upperLeftTrapezoidIndex)->lowerLeftTrapezoidIndex = t;
                        _Construct::trapezoidAt(_Construct::trapezoidAt(t)->upperRightTrapezoidIndex)->lowerLeftTrapezoidIndex = t;
                        _Construct::trapezoidAt(_Construct::trapezoidAt(tn)->upperLeftTrapezoidIndex)->lowerLeftTrapezoidIndex = tn;
                    }

                    _Construct::trapezoidAt(t)->savedUpperNeighborIndex = _Construct::trapezoidAt(tn)->savedUpperNeighborIndex = 0;
                } else /* No usave.... simple case */
                {
                    _Construct::trapezoidAt(tn)->upperLeftTrapezoidIndex = _Construct::trapezoidAt(t)->upperRightTrapezoidIndex;
                    _Construct::trapezoidAt(tn)->upperRightTrapezoidIndex = -1;
                    _Construct::trapezoidAt(t)->upperRightTrapezoidIndex = -1;
                    _Construct::trapezoidAt(_Construct::trapezoidAt(tn)->upperLeftTrapezoidIndex)->lowerLeftTrapezoidIndex = tn;
                }
            } else { /* fresh segments. or upward cusp */
                int tmpUpperIndex = _Construct::trapezoidAt(t)->upperLeftTrapezoidIndex;
                int td0;
                int td1;

                td0 = _Construct::trapezoidAt(tmpUpperIndex)->lowerLeftTrapezoidIndex;
                td1 = _Construct::trapezoidAt(tmpUpperIndex)->lowerRightTrapezoidIndex;
                if (td0 > 0 && td1 > 0) { /* upward cusp */
                    if ((_Construct::trapezoidAt(td0)->rightSegmentIndex > 0) &&
                        !_Construct::isLeftOf(_Construct::trapezoidAt(td0)->rightSegmentIndex, &s.endPoint)) {
                        _Construct::trapezoidAt(t)->upperLeftTrapezoidIndex = _Construct::trapezoidAt(t)->upperRightTrapezoidIndex = _Construct::trapezoidAt(tn)->upperRightTrapezoidIndex = -1;
                        _Construct::trapezoidAt(_Construct::trapezoidAt(tn)->upperLeftTrapezoidIndex)->lowerRightTrapezoidIndex = tn;
                    } else {
                        _Construct::trapezoidAt(tn)->upperLeftTrapezoidIndex = _Construct::trapezoidAt(tn)->upperRightTrapezoidIndex = _Construct::trapezoidAt(t)->upperRightTrapezoidIndex = -1;
                        _Construct::trapezoidAt(_Construct::trapezoidAt(t)->upperLeftTrapezoidIndex)->lowerLeftTrapezoidIndex = t;
                    }
                } else /* fresh segment */
                {
                    _Construct::trapezoidAt(_Construct::trapezoidAt(t)->upperLeftTrapezoidIndex)->lowerLeftTrapezoidIndex = t;
                    _Construct::trapezoidAt(_Construct::trapezoidAt(t)->upperLeftTrapezoidIndex)->lowerRightTrapezoidIndex = tn;
                }
            }

            if ( _Construct::equalTo(&_Construct::trapezoidAt(t)->lowerPoint, &_Construct::trapezoidAt(tlast)->lowerPoint) && tribot) {
=======
            if ((_Construct::trapezoids.get(t)->upperLeftTrapezoidIndex > 0) &&
                (_Construct::trapezoids.get(t)->upperRightTrapezoidIndex > 0)) {    /* continuation of a chain from abv. */
                if ( _Construct::trapezoids.get(t)->savedUpperNeighborIndex > 0) /* three upper neighbours */
                {
                    if ( _Construct::trapezoids.get(t)->savedUpperNeighborSide == S_LEFT) {
                        _Construct::trapezoids.get(tn)->upperLeftTrapezoidIndex = _Construct::trapezoids.get(t)->upperRightTrapezoidIndex;
                        _Construct::trapezoids.get(t)->upperRightTrapezoidIndex = -1;
                        _Construct::trapezoids.get(tn)->upperRightTrapezoidIndex = _Construct::trapezoids.get(t)->savedUpperNeighborIndex;

                        _Construct::trapezoids.get(_Construct::trapezoids.get(t)->upperLeftTrapezoidIndex)->lowerLeftTrapezoidIndex = t;
                        _Construct::trapezoids.get(_Construct::trapezoids.get(tn)->upperLeftTrapezoidIndex)->lowerLeftTrapezoidIndex = tn;
                        _Construct::trapezoids.get(_Construct::trapezoids.get(tn)->upperRightTrapezoidIndex)->lowerLeftTrapezoidIndex = tn;
                    } else /* intersects in the right */
                    {
                        _Construct::trapezoids.get(tn)->upperRightTrapezoidIndex = -1;
                        _Construct::trapezoids.get(tn)->upperLeftTrapezoidIndex = _Construct::trapezoids.get(t)->upperRightTrapezoidIndex;
                        _Construct::trapezoids.get(t)->upperRightTrapezoidIndex = _Construct::trapezoids.get(t)->upperLeftTrapezoidIndex;
                        _Construct::trapezoids.get(t)->upperLeftTrapezoidIndex = _Construct::trapezoids.get(t)->savedUpperNeighborIndex;

                        _Construct::trapezoids.get(_Construct::trapezoids.get(t)->upperLeftTrapezoidIndex)->lowerLeftTrapezoidIndex = t;
                        _Construct::trapezoids.get(_Construct::trapezoids.get(t)->upperRightTrapezoidIndex)->lowerLeftTrapezoidIndex = t;
                        _Construct::trapezoids.get(_Construct::trapezoids.get(tn)->upperLeftTrapezoidIndex)->lowerLeftTrapezoidIndex = tn;
                    }

                    _Construct::trapezoids.get(t)->savedUpperNeighborIndex = _Construct::trapezoids.get(tn)->savedUpperNeighborIndex = 0;
                } else /* No usave.... simple case */
                {
                    _Construct::trapezoids.get(tn)->upperLeftTrapezoidIndex = _Construct::trapezoids.get(t)->upperRightTrapezoidIndex;
                    _Construct::trapezoids.get(tn)->upperRightTrapezoidIndex = -1;
                    _Construct::trapezoids.get(t)->upperRightTrapezoidIndex = -1;
                    _Construct::trapezoids.get(_Construct::trapezoids.get(tn)->upperLeftTrapezoidIndex)->lowerLeftTrapezoidIndex = tn;
                }
            } else { /* fresh segments. or upward cusp */
                int tmpUpperIndex = _Construct::trapezoids.get(t)->upperLeftTrapezoidIndex;
                int td0;
                int td1;

                td0 = _Construct::trapezoids.get(tmpUpperIndex)->lowerLeftTrapezoidIndex;
                td1 = _Construct::trapezoids.get(tmpUpperIndex)->lowerRightTrapezoidIndex;
                if (td0 > 0 && td1 > 0) { /* upward cusp */
                    if ((_Construct::trapezoids.get(td0)->rightSegmentIndex > 0) &&
                        !isLeftOf(_Construct::trapezoids.get(td0)->rightSegmentIndex, &s.endPoint)) {
                        _Construct::trapezoids.get(t)->upperLeftTrapezoidIndex = _Construct::trapezoids.get(t)->upperRightTrapezoidIndex = _Construct::trapezoids.get(tn)->upperRightTrapezoidIndex = -1;
                        _Construct::trapezoids.get(_Construct::trapezoids.get(tn)->upperLeftTrapezoidIndex)->lowerRightTrapezoidIndex = tn;
                    } else {
                        _Construct::trapezoids.get(tn)->upperLeftTrapezoidIndex = _Construct::trapezoids.get(tn)->upperRightTrapezoidIndex = _Construct::trapezoids.get(t)->upperRightTrapezoidIndex = -1;
                        _Construct::trapezoids.get(_Construct::trapezoids.get(t)->upperLeftTrapezoidIndex)->lowerLeftTrapezoidIndex = t;
                    }
                } else /* fresh segment */
                {
                    _Construct::trapezoids.get(_Construct::trapezoids.get(t)->upperLeftTrapezoidIndex)->lowerLeftTrapezoidIndex = t;
                    _Construct::trapezoids.get(_Construct::trapezoids.get(t)->upperLeftTrapezoidIndex)->lowerRightTrapezoidIndex = tn;
                }
            }

            if ( _Construct::fpEqual(_Construct::trapezoids.get(t)->lowerPoint.y, _Construct::trapezoids.get(tlast)->lowerPoint.y) &&
                 _Construct::fpEqual(_Construct::trapezoids.get(t)->lowerPoint.x, _Construct::trapezoids.get(tlast)->lowerPoint.x) && tribot) {
>>>>>>> Stashed changes
                /* this case arises only at the lowest trapezoid.. i.e.
                   tlast, if the lower endpoint of the segment is
                   already inserted in the structure */

<<<<<<< Updated upstream
                _Construct::trapezoidAt(_Construct::trapezoidAt(t)->lowerLeftTrapezoidIndex)->upperLeftTrapezoidIndex = t;
                _Construct::trapezoidAt(_Construct::trapezoidAt(t)->lowerLeftTrapezoidIndex)->upperRightTrapezoidIndex = -1;
                _Construct::trapezoidAt(_Construct::trapezoidAt(t)->lowerRightTrapezoidIndex)->upperLeftTrapezoidIndex = tn;
                _Construct::trapezoidAt(_Construct::trapezoidAt(t)->lowerRightTrapezoidIndex)->upperRightTrapezoidIndex = -1;

                _Construct::trapezoidAt(tn)->lowerLeftTrapezoidIndex = _Construct::trapezoidAt(t)->lowerRightTrapezoidIndex;
                _Construct::trapezoidAt(t)->lowerRightTrapezoidIndex = _Construct::trapezoidAt(tn)->lowerRightTrapezoidIndex = -1;

                tnext = _Construct::trapezoidAt(t)->lowerRightTrapezoidIndex;
            } else if (isD0)
            /* intersecting lowerLeftTrapezoidIndex */
            {
                _Construct::trapezoidAt(_Construct::trapezoidAt(t)->lowerLeftTrapezoidIndex)->upperLeftTrapezoidIndex = t;
                _Construct::trapezoidAt(_Construct::trapezoidAt(t)->lowerLeftTrapezoidIndex)->upperRightTrapezoidIndex = tn;
                _Construct::trapezoidAt(_Construct::trapezoidAt(t)->lowerRightTrapezoidIndex)->upperLeftTrapezoidIndex = tn;
                _Construct::trapezoidAt(_Construct::trapezoidAt(t)->lowerRightTrapezoidIndex)->upperRightTrapezoidIndex = -1;
=======
                _Construct::trapezoids.get(_Construct::trapezoids.get(t)->lowerLeftTrapezoidIndex)->upperLeftTrapezoidIndex = t;
                _Construct::trapezoids.get(_Construct::trapezoids.get(t)->lowerLeftTrapezoidIndex)->upperRightTrapezoidIndex = -1;
                _Construct::trapezoids.get(_Construct::trapezoids.get(t)->lowerRightTrapezoidIndex)->upperLeftTrapezoidIndex = tn;
                _Construct::trapezoids.get(_Construct::trapezoids.get(t)->lowerRightTrapezoidIndex)->upperRightTrapezoidIndex = -1;

                _Construct::trapezoids.get(tn)->lowerLeftTrapezoidIndex = _Construct::trapezoids.get(t)->lowerRightTrapezoidIndex;
                _Construct::trapezoids.get(t)->lowerRightTrapezoidIndex = _Construct::trapezoids.get(tn)->lowerRightTrapezoidIndex = -1;

                tnext = _Construct::trapezoids.get(t)->lowerRightTrapezoidIndex;
            } else if (isD0)
            /* intersecting lowerLeftTrapezoidIndex */
            {
                _Construct::trapezoids.get(_Construct::trapezoids.get(t)->lowerLeftTrapezoidIndex)->upperLeftTrapezoidIndex = t;
                _Construct::trapezoids.get(_Construct::trapezoids.get(t)->lowerLeftTrapezoidIndex)->upperRightTrapezoidIndex = tn;
                _Construct::trapezoids.get(_Construct::trapezoids.get(t)->lowerRightTrapezoidIndex)->upperLeftTrapezoidIndex = tn;
                _Construct::trapezoids.get(_Construct::trapezoids.get(t)->lowerRightTrapezoidIndex)->upperRightTrapezoidIndex = -1;
>>>>>>> Stashed changes

                /* new code to determine the bottom neighbours of the */
                /* newly partitioned trapezoid */

<<<<<<< Updated upstream
                _Construct::trapezoidAt(t)->lowerRightTrapezoidIndex = -1;

                tnext = _Construct::trapezoidAt(t)->lowerLeftTrapezoidIndex;
            } else /* intersecting lowerRightTrapezoidIndex */
            {
                _Construct::trapezoidAt(_Construct::trapezoidAt(t)->lowerLeftTrapezoidIndex)->upperLeftTrapezoidIndex = t;
                _Construct::trapezoidAt(_Construct::trapezoidAt(t)->lowerLeftTrapezoidIndex)->upperRightTrapezoidIndex = -1;
                _Construct::trapezoidAt(_Construct::trapezoidAt(t)->lowerRightTrapezoidIndex)->upperLeftTrapezoidIndex = t;
                _Construct::trapezoidAt(_Construct::trapezoidAt(t)->lowerRightTrapezoidIndex)->upperRightTrapezoidIndex = tn;
=======
                _Construct::trapezoids.get(t)->lowerRightTrapezoidIndex = -1;

                tnext = _Construct::trapezoids.get(t)->lowerLeftTrapezoidIndex;
            } else /* intersecting lowerRightTrapezoidIndex */
            {
                _Construct::trapezoids.get(_Construct::trapezoids.get(t)->lowerLeftTrapezoidIndex)->upperLeftTrapezoidIndex = t;
                _Construct::trapezoids.get(_Construct::trapezoids.get(t)->lowerLeftTrapezoidIndex)->upperRightTrapezoidIndex = -1;
                _Construct::trapezoids.get(_Construct::trapezoids.get(t)->lowerRightTrapezoidIndex)->upperLeftTrapezoidIndex = t;
                _Construct::trapezoids.get(_Construct::trapezoids.get(t)->lowerRightTrapezoidIndex)->upperRightTrapezoidIndex = tn;
>>>>>>> Stashed changes

                /* new code to determine the bottom neighbours of the */
                /* newly partitioned trapezoid */

<<<<<<< Updated upstream
                _Construct::trapezoidAt(tn)->lowerLeftTrapezoidIndex = _Construct::trapezoidAt(t)->lowerRightTrapezoidIndex;
                _Construct::trapezoidAt(tn)->lowerRightTrapezoidIndex = -1;

                tnext = _Construct::trapezoidAt(t)->lowerRightTrapezoidIndex;
=======
                _Construct::trapezoids.get(tn)->lowerLeftTrapezoidIndex = _Construct::trapezoids.get(t)->lowerRightTrapezoidIndex;
                _Construct::trapezoids.get(tn)->lowerRightTrapezoidIndex = -1;

                tnext = _Construct::trapezoids.get(t)->lowerRightTrapezoidIndex;
>>>>>>> Stashed changes
            }

            t = tnext;
        }

<<<<<<< Updated upstream
        _Construct::trapezoidAt(savedTrapezoidIndex)->rightSegmentIndex = _Construct::trapezoidAt(savedNewTrapezoidIndex)->leftSegmentIndex =
=======
        _Construct::trapezoids.get(savedTrapezoidIndex)->rightSegmentIndex = _Construct::trapezoids.get(savedNewTrapezoidIndex)->leftSegmentIndex =
>>>>>>> Stashed changes
            segmentIndex;
    } /* end-while */

    /* Now combine those trapezoids which share common segments. We can */
    /* use the pointers to the parent to connect these together. This */
    /* works only because all these new trapezoids have been formed */
    /* due to splitting by the segment, and hence have only one parent */

    tfirstl = tfirst;
    tlastl = tlast;
    mergeTrapezoids(segmentIndex, tfirstl, tlastl, S_LEFT);
    mergeTrapezoids(segmentIndex, tfirstr, tlastr, S_RIGHT);

    _Construct::segments.get(segmentIndex).hasBeenInserted = TRUE;
    return 0;
}
