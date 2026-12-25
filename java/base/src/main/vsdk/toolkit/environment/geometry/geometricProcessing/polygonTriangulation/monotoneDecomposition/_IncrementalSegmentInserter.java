package vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.monotoneDecomposition;

import vsdk.toolkit.common.linealAlgebra.Vector2Dd;

/**
Step 3.1.1 of [SEID1991].3: adds a segment to T(S) and Q(S).
*/
public final class _IncrementalSegmentInserter {
    private _IncrementalSegmentInserter() {}
    private static _TriangulationTrapezoid trap(int i) { return _Construct.trapezoidAt(i); }

    private static final class BoolRef {
        boolean value;
    }

    private static void normalizeSegmentForInsertion(_TriangulationSegment segment, BoolRef isSwapped) {
        isSwapped.value = false;
        if (_Construct.greaterThan(segment.getEndPoint(), segment.getStartPoint())) {
            Vector2Dd swapPoint = new Vector2Dd(segment.getStartPoint());
            _TriangulationTrapezoidQueryNode tmp = segment.getStartPointQueryNode();
            segment.getStartPoint().set(segment.getEndPoint());
            segment.getEndPoint().set(swapPoint);
            segment.setStartPointQueryNode(segment.getEndPointQueryNode());
            segment.setEndPointQueryNode(tmp);
            isSwapped.value = true;
        }
    }

    private static void updateLowerNeighbourLinksAfterSplit(int splitTrapIndex, int originalUpperTrapIndex) {
        int tmpDownIndex;

        if (((tmpDownIndex = _Construct.trapezoids.get(splitTrapIndex).getLowerLeftTrapezoidIndex()) > 0) &&
            (_Construct.trapezoids.get(tmpDownIndex).getUpperLeftTrapezoidIndex() == originalUpperTrapIndex)) {
            _Construct.trapezoids.get(tmpDownIndex).setUpperLeftTrapezoidIndex(splitTrapIndex);
        }
        if (((tmpDownIndex = _Construct.trapezoids.get(splitTrapIndex).getLowerLeftTrapezoidIndex()) > 0) &&
            (_Construct.trapezoids.get(tmpDownIndex).getUpperRightTrapezoidIndex() == originalUpperTrapIndex)) {
            _Construct.trapezoids.get(tmpDownIndex).setUpperRightTrapezoidIndex(splitTrapIndex);
        }

        if (((tmpDownIndex = _Construct.trapezoids.get(splitTrapIndex).getLowerRightTrapezoidIndex()) > 0) &&
            (_Construct.trapezoids.get(tmpDownIndex).getUpperLeftTrapezoidIndex() == originalUpperTrapIndex)) {
            _Construct.trapezoids.get(tmpDownIndex).setUpperLeftTrapezoidIndex(splitTrapIndex);
        }
        if (((tmpDownIndex = _Construct.trapezoids.get(splitTrapIndex).getLowerRightTrapezoidIndex()) > 0) &&
            (_Construct.trapezoids.get(tmpDownIndex).getUpperRightTrapezoidIndex() == originalUpperTrapIndex)) {
            _Construct.trapezoids.get(tmpDownIndex).setUpperRightTrapezoidIndex(splitTrapIndex);
        }
    }

