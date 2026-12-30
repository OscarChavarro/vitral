package vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.monotoneDecomposition;

import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;

/**
Step 3.1.1 of [SEID1991].3: adds a segment to T(S) and Q(S).
*/
public final class _IncrementalSegmentInserter {
    private _IncrementalSegmentInserter() {}
    /// ARENA (return): trapezoid of `_Construct.trapezoids`; released in
    /// `_Construct.resetTrapezoids`.
    private static _TriangulationTrapezoid trap(int i) { return _Construct.trapezoidAt(i); }

    private static final class BoolRef {
        private boolean value;

        boolean isValue()
        {
            return value;
        }

        void setValue(boolean value)
        {
            this.value = value;
        }
    }

    private static void normalizeSegmentForInsertion(_TriangulationSegment segment, BoolRef isSwapped) {
        isSwapped.setValue(false);
        if (_Construct.greaterThan(segment.getEndPoint(), segment.getStartPoint())) {
            Vector2Dd swapPoint = new Vector2Dd(segment.getStartPoint());
            /// BORROW: result of `_TriangulationSegment.getStartPointQueryNode`; valid in this
            /// method.
            _TriangulationTrapezoidQueryNode tmpRef = segment.getStartPointQueryNode();
            segment.getStartPoint().set(segment.getEndPoint());
            segment.getEndPoint().set(swapPoint);
            segment.setStartPointQueryNode(segment.getEndPointQueryNode());
            segment.setEndPointQueryNode(tmpRef);
            isSwapped.setValue(true);
        }
    }

    private static void updateLowerNeighbourLinksAfterSplit(int splitTrapIndex, int originalUpperTrapIndex) {
        int tmpDownIndex;

        if (((tmpDownIndex = _Construct.getTrapezoids().get(splitTrapIndex).getLowerLeftTrapezoidIndex()) > 0) &&
            (_Construct.getTrapezoids().get(tmpDownIndex).getUpperLeftTrapezoidIndex() == originalUpperTrapIndex)) {
            _Construct.getTrapezoids().get(tmpDownIndex).setUpperLeftTrapezoidIndex(splitTrapIndex);
        }
        if (((tmpDownIndex = _Construct.getTrapezoids().get(splitTrapIndex).getLowerLeftTrapezoidIndex()) > 0) &&
            (_Construct.getTrapezoids().get(tmpDownIndex).getUpperRightTrapezoidIndex() == originalUpperTrapIndex)) {
            _Construct.getTrapezoids().get(tmpDownIndex).setUpperRightTrapezoidIndex(splitTrapIndex);
        }

        if (((tmpDownIndex = _Construct.getTrapezoids().get(splitTrapIndex).getLowerRightTrapezoidIndex()) > 0) &&
            (_Construct.getTrapezoids().get(tmpDownIndex).getUpperLeftTrapezoidIndex() == originalUpperTrapIndex)) {
            _Construct.getTrapezoids().get(tmpDownIndex).setUpperLeftTrapezoidIndex(splitTrapIndex);
        }
        if (((tmpDownIndex = _Construct.getTrapezoids().get(splitTrapIndex).getLowerRightTrapezoidIndex()) > 0) &&
            (_Construct.getTrapezoids().get(tmpDownIndex).getUpperRightTrapezoidIndex() == originalUpperTrapIndex)) {
            _Construct.getTrapezoids().get(tmpDownIndex).setUpperRightTrapezoidIndex(splitTrapIndex);
        }
    }

