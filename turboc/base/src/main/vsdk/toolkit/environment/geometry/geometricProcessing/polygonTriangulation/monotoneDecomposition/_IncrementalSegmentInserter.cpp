// References: [SEID1991] Seidel, R. "A simple and Fast Randomized Algorithm
// for Computing Trapezoidal Decompositions and for Triangulating Polygons".

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/monotoneDecomposition/_Construct.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/monotoneDecomposition/_IncrementalSegmentInserter.h"
void _IncrementalSegmentInserter::normalizeSegmentForInsertion(_TriangulationSegment &segment,
                                                               BOOLEAN &isSwapped) {
    isSwapped = FALSE;
    if (_Construct::greaterThan(&segment.getEndPoint(), &segment.getStartPoint())) {
        Vector2Dd swapPoint = segment.getStartPoint();
        /// BORROW: result of `_TriangulationSegment::getStartPointQueryNode`; valid in this
        /// function; never deleted here.
        _TriangulationTrapezoidQueryNode *tmpRef = segment.getStartPointQueryNode();
        segment.setStartPoint(segment.getEndPoint());
        segment.setEndPoint(swapPoint);
        segment.setStartPointQueryNode(segment.getEndPointQueryNode());
        segment.setEndPointQueryNode(tmpRef);
        isSwapped = TRUE;
    }
}

void _IncrementalSegmentInserter::updateLowerNeighbourLinksAfterSplit(
    int splitTrapIndex, int originalUpperTrapIndex) {
    int tmpDownIndex;

    if (((tmpDownIndex = _Construct::trapezoidAt(splitTrapIndex)->getLowerLeftTrapezoidIndex()) > 0) &&
        (_Construct::trapezoidAt(tmpDownIndex)->getUpperLeftTrapezoidIndex() == originalUpperTrapIndex))
        _Construct::trapezoidAt(tmpDownIndex)->setUpperLeftTrapezoidIndex(splitTrapIndex);
    if (((tmpDownIndex = _Construct::trapezoidAt(splitTrapIndex)->getLowerLeftTrapezoidIndex()) > 0) &&
        (_Construct::trapezoidAt(tmpDownIndex)->getUpperRightTrapezoidIndex() == originalUpperTrapIndex))
        _Construct::trapezoidAt(tmpDownIndex)->setUpperRightTrapezoidIndex(splitTrapIndex);

    if (((tmpDownIndex = _Construct::trapezoidAt(splitTrapIndex)->getLowerRightTrapezoidIndex()) > 0) &&
        (_Construct::trapezoidAt(tmpDownIndex)->getUpperLeftTrapezoidIndex() == originalUpperTrapIndex))
        _Construct::trapezoidAt(tmpDownIndex)->setUpperLeftTrapezoidIndex(splitTrapIndex);
    if (((tmpDownIndex = _Construct::trapezoidAt(splitTrapIndex)->getLowerRightTrapezoidIndex()) > 0) &&
        (_Construct::trapezoidAt(tmpDownIndex)->getUpperRightTrapezoidIndex() == originalUpperTrapIndex))
        _Construct::trapezoidAt(tmpDownIndex)->setUpperRightTrapezoidIndex(splitTrapIndex);
}

int _IncrementalSegmentInserter::splitTrapezoidAtEndpoint(int segmentIndex,
                                                          _TriangulationSegment &segment,
                                                          BOOLEAN useFirstEndpoint) {
    /// BORROW: result of `_Construct::allocateQueryNode`; valid in this function; never deleted
    /// here.
    _TriangulationTrapezoidQueryNode *upperSinkNodeRef;
    /// BORROW: result of `_Construct::allocateQueryNode`; valid in this function; never deleted
    /// here.
    _TriangulationTrapezoidQueryNode *lowerSinkNodeRef;
    /// BORROW: result of `_TriangulationTrapezoid::getSinkNode`; valid in this function; never
    /// deleted here.
    _TriangulationTrapezoidQueryNode *querySplitNodeRef;
    /// BORROW: `getEndPoint`, `getStartPoint`; valid in this function; never deleted here.
    Vector2Dd *endpointRef = useFirstEndpoint ? &segment.getStartPoint() : &segment.getEndPoint();
    /// BORROW: `getEndPoint`, `getStartPoint`; valid in this function; never deleted here.
    Vector2Dd *otherEndpointRef = useFirstEndpoint ? &segment.getEndPoint() : &segment.getStartPoint();

    int upperTrapezoid = (useFirstEndpoint ? segment.getStartPointQueryNode() : segment.getEndPointQueryNode())
                             ->locateEndpoint(endpointRef, otherEndpointRef);
    int splitTrapIndex = _Construct::allocateTrapezoidIndex();
    if (splitTrapIndex < 0)
        return -1;

    _Construct::getTrapezoids().get(splitTrapIndex) = new _TriangulationTrapezoid();
    _Construct::trapezoidAt(splitTrapIndex)->setStatus(ST_VALID);
    (*_Construct::trapezoidAt(splitTrapIndex)) = (*_Construct::trapezoidAt(upperTrapezoid));

    _Construct::trapezoidAt(splitTrapIndex)->getUpperPoint().setY(endpointRef->y());
    _Construct::trapezoidAt(upperTrapezoid)->getLowerPoint().setY(_Construct::trapezoidAt(splitTrapIndex)->getUpperPoint().y());
    _Construct::trapezoidAt(splitTrapIndex)->getUpperPoint().setX(endpointRef->x());
    _Construct::trapezoidAt(upperTrapezoid)->getLowerPoint().setX(_Construct::trapezoidAt(splitTrapIndex)->getUpperPoint().x());

    _Construct::trapezoidAt(upperTrapezoid)->setLowerLeftTrapezoidIndex(splitTrapIndex);
    _Construct::trapezoidAt(upperTrapezoid)->setLowerRightTrapezoidIndex(0);
    _Construct::trapezoidAt(splitTrapIndex)->setUpperLeftTrapezoidIndex(upperTrapezoid);
    _Construct::trapezoidAt(splitTrapIndex)->setUpperRightTrapezoidIndex(0);

    updateLowerNeighbourLinksAfterSplit(splitTrapIndex, upperTrapezoid);

    upperSinkNodeRef = _Construct::allocateQueryNode();
    lowerSinkNodeRef = _Construct::allocateQueryNode();
    querySplitNodeRef = _Construct::trapezoidAt(upperTrapezoid)->getSinkNode();

    querySplitNodeRef->setQueryNodeType(T_Y);
    querySplitNodeRef->setSplitPoint(*endpointRef);
    querySplitNodeRef->setSegmentIndex(segmentIndex);
    querySplitNodeRef->setLeftChild(lowerSinkNodeRef);
    querySplitNodeRef->setRightChild(upperSinkNodeRef);

    upperSinkNodeRef->setQueryNodeType(T_SINK);
    upperSinkNodeRef->setTrapezoidIndex(upperTrapezoid);
    upperSinkNodeRef->setParent(querySplitNodeRef);

    lowerSinkNodeRef->setQueryNodeType(T_SINK);
    lowerSinkNodeRef->setTrapezoidIndex(splitTrapIndex);
    lowerSinkNodeRef->setParent(querySplitNodeRef);

    _Construct::trapezoidAt(upperTrapezoid)->setSinkNode(upperSinkNodeRef);
    _Construct::trapezoidAt(splitTrapIndex)->setSinkNode(lowerSinkNodeRef);

    // Preserve original contract from pre-refactor code:
    // - first endpoint insertion returns the new lower trapezoid (tl)
    // - second endpoint insertion returns the upper trapezoid (tu)
    // This is required by addSegment traversal logic (tfirst/tlast semantics).
    return useFirstEndpoint ? splitTrapIndex : upperTrapezoid;
}