    /**
    Splits the trapezoid that contains the endpoint by a horizontal line. Its sink
    becomes a Y node.
    */
    private static int splitTrapezoidAtEndpoint(int segmentIndex, _TriangulationSegment segment, boolean useFirstEndpoint) {
        Vector2Dd endpoint = useFirstEndpoint ? segment.getStartPoint() : segment.getEndPoint();
        Vector2Dd otherEndpoint = useFirstEndpoint ? segment.getEndPoint() : segment.getStartPoint();

        int upperTrapezoid = (useFirstEndpoint ? segment.getStartPointQueryNode() : segment.getEndPointQueryNode())
            .locateEndpoint(endpoint, otherEndpoint);
        int splitTrapIndex = _Construct.allocateTrapezoidIndex();
        if (splitTrapIndex < 0) return -1;

        _Construct.trapezoids.set(splitTrapIndex, new _TriangulationTrapezoid());
        _Construct.trapezoids.get(splitTrapIndex).setStatus(_Construct.ST_VALID);
        _Construct.trapezoids.get(splitTrapIndex).copyFrom(_Construct.trapezoids.get(upperTrapezoid));

        _Construct.trapezoids.get(upperTrapezoid).getLowerPoint().setY(endpoint.y());
        _Construct.trapezoids.get(upperTrapezoid).getLowerPoint().setX(endpoint.x());
        _Construct.trapezoids.get(splitTrapIndex).getUpperPoint().setY(endpoint.y());
        _Construct.trapezoids.get(splitTrapIndex).getUpperPoint().setX(endpoint.x());

        _Construct.trapezoids.get(upperTrapezoid).setLowerLeftTrapezoidIndex(splitTrapIndex);
        _Construct.trapezoids.get(upperTrapezoid).setLowerRightTrapezoidIndex(0);
        _Construct.trapezoids.get(splitTrapIndex).setUpperLeftTrapezoidIndex(upperTrapezoid);
        _Construct.trapezoids.get(splitTrapIndex).setUpperRightTrapezoidIndex(0);

        updateLowerNeighbourLinksAfterSplit(splitTrapIndex, upperTrapezoid);

        _TriangulationTrapezoidQueryNode upperSinkNode = _Construct.allocateQueryNode();
        _TriangulationTrapezoidQueryNode lowerSinkNode = _Construct.allocateQueryNode();
        _TriangulationTrapezoidQueryNode querySplitNode = _Construct.trapezoids.get(upperTrapezoid).getSinkNode();

        querySplitNode.setQueryNodeType(_Construct.T_Y);
        querySplitNode.getSplitPoint().set(endpoint);
        querySplitNode.setSegmentIndex(segmentIndex);
        querySplitNode.setLeftChild(lowerSinkNode);
        querySplitNode.setRightChild(upperSinkNode);

        upperSinkNode.setQueryNodeType(_Construct.T_SINK);
        upperSinkNode.setTrapezoidIndex(upperTrapezoid);
        upperSinkNode.setParent(querySplitNode);

        lowerSinkNode.setQueryNodeType(_Construct.T_SINK);
        lowerSinkNode.setTrapezoidIndex(splitTrapIndex);
        lowerSinkNode.setParent(querySplitNode);

        _Construct.trapezoids.get(upperTrapezoid).setSinkNode(upperSinkNode);
        _Construct.trapezoids.get(splitTrapIndex).setSinkNode(lowerSinkNode);

        return useFirstEndpoint ? splitTrapIndex : upperTrapezoid;
    }

    private static int locateOrInsertEndpointTrapezoid(
        int segmentIndex, _TriangulationSegment segment, boolean useFirstEndpoint,
        boolean endpointAlreadyInserted, BoolRef wasEndpointInserted) {
        Vector2Dd endpoint = useFirstEndpoint ? segment.getStartPoint() : segment.getEndPoint();
        Vector2Dd otherEndpoint = useFirstEndpoint ? segment.getEndPoint() : segment.getStartPoint();

        wasEndpointInserted.value = false;
        if (endpointAlreadyInserted) {
            return (useFirstEndpoint ? segment.getStartPointQueryNode() : segment.getEndPointQueryNode())
                .locateEndpoint(endpoint, otherEndpoint);
        }

        wasEndpointInserted.value = true;
        return splitTrapezoidAtEndpoint(segmentIndex, segment, useFirstEndpoint);
    }