    /**
    Splits the trapezoid that contains the endpoint by a horizontal line. Its sink
    becomes a Y node.
    */
    private static int splitTrapezoidAtEndpoint(int segmentIndex, _TriangulationSegment segment, boolean useFirstEndpoint) {
        /// BORROW: `getEndPoint`, `getStartPoint`; valid in this method.
        Vector2Dd endpointRef = useFirstEndpoint ? segment.getStartPoint() : segment.getEndPoint();
        /// BORROW: `getEndPoint`, `getStartPoint`; valid in this method.
        Vector2Dd otherEndpointRef = useFirstEndpoint ? segment.getEndPoint() : segment.getStartPoint();

        int upperTrapezoid = (useFirstEndpoint ? segment.getStartPointQueryNode() : segment.getEndPointQueryNode())
            .locateEndpoint(endpointRef, otherEndpointRef);
        int splitTrapIndex = _Construct.allocateTrapezoidIndex();
        if (splitTrapIndex < 0) return -1;

        _Construct.getTrapezoids().set(splitTrapIndex, new _TriangulationTrapezoid());
        _Construct.getTrapezoids().get(splitTrapIndex).setStatus(_Construct.ST_VALID);
        _Construct.getTrapezoids().get(splitTrapIndex).copyFrom(_Construct.getTrapezoids().get(upperTrapezoid));

        _Construct.getTrapezoids().get(upperTrapezoid).getLowerPoint().setY(endpointRef.y());
        _Construct.getTrapezoids().get(upperTrapezoid).getLowerPoint().setX(endpointRef.x());
        _Construct.getTrapezoids().get(splitTrapIndex).getUpperPoint().setY(endpointRef.y());
        _Construct.getTrapezoids().get(splitTrapIndex).getUpperPoint().setX(endpointRef.x());

        _Construct.getTrapezoids().get(upperTrapezoid).setLowerLeftTrapezoidIndex(splitTrapIndex);
        _Construct.getTrapezoids().get(upperTrapezoid).setLowerRightTrapezoidIndex(0);
        _Construct.getTrapezoids().get(splitTrapIndex).setUpperLeftTrapezoidIndex(upperTrapezoid);
        _Construct.getTrapezoids().get(splitTrapIndex).setUpperRightTrapezoidIndex(0);

        updateLowerNeighbourLinksAfterSplit(splitTrapIndex, upperTrapezoid);

        /// BORROW: result of `_Construct.allocateQueryNode`; valid in this method.
        _TriangulationTrapezoidQueryNode upperSinkNodeRef = _Construct.allocateQueryNode();
        /// BORROW: result of `_Construct.allocateQueryNode`; valid in this method.
        _TriangulationTrapezoidQueryNode lowerSinkNodeRef = _Construct.allocateQueryNode();
        /// BORROW: result of `_TriangulationTrapezoid.getSinkNode`; valid in this method.
        _TriangulationTrapezoidQueryNode querySplitNodeRef = _Construct.getTrapezoids().get(upperTrapezoid).getSinkNode();

        querySplitNodeRef.setQueryNodeType(_Construct.T_Y);
        querySplitNodeRef.getSplitPoint().set(endpointRef);
        querySplitNodeRef.setSegmentIndex(segmentIndex);
        querySplitNodeRef.setLeftChild(lowerSinkNodeRef);
        querySplitNodeRef.setRightChild(upperSinkNodeRef);

        upperSinkNodeRef.setQueryNodeType(_Construct.T_SINK);
        upperSinkNodeRef.setTrapezoidIndex(upperTrapezoid);
        upperSinkNodeRef.setParent(querySplitNodeRef);

        lowerSinkNodeRef.setQueryNodeType(_Construct.T_SINK);
        lowerSinkNodeRef.setTrapezoidIndex(splitTrapIndex);
        lowerSinkNodeRef.setParent(querySplitNodeRef);

        _Construct.getTrapezoids().get(upperTrapezoid).setSinkNode(upperSinkNodeRef);
        _Construct.getTrapezoids().get(splitTrapIndex).setSinkNode(lowerSinkNodeRef);

        return useFirstEndpoint ? splitTrapIndex : upperTrapezoid;
    }

    private static int locateOrInsertEndpointTrapezoid(
        int segmentIndex, _TriangulationSegment segment, boolean useFirstEndpoint,
        boolean endpointAlreadyInserted, BoolRef wasEndpointInserted) {
        /// BORROW: `getEndPoint`, `getStartPoint`; valid in this method.
        Vector2Dd endpointRef = useFirstEndpoint ? segment.getStartPoint() : segment.getEndPoint();
        /// BORROW: `getEndPoint`, `getStartPoint`; valid in this method.
        Vector2Dd otherEndpointRef = useFirstEndpoint ? segment.getEndPoint() : segment.getStartPoint();

        wasEndpointInserted.setValue(false);
        if (endpointAlreadyInserted) {
            return (useFirstEndpoint ? segment.getStartPointQueryNode() : segment.getEndPointQueryNode())
                .locateEndpoint(endpointRef, otherEndpointRef);
        }

        wasEndpointInserted.setValue(true);
        return splitTrapezoidAtEndpoint(segmentIndex, segment, useFirstEndpoint);
    }

    private static boolean inserted(int segmentIndex, int whichpt) {
        if (whichpt == _Construct.SEGMENT_FIRST_ENDPOINT) {
            return _Construct.getSegments().get(_Construct.getSegments().get(segmentIndex).getPreviousSegmentIndex()).isInserted();
        }
        return _Construct.getSegments().get(_Construct.getSegments().get(segmentIndex).getNextSegmentIndex()).isInserted();
    }