int _IncrementalSegmentInserter::locateOrInsertEndpointTrapezoid(
        int segmentIndex, _TriangulationSegment &segment, BOOLEAN useFirstEndpoint,
        BOOLEAN endpointAlreadyInserted, BOOLEAN &wasEndpointInserted) {
    /// BORROW: `getEndPoint`, `getStartPoint`; valid in this function; never deleted here.
    Vector2Dd *endpointRef = useFirstEndpoint ? &segment.getStartPoint() : &segment.getEndPoint();
    /// BORROW: `getEndPoint`, `getStartPoint`; valid in this function; never deleted here.
    Vector2Dd *otherEndpointRef = useFirstEndpoint ? &segment.getEndPoint() : &segment.getStartPoint();

    wasEndpointInserted = FALSE;
    if (endpointAlreadyInserted) {
        return (useFirstEndpoint ? segment.getStartPointQueryNode() : segment.getEndPointQueryNode())
            ->locateEndpoint(endpointRef, otherEndpointRef);
    }

    wasEndpointInserted = TRUE;
    return splitTrapezoidAtEndpoint(segmentIndex, segment, useFirstEndpoint);
}

/* Returns true if the corresponding endpoint of the given segment is */
/* already inserted into the segment tree. Use the simple test of */
/* whether the segment which shares this endpoint is already inserted */
BOOLEAN _IncrementalSegmentInserter::inserted(int segmentIndex, int whichpt) {
    if (whichpt == SEGMENT_FIRST_ENDPOINT)
        return _Construct::getSegments().get(_Construct::getSegments().get(segmentIndex).getPreviousSegmentIndex()).isInserted();
    else
        return _Construct::getSegments().get(_Construct::getSegments().get(segmentIndex).getNextSegmentIndex()).isInserted();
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
    /// BORROW: result of `_TriangulationTrapezoidQueryNode::getParent`; valid in this function;
    /// never deleted here.
    _TriangulationTrapezoidQueryNode *ptnextRef;

    /* First merge polys on the LHS */
    t = tfirst;
    while ((t > 0) && _Construct::greaterThanEqualTo(&_Construct::trapezoidAt(t)->getLowerPoint(), &_Construct::trapezoidAt(tlast)->getLowerPoint())) {
        if (side == S_LEFT)
            cond = ((((tnext = _Construct::trapezoidAt(t)->getLowerLeftTrapezoidIndex()) > 0) &&
                     (_Construct::trapezoidAt(tnext)->getRightSegmentIndex() == segmentIndex)) ||
                    (((tnext = _Construct::trapezoidAt(t)->getLowerRightTrapezoidIndex()) > 0) &&
                     (_Construct::trapezoidAt(tnext)->getRightSegmentIndex() == segmentIndex)));
        else
            cond = ((((tnext = _Construct::trapezoidAt(t)->getLowerLeftTrapezoidIndex()) > 0) &&
                     (_Construct::trapezoidAt(tnext)->getLeftSegmentIndex() == segmentIndex)) ||
                    (((tnext = _Construct::trapezoidAt(t)->getLowerRightTrapezoidIndex()) > 0) &&
                     (_Construct::trapezoidAt(tnext)->getLeftSegmentIndex() == segmentIndex)));

        if (cond) {
            if ((_Construct::trapezoidAt(t)->getLeftSegmentIndex() == _Construct::trapezoidAt(tnext)->getLeftSegmentIndex()) &&
                (_Construct::trapezoidAt(t)->getRightSegmentIndex() == _Construct::trapezoidAt(tnext)->getRightSegmentIndex())) /* good neighbours */
            {                                     /* merge them */
                /* Use the upper node as the new node i.e. t */

                ptnextRef = _Construct::trapezoidAt(tnext)->getSinkNode()->getParent();

                if ( ptnextRef->getLeftChild() == _Construct::trapezoidAt(tnext)->getSinkNode())
                    ptnextRef->setLeftChild(_Construct::trapezoidAt(t)->getSinkNode());
                else
                    ptnextRef->setRightChild(_Construct::trapezoidAt(t)->getSinkNode()); /* redirect parent */

                /* Change the upper neighbours of the lower trapezoids */

                _Construct::trapezoidAt(t)->setLowerLeftTrapezoidIndex(_Construct::trapezoidAt(tnext)->getLowerLeftTrapezoidIndex());
                if (_Construct::trapezoidAt(t)->getLowerLeftTrapezoidIndex() > 0) {
                    if ( _Construct::trapezoidAt(_Construct::trapezoidAt(t)->getLowerLeftTrapezoidIndex())->getUpperLeftTrapezoidIndex() == tnext)
                        _Construct::trapezoidAt(_Construct::trapezoidAt(t)->getLowerLeftTrapezoidIndex())->setUpperLeftTrapezoidIndex(t);
                    else if ( _Construct::trapezoidAt(_Construct::trapezoidAt(t)->getLowerLeftTrapezoidIndex())->getUpperRightTrapezoidIndex() == tnext)
                            _Construct::trapezoidAt(_Construct::trapezoidAt(t)->getLowerLeftTrapezoidIndex())->setUpperRightTrapezoidIndex(t);
                }

                _Construct::trapezoidAt(t)->setLowerRightTrapezoidIndex(_Construct::trapezoidAt(tnext)->getLowerRightTrapezoidIndex());
                if (_Construct::trapezoidAt(t)->getLowerRightTrapezoidIndex() > 0) {
                    if ( _Construct::trapezoidAt(_Construct::trapezoidAt(t)->getLowerRightTrapezoidIndex())->getUpperLeftTrapezoidIndex() == tnext)
                        _Construct::trapezoidAt(_Construct::trapezoidAt(t)->getLowerRightTrapezoidIndex())->setUpperLeftTrapezoidIndex(t);
                    else if ( _Construct::trapezoidAt(_Construct::trapezoidAt(t)->getLowerRightTrapezoidIndex())->getUpperRightTrapezoidIndex() == tnext)
                            _Construct::trapezoidAt(_Construct::trapezoidAt(t)->getLowerRightTrapezoidIndex())->setUpperRightTrapezoidIndex(t);
                }

                _Construct::trapezoidAt(t)->setLowerPoint(_Construct::trapezoidAt(tnext)->getLowerPoint());
                _Construct::trapezoidAt(tnext)->setStatus(ST_INVALID); /* invalidate the lower */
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
    /// BORROW: result of `_TriangulationTrapezoid::getSinkNode`; valid in this function; never
    /// deleted here.
    _TriangulationTrapezoidQueryNode *skRef;
    int tfirst;
    int tlast /*, tnext*/;
    int tfirstr = 0;
    int tlastr = 0;
    int tfirstl;
    int tlastl;
    /// BORROW: result of `_Construct::allocateQueryNode`; valid in this function; never deleted
    /// here.
    _TriangulationTrapezoidQueryNode *i1Ref;
    /// BORROW: result of `_Construct::allocateQueryNode`; valid in this function; never deleted
    /// here.
    _TriangulationTrapezoidQueryNode *i2Ref;
    int t;
    int tn;
    int tribot = 0;
    BOOLEAN isSwapped = FALSE;
    int tmptriseg;

    s = _Construct::getSegments().get(segmentIndex);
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

    while ((t > 0) && _Construct::greaterThanEqualTo(&_Construct::trapezoidAt(t)->getLowerPoint(), &_Construct::trapezoidAt(tlast)->getLowerPoint()))
    /* traverse from top to bot */
    {
        int savedTrapezoidIndex;
        int savedNewTrapezoidIndex;
        skRef = _Construct::trapezoidAt(t)->getSinkNode();
        i1Ref = _Construct::allocateQueryNode(); /* left trapezoid sinkNode */
        i2Ref = _Construct::allocateQueryNode(); /* right trapezoid sinkNode */

        skRef->setQueryNodeType(T_X);
        skRef->setSegmentIndex(segmentIndex);
        skRef->setLeftChild(i1Ref);
        skRef->setRightChild(i2Ref);

        i1Ref->setQueryNodeType(T_SINK); /* left trapezoid (use existing one) */
        i1Ref->setTrapezoidIndex(t);
        i1Ref->setParent(skRef);

        i2Ref->setQueryNodeType(T_SINK); /* right trapezoid (allocate new) */
        tn = _Construct::allocateTrapezoidIndex();
        if (tn < 0)
            return -1;
        _Construct::getTrapezoids().get(tn) = new _TriangulationTrapezoid();
        i2Ref->setTrapezoidIndex(tn);
        _Construct::trapezoidAt(tn)->setStatus(ST_VALID);
        i2Ref->setParent(skRef);

        if (t == tfirst)
            tfirstr = tn;
        if (_Construct::equalTo(&_Construct::trapezoidAt(t)->getLowerPoint(), &_Construct::trapezoidAt(tlast)->getLowerPoint()))
            tlastr = tn;

        (*_Construct::trapezoidAt(tn)) = (*_Construct::trapezoidAt(t));
        _Construct::trapezoidAt(t)->setSinkNode(i1Ref);
        _Construct::trapezoidAt(tn)->setSinkNode(i2Ref);
        savedTrapezoidIndex = t;
        savedNewTrapezoidIndex = tn;

        /* error */

        if ((_Construct::trapezoidAt(t)->getLowerLeftTrapezoidIndex() <= 0) && (_Construct::trapezoidAt(t)->getLowerRightTrapezoidIndex() <= 0)) /* case cannot arise */
        {
            fprintf(stderr, "addSegment: error\n");
            break;
        }

        /* only one trapezoid below. partition t into two and make the */
        /* two resulting trapezoids t and tn as the upper neighbours of */
        /* the sole lower trapezoid */

        else if ((_Construct::trapezoidAt(t)->getLowerLeftTrapezoidIndex() > 0) &&
                 (_Construct::trapezoidAt(t)->getLowerRightTrapezoidIndex() <= 0)) { /* Only one trapezoid below */
            if ((_Construct::trapezoidAt(t)->getUpperLeftTrapezoidIndex() > 0) &&
                (_Construct::trapezoidAt(t)->getUpperRightTrapezoidIndex() > 0)) {    /* continuation of a chain from abv. */
                if ( _Construct::trapezoidAt(t)->getSavedUpperNeighborIndex() > 0) /* three upper neighbours */
                {
                    if ( _Construct::trapezoidAt(t)->getSavedUpperNeighborSide() == S_LEFT) {
                        _Construct::trapezoidAt(tn)->setUpperLeftTrapezoidIndex(_Construct::trapezoidAt(t)->getUpperRightTrapezoidIndex());
                        _Construct::trapezoidAt(t)->setUpperRightTrapezoidIndex(-1);
                        _Construct::trapezoidAt(tn)->setUpperRightTrapezoidIndex(_Construct::trapezoidAt(t)->getSavedUpperNeighborIndex());

                        _Construct::trapezoidAt(_Construct::trapezoidAt(t)->getUpperLeftTrapezoidIndex())->setLowerLeftTrapezoidIndex(t);
                        _Construct::trapezoidAt(_Construct::trapezoidAt(tn)->getUpperLeftTrapezoidIndex())->setLowerLeftTrapezoidIndex(tn);
                        _Construct::trapezoidAt(_Construct::trapezoidAt(tn)->getUpperRightTrapezoidIndex())->setLowerLeftTrapezoidIndex(tn);
                    } else /* intersects in the right */
                    {
                        _Construct::trapezoidAt(tn)->setUpperRightTrapezoidIndex(-1);
                        _Construct::trapezoidAt(tn)->setUpperLeftTrapezoidIndex(_Construct::trapezoidAt(t)->getUpperRightTrapezoidIndex());
                        _Construct::trapezoidAt(t)->setUpperRightTrapezoidIndex(_Construct::trapezoidAt(t)->getUpperLeftTrapezoidIndex());
                        _Construct::trapezoidAt(t)->setUpperLeftTrapezoidIndex(_Construct::trapezoidAt(t)->getSavedUpperNeighborIndex());

                        _Construct::trapezoidAt(_Construct::trapezoidAt(t)->getUpperLeftTrapezoidIndex())->setLowerLeftTrapezoidIndex(t);
                        _Construct::trapezoidAt(_Construct::trapezoidAt(t)->getUpperRightTrapezoidIndex())->setLowerLeftTrapezoidIndex(t);
                        _Construct::trapezoidAt(_Construct::trapezoidAt(tn)->getUpperLeftTrapezoidIndex())->setLowerLeftTrapezoidIndex(tn);
                    }

                    _Construct::trapezoidAt(tn)->setSavedUpperNeighborIndex(0);
                    _Construct::trapezoidAt(t)->setSavedUpperNeighborIndex(_Construct::trapezoidAt(tn)->getSavedUpperNeighborIndex());
                } else /* No usave.... simple case */
                {
                    _Construct::trapezoidAt(tn)->setUpperLeftTrapezoidIndex(_Construct::trapezoidAt(t)->getUpperRightTrapezoidIndex());
                    _Construct::trapezoidAt(tn)->setUpperRightTrapezoidIndex(-1);
                    _Construct::trapezoidAt(t)->setUpperRightTrapezoidIndex(_Construct::trapezoidAt(tn)->getUpperRightTrapezoidIndex());
                    _Construct::trapezoidAt(_Construct::trapezoidAt(tn)->getUpperLeftTrapezoidIndex())->setLowerLeftTrapezoidIndex(tn);
                }
            } else { /* fresh segments. or upward cusp */
                int tmpUpperIndex = _Construct::trapezoidAt(t)->getUpperLeftTrapezoidIndex();
                int td0;
                int td1;

                td0 = _Construct::trapezoidAt(tmpUpperIndex)->getLowerLeftTrapezoidIndex();
                td1 = _Construct::trapezoidAt(tmpUpperIndex)->getLowerRightTrapezoidIndex();
                if (td0 > 0 && td1 > 0) { /* upward cusp */
                    if ((_Construct::trapezoidAt(td0)->getRightSegmentIndex() > 0) &&
                        !_Construct::isLeftOf(_Construct::trapezoidAt(td0)->getRightSegmentIndex(), &s.getEndPoint())) {
                        _Construct::trapezoidAt(tn)->setUpperRightTrapezoidIndex(-1);
                        _Construct::trapezoidAt(t)->setUpperRightTrapezoidIndex(_Construct::trapezoidAt(tn)->getUpperRightTrapezoidIndex());
                        _Construct::trapezoidAt(t)->setUpperLeftTrapezoidIndex(_Construct::trapezoidAt(t)->getUpperRightTrapezoidIndex());
                        _Construct::trapezoidAt(_Construct::trapezoidAt(tn)->getUpperLeftTrapezoidIndex())->setLowerRightTrapezoidIndex(tn);
                    } else /* cusp going leftwards */
                    {
                        _Construct::trapezoidAt(t)->setUpperRightTrapezoidIndex(-1);
                        _Construct::trapezoidAt(tn)->setUpperRightTrapezoidIndex(_Construct::trapezoidAt(t)->getUpperRightTrapezoidIndex());
                        _Construct::trapezoidAt(tn)->setUpperLeftTrapezoidIndex(_Construct::trapezoidAt(tn)->getUpperRightTrapezoidIndex());
                        _Construct::trapezoidAt(_Construct::trapezoidAt(t)->getUpperLeftTrapezoidIndex())->setLowerLeftTrapezoidIndex(t);
                    }
                } else /* fresh segment */
                {
                    _Construct::trapezoidAt(_Construct::trapezoidAt(t)->getUpperLeftTrapezoidIndex())->setLowerLeftTrapezoidIndex(t);
                    _Construct::trapezoidAt(_Construct::trapezoidAt(t)->getUpperLeftTrapezoidIndex())->setLowerRightTrapezoidIndex(tn);
                }
            }

            if ( _Construct::equalTo(&_Construct::trapezoidAt(t)->getLowerPoint(), &_Construct::trapezoidAt(tlast)->getLowerPoint()) &&
                 tribot) { /* bottom forms a triangle */

                if (isSwapped)
                    tmptriseg = _Construct::getSegments().get(segmentIndex).getPreviousSegmentIndex();
                else
                    tmptriseg = _Construct::getSegments().get(segmentIndex).getNextSegmentIndex();

                if ((tmptriseg > 0) && _Construct::isLeftOf(tmptriseg, &s.getStartPoint())) {
                    /* L-R downward cusp */
                    _Construct::trapezoidAt(_Construct::trapezoidAt(t)->getLowerLeftTrapezoidIndex())->setUpperLeftTrapezoidIndex(t);
                    _Construct::trapezoidAt(tn)->setLowerRightTrapezoidIndex(-1);
                    _Construct::trapezoidAt(tn)->setLowerLeftTrapezoidIndex(_Construct::trapezoidAt(tn)->getLowerRightTrapezoidIndex());
                } else {
                    /* R-L downward cusp */
                    _Construct::trapezoidAt(_Construct::trapezoidAt(tn)->getLowerLeftTrapezoidIndex())->setUpperRightTrapezoidIndex(tn);
                    _Construct::trapezoidAt(t)->setLowerRightTrapezoidIndex(-1);
                    _Construct::trapezoidAt(t)->setLowerLeftTrapezoidIndex(_Construct::trapezoidAt(t)->getLowerRightTrapezoidIndex());
                }
            } else {
                if ((_Construct::trapezoidAt(_Construct::trapezoidAt(t)->getLowerLeftTrapezoidIndex())->getUpperLeftTrapezoidIndex() > 0) && (_Construct::trapezoidAt(_Construct::trapezoidAt(t)->getLowerLeftTrapezoidIndex())->getUpperRightTrapezoidIndex() > 0)) {
                    if ( _Construct::trapezoidAt(_Construct::trapezoidAt(t)->getLowerLeftTrapezoidIndex())->getUpperLeftTrapezoidIndex() == t) /* passes thru LHS */
                    {
                        _Construct::trapezoidAt(_Construct::trapezoidAt(t)->getLowerLeftTrapezoidIndex())->setSavedUpperNeighborIndex(_Construct::trapezoidAt(_Construct::trapezoidAt(t)->getLowerLeftTrapezoidIndex())->getUpperRightTrapezoidIndex());
                        _Construct::trapezoidAt(_Construct::trapezoidAt(t)->getLowerLeftTrapezoidIndex())->setSavedUpperNeighborSide(S_LEFT);
                    } else {
                        _Construct::trapezoidAt(_Construct::trapezoidAt(t)->getLowerLeftTrapezoidIndex())->setSavedUpperNeighborIndex(_Construct::trapezoidAt(_Construct::trapezoidAt(t)->getLowerLeftTrapezoidIndex())->getUpperLeftTrapezoidIndex());
                        _Construct::trapezoidAt(_Construct::trapezoidAt(t)->getLowerLeftTrapezoidIndex())->setSavedUpperNeighborSide(S_RIGHT);
                    }
                }
                _Construct::trapezoidAt(_Construct::trapezoidAt(t)->getLowerLeftTrapezoidIndex())->setUpperLeftTrapezoidIndex(t);
                _Construct::trapezoidAt(_Construct::trapezoidAt(t)->getLowerLeftTrapezoidIndex())->setUpperRightTrapezoidIndex(tn);
            }

            t = _Construct::trapezoidAt(t)->getLowerLeftTrapezoidIndex();
        }

        else if ((_Construct::trapezoidAt(t)->getLowerLeftTrapezoidIndex() <= 0) &&
                 (_Construct::trapezoidAt(t)->getLowerRightTrapezoidIndex() > 0)) { /* Only one trapezoid below */
            if ((_Construct::trapezoidAt(t)->getUpperLeftTrapezoidIndex() > 0) &&
                (_Construct::trapezoidAt(t)->getUpperRightTrapezoidIndex() > 0)) {    /* continuation of a chain from abv. */
                if ( _Construct::trapezoidAt(t)->getSavedUpperNeighborIndex() > 0) /* three upper neighbours */
                {
                    if ( _Construct::trapezoidAt(t)->getSavedUpperNeighborSide() == S_LEFT) {
                        _Construct::trapezoidAt(tn)->setUpperLeftTrapezoidIndex(_Construct::trapezoidAt(t)->getUpperRightTrapezoidIndex());
                        _Construct::trapezoidAt(t)->setUpperRightTrapezoidIndex(-1);
                        _Construct::trapezoidAt(tn)->setUpperRightTrapezoidIndex(_Construct::trapezoidAt(t)->getSavedUpperNeighborIndex());

                        _Construct::trapezoidAt(_Construct::trapezoidAt(t)->getUpperLeftTrapezoidIndex())->setLowerLeftTrapezoidIndex(t);
                        _Construct::trapezoidAt(_Construct::trapezoidAt(tn)->getUpperLeftTrapezoidIndex())->setLowerLeftTrapezoidIndex(tn);
                        _Construct::trapezoidAt(_Construct::trapezoidAt(tn)->getUpperRightTrapezoidIndex())->setLowerLeftTrapezoidIndex(tn);
                    } else /* intersects in the right */
                    {
                        _Construct::trapezoidAt(tn)->setUpperRightTrapezoidIndex(-1);
                        _Construct::trapezoidAt(tn)->setUpperLeftTrapezoidIndex(_Construct::trapezoidAt(t)->getUpperRightTrapezoidIndex());
                        _Construct::trapezoidAt(t)->setUpperRightTrapezoidIndex(_Construct::trapezoidAt(t)->getUpperLeftTrapezoidIndex());
                        _Construct::trapezoidAt(t)->setUpperLeftTrapezoidIndex(_Construct::trapezoidAt(t)->getSavedUpperNeighborIndex());

                        _Construct::trapezoidAt(_Construct::trapezoidAt(t)->getUpperLeftTrapezoidIndex())->setLowerLeftTrapezoidIndex(t);
                        _Construct::trapezoidAt(_Construct::trapezoidAt(t)->getUpperRightTrapezoidIndex())->setLowerLeftTrapezoidIndex(t);
                        _Construct::trapezoidAt(_Construct::trapezoidAt(tn)->getUpperLeftTrapezoidIndex())->setLowerLeftTrapezoidIndex(tn);
                    }

                    _Construct::trapezoidAt(tn)->setSavedUpperNeighborIndex(0);
                    _Construct::trapezoidAt(t)->setSavedUpperNeighborIndex(_Construct::trapezoidAt(tn)->getSavedUpperNeighborIndex());
                } else /* No usave.... simple case */
                {
                    _Construct::trapezoidAt(tn)->setUpperLeftTrapezoidIndex(_Construct::trapezoidAt(t)->getUpperRightTrapezoidIndex());
                    _Construct::trapezoidAt(tn)->setUpperRightTrapezoidIndex(-1);
                    _Construct::trapezoidAt(t)->setUpperRightTrapezoidIndex(_Construct::trapezoidAt(tn)->getUpperRightTrapezoidIndex());
                    _Construct::trapezoidAt(_Construct::trapezoidAt(tn)->getUpperLeftTrapezoidIndex())->setLowerLeftTrapezoidIndex(tn);
                }
            } else { /* fresh segments. or upward cusp */
                int tmpUpperIndex = _Construct::trapezoidAt(t)->getUpperLeftTrapezoidIndex();
                int td0;
                int td1;

                td0 = _Construct::trapezoidAt(tmpUpperIndex)->getLowerLeftTrapezoidIndex();
                td1 = _Construct::trapezoidAt(tmpUpperIndex)->getLowerRightTrapezoidIndex();
                if (td0 > 0 && td1 > 0) { /* upward cusp */
                    if ((_Construct::trapezoidAt(td0)->getRightSegmentIndex() > 0) &&
                        !_Construct::isLeftOf(_Construct::trapezoidAt(td0)->getRightSegmentIndex(), &s.getEndPoint())) {
                        _Construct::trapezoidAt(tn)->setUpperRightTrapezoidIndex(-1);
                        _Construct::trapezoidAt(t)->setUpperRightTrapezoidIndex(_Construct::trapezoidAt(tn)->getUpperRightTrapezoidIndex());
                        _Construct::trapezoidAt(t)->setUpperLeftTrapezoidIndex(_Construct::trapezoidAt(t)->getUpperRightTrapezoidIndex());
                        _Construct::trapezoidAt(_Construct::trapezoidAt(tn)->getUpperLeftTrapezoidIndex())->setLowerRightTrapezoidIndex(tn);
                    } else {
                        _Construct::trapezoidAt(t)->setUpperRightTrapezoidIndex(-1);
                        _Construct::trapezoidAt(tn)->setUpperRightTrapezoidIndex(_Construct::trapezoidAt(t)->getUpperRightTrapezoidIndex());
                        _Construct::trapezoidAt(tn)->setUpperLeftTrapezoidIndex(_Construct::trapezoidAt(tn)->getUpperRightTrapezoidIndex());
                        _Construct::trapezoidAt(_Construct::trapezoidAt(t)->getUpperLeftTrapezoidIndex())->setLowerLeftTrapezoidIndex(t);
                    }
                } else /* fresh segment */
                {
                    _Construct::trapezoidAt(_Construct::trapezoidAt(t)->getUpperLeftTrapezoidIndex())->setLowerLeftTrapezoidIndex(t);
                    _Construct::trapezoidAt(_Construct::trapezoidAt(t)->getUpperLeftTrapezoidIndex())->setLowerRightTrapezoidIndex(tn);
                }
            }

            if ( _Construct::equalTo(&_Construct::trapezoidAt(t)->getLowerPoint(), &_Construct::trapezoidAt(tlast)->getLowerPoint()) &&
                 tribot) { /* bottom forms a triangle */
                int tmpseg = 1;

                if (isSwapped)
                    tmptriseg = _Construct::getSegments().get(segmentIndex).getPreviousSegmentIndex();
                else
                    tmptriseg = _Construct::getSegments().get(segmentIndex).getNextSegmentIndex();

                if ((tmpseg > 0) && _Construct::isLeftOf(tmpseg, &s.getStartPoint())) {
                    /* L-R downward cusp */
                    _Construct::trapezoidAt(_Construct::trapezoidAt(t)->getLowerRightTrapezoidIndex())->setUpperLeftTrapezoidIndex(t);
                    _Construct::trapezoidAt(tn)->setLowerRightTrapezoidIndex(-1);
                    _Construct::trapezoidAt(tn)->setLowerLeftTrapezoidIndex(_Construct::trapezoidAt(tn)->getLowerRightTrapezoidIndex());
                } else {
                    /* R-L downward cusp */
                    _Construct::trapezoidAt(_Construct::trapezoidAt(tn)->getLowerRightTrapezoidIndex())->setUpperRightTrapezoidIndex(tn);
                    _Construct::trapezoidAt(t)->setLowerRightTrapezoidIndex(-1);
                    _Construct::trapezoidAt(t)->setLowerLeftTrapezoidIndex(_Construct::trapezoidAt(t)->getLowerRightTrapezoidIndex());
                }
            } else {
                if ((_Construct::trapezoidAt(_Construct::trapezoidAt(t)->getLowerRightTrapezoidIndex())->getUpperLeftTrapezoidIndex() > 0) && (_Construct::trapezoidAt(_Construct::trapezoidAt(t)->getLowerRightTrapezoidIndex())->getUpperRightTrapezoidIndex() > 0)) {
                    if ( _Construct::trapezoidAt(_Construct::trapezoidAt(t)->getLowerRightTrapezoidIndex())->getUpperLeftTrapezoidIndex() == t) /* passes thru LHS */
                    {
                        _Construct::trapezoidAt(_Construct::trapezoidAt(t)->getLowerRightTrapezoidIndex())->setSavedUpperNeighborIndex(_Construct::trapezoidAt(_Construct::trapezoidAt(t)->getLowerRightTrapezoidIndex())->getUpperRightTrapezoidIndex());
                        _Construct::trapezoidAt(_Construct::trapezoidAt(t)->getLowerRightTrapezoidIndex())->setSavedUpperNeighborSide(S_LEFT);
                    } else {
                        _Construct::trapezoidAt(_Construct::trapezoidAt(t)->getLowerRightTrapezoidIndex())->setSavedUpperNeighborIndex(_Construct::trapezoidAt(_Construct::trapezoidAt(t)->getLowerRightTrapezoidIndex())->getUpperLeftTrapezoidIndex());
                        _Construct::trapezoidAt(_Construct::trapezoidAt(t)->getLowerRightTrapezoidIndex())->setSavedUpperNeighborSide(S_RIGHT);
                    }
                }
                _Construct::trapezoidAt(_Construct::trapezoidAt(t)->getLowerRightTrapezoidIndex())->setUpperLeftTrapezoidIndex(t);
                _Construct::trapezoidAt(_Construct::trapezoidAt(t)->getLowerRightTrapezoidIndex())->setUpperRightTrapezoidIndex(tn);
            }

            t = _Construct::trapezoidAt(t)->getLowerRightTrapezoidIndex();
        }

        /* two trapezoids below. Find out which one is intersected by */
        /* this segment and proceed down that one */

        else {
            /*int tmpseg = Construct::trapezoids[Construct::trapezoids[t]->lowerLeftTrapezoidIndex]->rightSegmentIndex;*/
            int tnext;
            BOOLEAN isD0;

            /* The two lower neighbours meet at the lower point */
            isD0 = !_Construct::isLeftOf(&s.getStartPoint(), &s.getEndPoint(),
                                         &_Construct::trapezoidAt(t)->getLowerPoint());

            /* check continuity from the top so that the lower-neighbour */
            /* values are properly filled for the upper trapezoid */

            if ((_Construct::trapezoidAt(t)->getUpperLeftTrapezoidIndex() > 0) &&
                (_Construct::trapezoidAt(t)->getUpperRightTrapezoidIndex() > 0)) {    /* continuation of a chain from abv. */
                if ( _Construct::trapezoidAt(t)->getSavedUpperNeighborIndex() > 0) /* three upper neighbours */
                {
                    if ( _Construct::trapezoidAt(t)->getSavedUpperNeighborSide() == S_LEFT) {
                        _Construct::trapezoidAt(tn)->setUpperLeftTrapezoidIndex(_Construct::trapezoidAt(t)->getUpperRightTrapezoidIndex());
                        _Construct::trapezoidAt(t)->setUpperRightTrapezoidIndex(-1);
                        _Construct::trapezoidAt(tn)->setUpperRightTrapezoidIndex(_Construct::trapezoidAt(t)->getSavedUpperNeighborIndex());

                        _Construct::trapezoidAt(_Construct::trapezoidAt(t)->getUpperLeftTrapezoidIndex())->setLowerLeftTrapezoidIndex(t);
                        _Construct::trapezoidAt(_Construct::trapezoidAt(tn)->getUpperLeftTrapezoidIndex())->setLowerLeftTrapezoidIndex(tn);
                        _Construct::trapezoidAt(_Construct::trapezoidAt(tn)->getUpperRightTrapezoidIndex())->setLowerLeftTrapezoidIndex(tn);
                    } else /* intersects in the right */
                    {
                        _Construct::trapezoidAt(tn)->setUpperRightTrapezoidIndex(-1);
                        _Construct::trapezoidAt(tn)->setUpperLeftTrapezoidIndex(_Construct::trapezoidAt(t)->getUpperRightTrapezoidIndex());
                        _Construct::trapezoidAt(t)->setUpperRightTrapezoidIndex(_Construct::trapezoidAt(t)->getUpperLeftTrapezoidIndex());
                        _Construct::trapezoidAt(t)->setUpperLeftTrapezoidIndex(_Construct::trapezoidAt(t)->getSavedUpperNeighborIndex());

                        _Construct::trapezoidAt(_Construct::trapezoidAt(t)->getUpperLeftTrapezoidIndex())->setLowerLeftTrapezoidIndex(t);
                        _Construct::trapezoidAt(_Construct::trapezoidAt(t)->getUpperRightTrapezoidIndex())->setLowerLeftTrapezoidIndex(t);
                        _Construct::trapezoidAt(_Construct::trapezoidAt(tn)->getUpperLeftTrapezoidIndex())->setLowerLeftTrapezoidIndex(tn);
                    }

                    _Construct::trapezoidAt(tn)->setSavedUpperNeighborIndex(0);
                    _Construct::trapezoidAt(t)->setSavedUpperNeighborIndex(_Construct::trapezoidAt(tn)->getSavedUpperNeighborIndex());
                } else /* No usave.... simple case */
                {
                    _Construct::trapezoidAt(tn)->setUpperLeftTrapezoidIndex(_Construct::trapezoidAt(t)->getUpperRightTrapezoidIndex());
                    _Construct::trapezoidAt(tn)->setUpperRightTrapezoidIndex(-1);
                    _Construct::trapezoidAt(t)->setUpperRightTrapezoidIndex(-1);
                    _Construct::trapezoidAt(_Construct::trapezoidAt(tn)->getUpperLeftTrapezoidIndex())->setLowerLeftTrapezoidIndex(tn);
                }
            } else { /* fresh segments. or upward cusp */
                int tmpUpperIndex = _Construct::trapezoidAt(t)->getUpperLeftTrapezoidIndex();
                int td0;
                int td1;

                td0 = _Construct::trapezoidAt(tmpUpperIndex)->getLowerLeftTrapezoidIndex();
                td1 = _Construct::trapezoidAt(tmpUpperIndex)->getLowerRightTrapezoidIndex();
                if (td0 > 0 && td1 > 0) { /* upward cusp */
                    if ((_Construct::trapezoidAt(td0)->getRightSegmentIndex() > 0) &&
                        !_Construct::isLeftOf(_Construct::trapezoidAt(td0)->getRightSegmentIndex(), &s.getEndPoint())) {
                        _Construct::trapezoidAt(tn)->setUpperRightTrapezoidIndex(-1);
                        _Construct::trapezoidAt(t)->setUpperRightTrapezoidIndex(_Construct::trapezoidAt(tn)->getUpperRightTrapezoidIndex());
                        _Construct::trapezoidAt(t)->setUpperLeftTrapezoidIndex(_Construct::trapezoidAt(t)->getUpperRightTrapezoidIndex());
                        _Construct::trapezoidAt(_Construct::trapezoidAt(tn)->getUpperLeftTrapezoidIndex())->setLowerRightTrapezoidIndex(tn);
                    } else {
                        _Construct::trapezoidAt(t)->setUpperRightTrapezoidIndex(-1);
                        _Construct::trapezoidAt(tn)->setUpperRightTrapezoidIndex(_Construct::trapezoidAt(t)->getUpperRightTrapezoidIndex());
                        _Construct::trapezoidAt(tn)->setUpperLeftTrapezoidIndex(_Construct::trapezoidAt(tn)->getUpperRightTrapezoidIndex());
                        _Construct::trapezoidAt(_Construct::trapezoidAt(t)->getUpperLeftTrapezoidIndex())->setLowerLeftTrapezoidIndex(t);
                    }
                } else /* fresh segment */
                {
                    _Construct::trapezoidAt(_Construct::trapezoidAt(t)->getUpperLeftTrapezoidIndex())->setLowerLeftTrapezoidIndex(t);
                    _Construct::trapezoidAt(_Construct::trapezoidAt(t)->getUpperLeftTrapezoidIndex())->setLowerRightTrapezoidIndex(tn);
                }
            }

            if ( _Construct::equalTo(&_Construct::trapezoidAt(t)->getLowerPoint(), &_Construct::trapezoidAt(tlast)->getLowerPoint()) && tribot) {
                /* this case arises only at the lowest trapezoid.. i.e.
                   tlast, if the lower endpoint of the segment is
                   already inserted in the structure */

                _Construct::trapezoidAt(_Construct::trapezoidAt(t)->getLowerLeftTrapezoidIndex())->setUpperLeftTrapezoidIndex(t);
                _Construct::trapezoidAt(_Construct::trapezoidAt(t)->getLowerLeftTrapezoidIndex())->setUpperRightTrapezoidIndex(-1);
                _Construct::trapezoidAt(_Construct::trapezoidAt(t)->getLowerRightTrapezoidIndex())->setUpperLeftTrapezoidIndex(tn);
                _Construct::trapezoidAt(_Construct::trapezoidAt(t)->getLowerRightTrapezoidIndex())->setUpperRightTrapezoidIndex(-1);

                _Construct::trapezoidAt(tn)->setLowerLeftTrapezoidIndex(_Construct::trapezoidAt(t)->getLowerRightTrapezoidIndex());
                _Construct::trapezoidAt(tn)->setLowerRightTrapezoidIndex(-1);
                _Construct::trapezoidAt(t)->setLowerRightTrapezoidIndex(_Construct::trapezoidAt(tn)->getLowerRightTrapezoidIndex());

                tnext = _Construct::trapezoidAt(t)->getLowerRightTrapezoidIndex();
            } else if (isD0)
            /* intersecting lowerLeftTrapezoidIndex */
            {
                _Construct::trapezoidAt(_Construct::trapezoidAt(t)->getLowerLeftTrapezoidIndex())->setUpperLeftTrapezoidIndex(t);
                _Construct::trapezoidAt(_Construct::trapezoidAt(t)->getLowerLeftTrapezoidIndex())->setUpperRightTrapezoidIndex(tn);
                _Construct::trapezoidAt(_Construct::trapezoidAt(t)->getLowerRightTrapezoidIndex())->setUpperLeftTrapezoidIndex(tn);
                _Construct::trapezoidAt(_Construct::trapezoidAt(t)->getLowerRightTrapezoidIndex())->setUpperRightTrapezoidIndex(-1);

                /* new code to determine the bottom neighbours of the */
                /* newly partitioned trapezoid */

                _Construct::trapezoidAt(t)->setLowerRightTrapezoidIndex(-1);

                tnext = _Construct::trapezoidAt(t)->getLowerLeftTrapezoidIndex();
            } else /* intersecting lowerRightTrapezoidIndex */
            {
                _Construct::trapezoidAt(_Construct::trapezoidAt(t)->getLowerLeftTrapezoidIndex())->setUpperLeftTrapezoidIndex(t);
                _Construct::trapezoidAt(_Construct::trapezoidAt(t)->getLowerLeftTrapezoidIndex())->setUpperRightTrapezoidIndex(-1);
                _Construct::trapezoidAt(_Construct::trapezoidAt(t)->getLowerRightTrapezoidIndex())->setUpperLeftTrapezoidIndex(t);
                _Construct::trapezoidAt(_Construct::trapezoidAt(t)->getLowerRightTrapezoidIndex())->setUpperRightTrapezoidIndex(tn);

                /* new code to determine the bottom neighbours of the */
                /* newly partitioned trapezoid */

                _Construct::trapezoidAt(tn)->setLowerLeftTrapezoidIndex(_Construct::trapezoidAt(t)->getLowerRightTrapezoidIndex());
                _Construct::trapezoidAt(tn)->setLowerRightTrapezoidIndex(-1);

                tnext = _Construct::trapezoidAt(t)->getLowerRightTrapezoidIndex();
            }

            t = tnext;
        }

        _Construct::trapezoidAt(savedNewTrapezoidIndex)->setLeftSegmentIndex(segmentIndex);
        _Construct::trapezoidAt(savedTrapezoidIndex)->setRightSegmentIndex(_Construct::trapezoidAt(savedNewTrapezoidIndex)->getLeftSegmentIndex());
    } /* end-while */

    /* Now combine those trapezoids which share common segments. We can */
    /* use the pointers to the parent to connect these together. This */
    /* works only because all these new trapezoids have been formed */
    /* due to splitting by the segment, and hence have only one parent */

    tfirstl = tfirst;
    tlastl = tlast;
    mergeTrapezoids(segmentIndex, tfirstl, tlastl, S_LEFT);
    mergeTrapezoids(segmentIndex, tfirstr, tlastr, S_RIGHT);

    _Construct::getSegments().get(segmentIndex).setInserted(TRUE);
    return 0;
}