    private static boolean inserted(int segmentIndex, int whichpt) {
        if (whichpt == _Construct.SEGMENT_FIRST_ENDPOINT) {
            return _Construct.segments.get(_Construct.segments.get(segmentIndex).getPreviousSegmentIndex()).isInserted();
        }
        return _Construct.segments.get(_Construct.segments.get(segmentIndex).getNextSegmentIndex()).isInserted();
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
                    _TriangulationTrapezoidQueryNode ptnext = trap(tnext).getSinkNode().getParent();

                    if (ptnext.getLeftChild() == trap(tnext).getSinkNode()) ptnext.setLeftChild(trap(t).getSinkNode());
                    else ptnext.setRightChild(trap(t).getSinkNode());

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
        _TriangulationTrapezoidQueryNode sk;
        int tfirst;
        int tlast;
        int tfirstr = 0;
        int tlastr = 0;
        int tfirstl;
        int tlastl;
        _TriangulationTrapezoidQueryNode i1;
        _TriangulationTrapezoidQueryNode i2;
        int t;
        int tn;
        int tribot = 0;
        BoolRef isSwapped = new BoolRef();
        int tmptriseg;

        _TriangulationSegment src = _Construct.segments.get(segmentIndex);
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
            isSwapped.value ? inserted(segmentIndex, _Construct.SEGMENT_LAST_ENDPOINT)
                            : inserted(segmentIndex, _Construct.SEGMENT_FIRST_ENDPOINT);
        tfirst = locateOrInsertEndpointTrapezoid(segmentIndex, s, true, endpoint0AlreadyInserted, insertedFirstEndpoint);
        if (tfirst < 0) return -1;

        BoolRef insertedLastEndpoint = new BoolRef();
        boolean endpoint1AlreadyInserted =
            isSwapped.value ? inserted(segmentIndex, _Construct.SEGMENT_FIRST_ENDPOINT)
                            : inserted(segmentIndex, _Construct.SEGMENT_LAST_ENDPOINT);
        tlast = locateOrInsertEndpointTrapezoid(segmentIndex, s, false, endpoint1AlreadyInserted, insertedLastEndpoint);
        if (tlast < 0) return -1;
        tribot = insertedLastEndpoint.value ? 0 : 1;

        t = tfirst;
        while ((t > 0) && _Construct.greaterThanEqualTo(trap(t).getLowerPoint(), trap(tlast).getLowerPoint())) {
            int savedTrapezoidIndex;
            int savedNewTrapezoidIndex;
            sk = trap(t).getSinkNode();
            i1 = _Construct.allocateQueryNode();
            i2 = _Construct.allocateQueryNode();

            sk.setQueryNodeType(_Construct.T_X);
            sk.setSegmentIndex(segmentIndex);
            sk.setLeftChild(i1);
            sk.setRightChild(i2);

            i1.setQueryNodeType(_Construct.T_SINK);
            i1.setTrapezoidIndex(t);
            i1.setParent(sk);

            i2.setQueryNodeType(_Construct.T_SINK);
            tn = _Construct.allocateTrapezoidIndex();
            if (tn < 0) return -1;
            _Construct.trapezoids.set(tn, new _TriangulationTrapezoid());
            i2.setTrapezoidIndex(tn);
            trap(tn).setStatus(_Construct.ST_VALID);
            i2.setParent(sk);

            if (t == tfirst) tfirstr = tn;
            if (_Construct.equalTo(trap(t).getLowerPoint(), trap(tlast).getLowerPoint())) tlastr = tn;

            trap(tn).copyFrom(trap(t));
            trap(t).setSinkNode(i1);
            trap(tn).setSinkNode(i2);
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
                    tmptriseg = isSwapped.value ? _Construct.segments.get(segmentIndex).getPreviousSegmentIndex()
                                                : _Construct.segments.get(segmentIndex).getNextSegmentIndex();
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
                    tmptriseg = isSwapped.value ? _Construct.segments.get(segmentIndex).getPreviousSegmentIndex()
                                                : _Construct.segments.get(segmentIndex).getNextSegmentIndex();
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
        _Construct.segments.get(segmentIndex).setInserted(true);
        return 0;
    }
}