    /**
    Merges the contiguous trapezoids of one side of the segment that have the same
    bounding segments.
    */
    private static int mergeTrapezoids(int segmentIndex, int tfirst, int tlast, int side) {
        int t = tfirst;
        int tnext;

        while ((t > 0) && _Construct.greaterThanEqualTo(trap(t).getLowerPoint(), trap(tlast).getLowerPoint())) {
            boolean cond;
            if (side == _Construct.S_LEFT) {
                cond = ((((tnext = trap(t).getLowerLeftTrapezoidIndex()) > 0) && (trap(tnext).getRightSegmentIndex() == segmentIndex)) ||
                        (((tnext = trap(t).getLowerRightTrapezoidIndex()) > 0) && (trap(tnext).getRightSegmentIndex() == segmentIndex)));
            }
            else {
                cond = ((((tnext = trap(t).getLowerLeftTrapezoidIndex()) > 0) && (trap(tnext).getLeftSegmentIndex() == segmentIndex)) ||
                        (((tnext = trap(t).getLowerRightTrapezoidIndex()) > 0) && (trap(tnext).getLeftSegmentIndex() == segmentIndex)));
            }

            if (cond) {
                if ((trap(t).getLeftSegmentIndex() == trap(tnext).getLeftSegmentIndex()) &&
                    (trap(t).getRightSegmentIndex() == trap(tnext).getRightSegmentIndex())) {
                    /// BORROW: result of `_TriangulationTrapezoidQueryNode.getParent`; valid in
                    /// this method.
                    _TriangulationTrapezoidQueryNode ptnextRef = trap(tnext).getSinkNode().getParent();

                    if (ptnextRef.getLeftChild() == trap(tnext).getSinkNode()) ptnextRef.setLeftChild(trap(t).getSinkNode());
                    else ptnextRef.setRightChild(trap(t).getSinkNode());

                    trap(t).setLowerLeftTrapezoidIndex(trap(tnext).getLowerLeftTrapezoidIndex());
                    if (trap(t).getLowerLeftTrapezoidIndex() > 0) {
                        if (trap(trap(t).getLowerLeftTrapezoidIndex()).getUpperLeftTrapezoidIndex() == tnext) {
                            trap(trap(t).getLowerLeftTrapezoidIndex()).setUpperLeftTrapezoidIndex(t);
                        }
                        else if (trap(trap(t).getLowerLeftTrapezoidIndex()).getUpperRightTrapezoidIndex() == tnext) {
                            trap(trap(t).getLowerLeftTrapezoidIndex()).setUpperRightTrapezoidIndex(t);
                        }
                    }

                    trap(t).setLowerRightTrapezoidIndex(trap(tnext).getLowerRightTrapezoidIndex());
                    if (trap(t).getLowerRightTrapezoidIndex() > 0) {
                        if (trap(trap(t).getLowerRightTrapezoidIndex()).getUpperLeftTrapezoidIndex() == tnext) {
                            trap(trap(t).getLowerRightTrapezoidIndex()).setUpperLeftTrapezoidIndex(t);
                        }
                        else if (trap(trap(t).getLowerRightTrapezoidIndex()).getUpperRightTrapezoidIndex() == tnext) {
                            trap(trap(t).getLowerRightTrapezoidIndex()).setUpperRightTrapezoidIndex(t);
                        }
                    }

                    trap(t).getLowerPoint().set(trap(tnext).getLowerPoint());
                    trap(tnext).setStatus(_Construct.ST_INVALID);
                }
                else {
                    t = tnext;
                }
            }
            else {
                t = tnext;
            }
        }
        return 0;
    }

    /**
    Adds the endpoints that are not in T(S), threads the segment through the
    trapezoids from top to bottom, cutting each one in two (its sink becomes an X
    node), and merges the pieces of each side.
    */
    public static int addSegment(int segmentIndex) {
        _TriangulationSegment s = new _TriangulationSegment();
        /// BORROW: result of `_TriangulationTrapezoid.getSinkNode`; valid in this method.
        _TriangulationTrapezoidQueryNode skRef;
        int tfirst;
        int tlast;
        int tfirstr = 0;
        int tlastr = 0;
        int tfirstl;
        int tlastl;
        /// BORROW: result of `_Construct.allocateQueryNode`; valid in this method.
        _TriangulationTrapezoidQueryNode i1Ref;
        /// BORROW: result of `_Construct.allocateQueryNode`; valid in this method.
        _TriangulationTrapezoidQueryNode i2Ref;
        int t;
        int tn;
        int tribot = 0;
        BoolRef isSwapped = new BoolRef();
        int tmptriseg;

        _TriangulationSegment src = _Construct.getSegments().get(segmentIndex);
        s.getStartPoint().set(src.getStartPoint());
        s.getEndPoint().set(src.getEndPoint());
        s.setInserted(src.isInserted());
        s.setStartPointQueryNode(src.getStartPointQueryNode());
        s.setEndPointQueryNode(src.getEndPointQueryNode());
        s.setNextSegmentIndex(src.getNextSegmentIndex());
        s.setPreviousSegmentIndex(src.getPreviousSegmentIndex());
        normalizeSegmentForInsertion(s, isSwapped);

        BoolRef insertedFirstEndpoint = new BoolRef();
        boolean endpoint0AlreadyInserted =
            isSwapped.isValue() ? inserted(segmentIndex, _Construct.SEGMENT_LAST_ENDPOINT)
                            : inserted(segmentIndex, _Construct.SEGMENT_FIRST_ENDPOINT);
        tfirst = locateOrInsertEndpointTrapezoid(segmentIndex, s, true, endpoint0AlreadyInserted, insertedFirstEndpoint);
        if (tfirst < 0) return -1;

        BoolRef insertedLastEndpoint = new BoolRef();
        boolean endpoint1AlreadyInserted =
            isSwapped.isValue() ? inserted(segmentIndex, _Construct.SEGMENT_FIRST_ENDPOINT)
                            : inserted(segmentIndex, _Construct.SEGMENT_LAST_ENDPOINT);
        tlast = locateOrInsertEndpointTrapezoid(segmentIndex, s, false, endpoint1AlreadyInserted, insertedLastEndpoint);
        if (tlast < 0) return -1;
        tribot = insertedLastEndpoint.isValue() ? 0 : 1;

        t = tfirst;
        while ((t > 0) && _Construct.greaterThanEqualTo(trap(t).getLowerPoint(), trap(tlast).getLowerPoint())) {
            int savedTrapezoidIndex;
            int savedNewTrapezoidIndex;
            skRef = trap(t).getSinkNode();
            i1Ref = _Construct.allocateQueryNode();
            i2Ref = _Construct.allocateQueryNode();

            skRef.setQueryNodeType(_Construct.T_X);
            skRef.setSegmentIndex(segmentIndex);
            skRef.setLeftChild(i1Ref);
            skRef.setRightChild(i2Ref);

            i1Ref.setQueryNodeType(_Construct.T_SINK);
            i1Ref.setTrapezoidIndex(t);
            i1Ref.setParent(skRef);

            i2Ref.setQueryNodeType(_Construct.T_SINK);
            tn = _Construct.allocateTrapezoidIndex();
            if (tn < 0) return -1;
            _Construct.getTrapezoids().set(tn, new _TriangulationTrapezoid());
            i2Ref.setTrapezoidIndex(tn);
            trap(tn).setStatus(_Construct.ST_VALID);
            i2Ref.setParent(skRef);

            if (t == tfirst) tfirstr = tn;
            if (_Construct.equalTo(trap(t).getLowerPoint(), trap(tlast).getLowerPoint())) tlastr = tn;

            trap(tn).copyFrom(trap(t));
            trap(t).setSinkNode(i1Ref);
            trap(tn).setSinkNode(i2Ref);
            savedTrapezoidIndex = t;
            savedNewTrapezoidIndex = tn;

            if ((trap(t).getLowerLeftTrapezoidIndex() <= 0) && (trap(t).getLowerRightTrapezoidIndex() <= 0)) {
                break;
            }
            else if ((trap(t).getLowerLeftTrapezoidIndex() > 0) && (trap(t).getLowerRightTrapezoidIndex() <= 0)) {
                if ((trap(t).getUpperLeftTrapezoidIndex() > 0) && (trap(t).getUpperRightTrapezoidIndex() > 0)) {
                    if (trap(t).getSavedUpperNeighborIndex() > 0) {
                        if (trap(t).getSavedUpperNeighborSide() == _Construct.S_LEFT) {
                            trap(tn).setUpperLeftTrapezoidIndex(trap(t).getUpperRightTrapezoidIndex());
                            trap(t).setUpperRightTrapezoidIndex(-1);
                            trap(tn).setUpperRightTrapezoidIndex(trap(t).getSavedUpperNeighborIndex());
                            trap(trap(t).getUpperLeftTrapezoidIndex()).setLowerLeftTrapezoidIndex(t);
                            trap(trap(tn).getUpperLeftTrapezoidIndex()).setLowerLeftTrapezoidIndex(tn);
                            trap(trap(tn).getUpperRightTrapezoidIndex()).setLowerLeftTrapezoidIndex(tn);
                        }
                        else {
                            trap(tn).setUpperRightTrapezoidIndex(-1);
                            trap(tn).setUpperLeftTrapezoidIndex(trap(t).getUpperRightTrapezoidIndex());
                            trap(t).setUpperRightTrapezoidIndex(trap(t).getUpperLeftTrapezoidIndex());
                            trap(t).setUpperLeftTrapezoidIndex(trap(t).getSavedUpperNeighborIndex());
                            trap(trap(t).getUpperLeftTrapezoidIndex()).setLowerLeftTrapezoidIndex(t);
                            trap(trap(t).getUpperRightTrapezoidIndex()).setLowerLeftTrapezoidIndex(t);
                            trap(trap(tn).getUpperLeftTrapezoidIndex()).setLowerLeftTrapezoidIndex(tn);
                        }
                        trap(t).setSavedUpperNeighborIndex(0);
                        trap(tn).setSavedUpperNeighborIndex(0);
                    }
                    else {
                        trap(tn).setUpperLeftTrapezoidIndex(trap(t).getUpperRightTrapezoidIndex());
                        trap(t).setUpperRightTrapezoidIndex(-1);
                        trap(tn).setUpperRightTrapezoidIndex(-1);
                        trap(trap(tn).getUpperLeftTrapezoidIndex()).setLowerLeftTrapezoidIndex(tn);
                    }
                }
                else {
                    int tmpUpperIndex = trap(t).getUpperLeftTrapezoidIndex();
                    int td0 = trap(tmpUpperIndex).getLowerLeftTrapezoidIndex();
                    int td1 = trap(tmpUpperIndex).getLowerRightTrapezoidIndex();
                    if (td0 > 0 && td1 > 0) {
                        if ((trap(td0).getRightSegmentIndex() > 0) && !_Construct.isLeftOf(trap(td0).getRightSegmentIndex(), s.getEndPoint())) {
                            trap(t).setUpperLeftTrapezoidIndex(-1);
                            trap(t).setUpperRightTrapezoidIndex(-1);
                            trap(tn).setUpperRightTrapezoidIndex(-1);
                            trap(trap(tn).getUpperLeftTrapezoidIndex()).setLowerRightTrapezoidIndex(tn);
                        }
                        else {
                            trap(tn).setUpperLeftTrapezoidIndex(-1);
                            trap(tn).setUpperRightTrapezoidIndex(-1);
                            trap(t).setUpperRightTrapezoidIndex(-1);
                            trap(trap(t).getUpperLeftTrapezoidIndex()).setLowerLeftTrapezoidIndex(t);
                        }
                    }
                    else {
                        trap(trap(t).getUpperLeftTrapezoidIndex()).setLowerLeftTrapezoidIndex(t);
                        trap(trap(t).getUpperLeftTrapezoidIndex()).setLowerRightTrapezoidIndex(tn);
                    }
                }

                if (_Construct.equalTo(trap(t).getLowerPoint(), trap(tlast).getLowerPoint()) && tribot != 0) {
                    tmptriseg = isSwapped.isValue() ? _Construct.getSegments().get(segmentIndex).getPreviousSegmentIndex()
                                                : _Construct.getSegments().get(segmentIndex).getNextSegmentIndex();
                    if ((tmptriseg > 0) && _Construct.isLeftOf(tmptriseg, s.getStartPoint())) {
                        trap(trap(t).getLowerLeftTrapezoidIndex()).setUpperLeftTrapezoidIndex(t);
                        trap(tn).setLowerLeftTrapezoidIndex(-1);
                        trap(tn).setLowerRightTrapezoidIndex(-1);
                    }
                    else {
                        trap(trap(tn).getLowerLeftTrapezoidIndex()).setUpperRightTrapezoidIndex(tn);
                        trap(t).setLowerLeftTrapezoidIndex(-1);
                        trap(t).setLowerRightTrapezoidIndex(-1);
                    }
                }
                else {
                    if ((trap(trap(t).getLowerLeftTrapezoidIndex()).getUpperLeftTrapezoidIndex() > 0) &&
                        (trap(trap(t).getLowerLeftTrapezoidIndex()).getUpperRightTrapezoidIndex() > 0)) {
                        if (trap(trap(t).getLowerLeftTrapezoidIndex()).getUpperLeftTrapezoidIndex() == t) {
                            trap(trap(t).getLowerLeftTrapezoidIndex()).setSavedUpperNeighborIndex(trap(trap(t).getLowerLeftTrapezoidIndex()).getUpperRightTrapezoidIndex());
                            trap(trap(t).getLowerLeftTrapezoidIndex()).setSavedUpperNeighborSide(_Construct.S_LEFT);
                        }
                        else {
                            trap(trap(t).getLowerLeftTrapezoidIndex()).setSavedUpperNeighborIndex(trap(trap(t).getLowerLeftTrapezoidIndex()).getUpperLeftTrapezoidIndex());
                            trap(trap(t).getLowerLeftTrapezoidIndex()).setSavedUpperNeighborSide(_Construct.S_RIGHT);
                        }
                    }
                    trap(trap(t).getLowerLeftTrapezoidIndex()).setUpperLeftTrapezoidIndex(t);
                    trap(trap(t).getLowerLeftTrapezoidIndex()).setUpperRightTrapezoidIndex(tn);
                }
                t = trap(t).getLowerLeftTrapezoidIndex();
            }
            else if ((trap(t).getLowerLeftTrapezoidIndex() <= 0) && (trap(t).getLowerRightTrapezoidIndex() > 0)) {
                if ((trap(t).getUpperLeftTrapezoidIndex() > 0) && (trap(t).getUpperRightTrapezoidIndex() > 0)) {
                    if (trap(t).getSavedUpperNeighborIndex() > 0) {
                        if (trap(t).getSavedUpperNeighborSide() == _Construct.S_LEFT) {
                            trap(tn).setUpperLeftTrapezoidIndex(trap(t).getUpperRightTrapezoidIndex());
                            trap(t).setUpperRightTrapezoidIndex(-1);
                            trap(tn).setUpperRightTrapezoidIndex(trap(t).getSavedUpperNeighborIndex());

                            trap(trap(t).getUpperLeftTrapezoidIndex()).setLowerLeftTrapezoidIndex(t);
                            trap(trap(tn).getUpperLeftTrapezoidIndex()).setLowerLeftTrapezoidIndex(tn);
                            trap(trap(tn).getUpperRightTrapezoidIndex()).setLowerLeftTrapezoidIndex(tn);
                        }
                        else {
                            trap(tn).setUpperRightTrapezoidIndex(-1);
                            trap(tn).setUpperLeftTrapezoidIndex(trap(t).getUpperRightTrapezoidIndex());
                            trap(t).setUpperRightTrapezoidIndex(trap(t).getUpperLeftTrapezoidIndex());
                            trap(t).setUpperLeftTrapezoidIndex(trap(t).getSavedUpperNeighborIndex());

                            trap(trap(t).getUpperLeftTrapezoidIndex()).setLowerLeftTrapezoidIndex(t);
                            trap(trap(t).getUpperRightTrapezoidIndex()).setLowerLeftTrapezoidIndex(t);
                            trap(trap(tn).getUpperLeftTrapezoidIndex()).setLowerLeftTrapezoidIndex(tn);
                        }
                        trap(t).setSavedUpperNeighborIndex(0);
                        trap(tn).setSavedUpperNeighborIndex(0);
                    }
                    else {
                        trap(tn).setUpperLeftTrapezoidIndex(trap(t).getUpperRightTrapezoidIndex());
                        trap(t).setUpperRightTrapezoidIndex(-1);
                        trap(tn).setUpperRightTrapezoidIndex(-1);
                        trap(trap(tn).getUpperLeftTrapezoidIndex()).setLowerLeftTrapezoidIndex(tn);
                    }
                }
                else {
                    int tmpUpperIndex = trap(t).getUpperLeftTrapezoidIndex();
                    int td0 = trap(tmpUpperIndex).getLowerLeftTrapezoidIndex();
                    int td1 = trap(tmpUpperIndex).getLowerRightTrapezoidIndex();
                    if (td0 > 0 && td1 > 0) {
                        if ((trap(td0).getRightSegmentIndex() > 0) &&
                            !_Construct.isLeftOf(trap(td0).getRightSegmentIndex(), s.getEndPoint())) {
                            trap(t).setUpperLeftTrapezoidIndex(-1);
                            trap(t).setUpperRightTrapezoidIndex(-1);
                            trap(tn).setUpperRightTrapezoidIndex(-1);
                            trap(trap(tn).getUpperLeftTrapezoidIndex()).setLowerRightTrapezoidIndex(tn);
                        }
                        else {
                            trap(tn).setUpperLeftTrapezoidIndex(-1);
                            trap(tn).setUpperRightTrapezoidIndex(-1);
                            trap(t).setUpperRightTrapezoidIndex(-1);
                            trap(trap(t).getUpperLeftTrapezoidIndex()).setLowerLeftTrapezoidIndex(t);
                        }
                    }
                    else {
                        trap(trap(t).getUpperLeftTrapezoidIndex()).setLowerLeftTrapezoidIndex(t);
                        trap(trap(t).getUpperLeftTrapezoidIndex()).setLowerRightTrapezoidIndex(tn);
                    }
                }

                if (_Construct.equalTo(trap(t).getLowerPoint(), trap(tlast).getLowerPoint()) && tribot != 0) {
                    tmptriseg = isSwapped.isValue() ? _Construct.getSegments().get(segmentIndex).getPreviousSegmentIndex()
                                                : _Construct.getSegments().get(segmentIndex).getNextSegmentIndex();
                    if ((tmptriseg > 0) && _Construct.isLeftOf(tmptriseg, s.getStartPoint())) {
                        trap(trap(t).getLowerRightTrapezoidIndex()).setUpperLeftTrapezoidIndex(t);
                        trap(tn).setLowerLeftTrapezoidIndex(-1);
                        trap(tn).setLowerRightTrapezoidIndex(-1);
                    }
                    else {
                        trap(trap(tn).getLowerRightTrapezoidIndex()).setUpperRightTrapezoidIndex(tn);
                        trap(t).setLowerLeftTrapezoidIndex(-1);
                        trap(t).setLowerRightTrapezoidIndex(-1);
                    }
                }
                else {
                    if ((trap(trap(t).getLowerRightTrapezoidIndex()).getUpperLeftTrapezoidIndex() > 0) &&
                        (trap(trap(t).getLowerRightTrapezoidIndex()).getUpperRightTrapezoidIndex() > 0)) {
                        if (trap(trap(t).getLowerRightTrapezoidIndex()).getUpperLeftTrapezoidIndex() == t) {
                            trap(trap(t).getLowerRightTrapezoidIndex()).setSavedUpperNeighborIndex(trap(trap(t).getLowerRightTrapezoidIndex()).getUpperRightTrapezoidIndex());
                            trap(trap(t).getLowerRightTrapezoidIndex()).setSavedUpperNeighborSide(_Construct.S_LEFT);
                        }
                        else {
                            trap(trap(t).getLowerRightTrapezoidIndex()).setSavedUpperNeighborIndex(trap(trap(t).getLowerRightTrapezoidIndex()).getUpperLeftTrapezoidIndex());
                            trap(trap(t).getLowerRightTrapezoidIndex()).setSavedUpperNeighborSide(_Construct.S_RIGHT);
                        }
                    }
                    trap(trap(t).getLowerRightTrapezoidIndex()).setUpperLeftTrapezoidIndex(t);
                    trap(trap(t).getLowerRightTrapezoidIndex()).setUpperRightTrapezoidIndex(tn);
                }
                t = trap(t).getLowerRightTrapezoidIndex();
            }
            else {
                int tnext;
                boolean isD0;

                // The two lower neighbours meet at the lower point
                isD0 = !_Construct.isLeftOf(s.getStartPoint(), s.getEndPoint(), trap(t).getLowerPoint());

                if ((trap(t).getUpperLeftTrapezoidIndex() > 0) &&
                    (trap(t).getUpperRightTrapezoidIndex() > 0)) {
                    if (trap(t).getSavedUpperNeighborIndex() > 0) {
                        if (trap(t).getSavedUpperNeighborSide() == _Construct.S_LEFT) {
                            trap(tn).setUpperLeftTrapezoidIndex(trap(t).getUpperRightTrapezoidIndex());
                            trap(t).setUpperRightTrapezoidIndex(-1);
                            trap(tn).setUpperRightTrapezoidIndex(trap(t).getSavedUpperNeighborIndex());

                            trap(trap(t).getUpperLeftTrapezoidIndex()).setLowerLeftTrapezoidIndex(t);
                            trap(trap(tn).getUpperLeftTrapezoidIndex()).setLowerLeftTrapezoidIndex(tn);
                            trap(trap(tn).getUpperRightTrapezoidIndex()).setLowerLeftTrapezoidIndex(tn);
                        }
                        else {
                            trap(tn).setUpperRightTrapezoidIndex(-1);
                            trap(tn).setUpperLeftTrapezoidIndex(trap(t).getUpperRightTrapezoidIndex());
                            trap(t).setUpperRightTrapezoidIndex(trap(t).getUpperLeftTrapezoidIndex());
                            trap(t).setUpperLeftTrapezoidIndex(trap(t).getSavedUpperNeighborIndex());

                            trap(trap(t).getUpperLeftTrapezoidIndex()).setLowerLeftTrapezoidIndex(t);
                            trap(trap(t).getUpperRightTrapezoidIndex()).setLowerLeftTrapezoidIndex(t);
                            trap(trap(tn).getUpperLeftTrapezoidIndex()).setLowerLeftTrapezoidIndex(tn);
                        }

                        trap(t).setSavedUpperNeighborIndex(0);
                        trap(tn).setSavedUpperNeighborIndex(0);
                    }
                    else {
                        trap(tn).setUpperLeftTrapezoidIndex(trap(t).getUpperRightTrapezoidIndex());
                        trap(tn).setUpperRightTrapezoidIndex(-1);
                        trap(t).setUpperRightTrapezoidIndex(-1);
                        trap(trap(tn).getUpperLeftTrapezoidIndex()).setLowerLeftTrapezoidIndex(tn);
                    }
                }
                else {
                    int tmpUpperIndex = trap(t).getUpperLeftTrapezoidIndex();
                    int td0;
                    int td1;

                    td0 = trap(tmpUpperIndex).getLowerLeftTrapezoidIndex();
                    td1 = trap(tmpUpperIndex).getLowerRightTrapezoidIndex();
                    if (td0 > 0 && td1 > 0) {
                        if ((trap(td0).getRightSegmentIndex() > 0) && !_Construct.isLeftOf(trap(td0).getRightSegmentIndex(), s.getEndPoint())) {
                            trap(t).setUpperLeftTrapezoidIndex(-1);
                            trap(t).setUpperRightTrapezoidIndex(-1);
                            trap(tn).setUpperRightTrapezoidIndex(-1);
                            trap(trap(tn).getUpperLeftTrapezoidIndex()).setLowerRightTrapezoidIndex(tn);
                        }
                        else {
                            trap(tn).setUpperLeftTrapezoidIndex(-1);
                            trap(tn).setUpperRightTrapezoidIndex(-1);
                            trap(t).setUpperRightTrapezoidIndex(-1);
                            trap(trap(t).getUpperLeftTrapezoidIndex()).setLowerLeftTrapezoidIndex(t);
                        }
                    }
                    else {
                        trap(trap(t).getUpperLeftTrapezoidIndex()).setLowerLeftTrapezoidIndex(t);
                        trap(trap(t).getUpperLeftTrapezoidIndex()).setLowerRightTrapezoidIndex(tn);
                    }
                }

                if (_Construct.equalTo(trap(t).getLowerPoint(), trap(tlast).getLowerPoint()) && tribot != 0) {
                    // [SEID1991].3 This case arises only at the lowest trapezoid
                    // (tlast) when the lower endpoint of the segment is already
                    // inserted. Both lower neighbours are split between t (left)
                    // and tn (right); the traversal then terminates.
                    trap(trap(t).getLowerLeftTrapezoidIndex()).setUpperLeftTrapezoidIndex(t);
                    trap(trap(t).getLowerLeftTrapezoidIndex()).setUpperRightTrapezoidIndex(-1);
                    trap(trap(t).getLowerRightTrapezoidIndex()).setUpperLeftTrapezoidIndex(tn);
                    trap(trap(t).getLowerRightTrapezoidIndex()).setUpperRightTrapezoidIndex(-1);

                    trap(tn).setLowerLeftTrapezoidIndex(trap(t).getLowerRightTrapezoidIndex());
                    trap(t).setLowerRightTrapezoidIndex(-1);
                    trap(tn).setLowerRightTrapezoidIndex(-1);

                    tnext = trap(t).getLowerRightTrapezoidIndex();
                }
                else if (isD0) {
                    trap(trap(t).getLowerLeftTrapezoidIndex()).setUpperLeftTrapezoidIndex(t);
                    trap(trap(t).getLowerLeftTrapezoidIndex()).setUpperRightTrapezoidIndex(tn);
                    trap(trap(t).getLowerRightTrapezoidIndex()).setUpperLeftTrapezoidIndex(tn);
                    trap(trap(t).getLowerRightTrapezoidIndex()).setUpperRightTrapezoidIndex(-1);

                    trap(t).setLowerRightTrapezoidIndex(-1);

                    tnext = trap(t).getLowerLeftTrapezoidIndex();
                }
                else {
                    trap(trap(t).getLowerLeftTrapezoidIndex()).setUpperLeftTrapezoidIndex(t);
                    trap(trap(t).getLowerLeftTrapezoidIndex()).setUpperRightTrapezoidIndex(-1);
                    trap(trap(t).getLowerRightTrapezoidIndex()).setUpperLeftTrapezoidIndex(t);
                    trap(trap(t).getLowerRightTrapezoidIndex()).setUpperRightTrapezoidIndex(tn);

                    trap(tn).setLowerLeftTrapezoidIndex(trap(t).getLowerRightTrapezoidIndex());
                    trap(tn).setLowerRightTrapezoidIndex(-1);

                    tnext = trap(t).getLowerRightTrapezoidIndex();
                }

                t = tnext;
            }
            trap(savedTrapezoidIndex).setRightSegmentIndex(segmentIndex);
            trap(savedNewTrapezoidIndex).setLeftSegmentIndex(segmentIndex);
        }

        tfirstl = tfirst;
        tlastl = tlast;
        mergeTrapezoids(segmentIndex, tfirstl, tlastl, _Construct.S_LEFT);
        mergeTrapezoids(segmentIndex, tfirstr, tlastr, _Construct.S_RIGHT);
        _Construct.getSegments().get(segmentIndex).setInserted(true);
        return 0;
    }
}
