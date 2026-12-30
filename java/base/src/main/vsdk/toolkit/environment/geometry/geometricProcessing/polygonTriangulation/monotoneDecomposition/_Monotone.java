package vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.monotoneDecomposition;

import java.util.ArrayList;
import java.util.Collections;
import java.util.List;

import vsdk.toolkit.common.VSDKFatalException;
import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.planar._PlanarPredicates;

/**
Triangulation of a polygon from its trapezoidation, with the three stages of the
proof of the lemma 1 of [SEID1991].2. The first two are done together: the
trapezoids of the interior are visited from one of them, and a diagonal is added in
each one that has two vertices on its boundary that are not on the same side.
*/
public final class _Monotone {
    public static final int TR_FROM_UP = 1;
    public static final int TR_FROM_DN = 2;

    public static final int TRI_LHS = 1;
    public static final int TRI_RHS = 2;

    private static _MonotoneChainNode[] monotoneChainNodes;
    private static _VertexChain[] vertexChains;
    private static int[] monotonePolygonEntryNode;
    private static int[] visitedTrapezoids;
    private static int[] reflexChain;
    private static final ArrayList<int[]> pendingTrapezoids = new ArrayList<>();
    private static int nextChainNodeIndex;
    private static int nextMonotonePolygonIndex;

    /**
    A polygon with n vertices and h holes has n + 2*h - 2 triangles, so it has
    less than 2*n diagonals. Each diagonal adds one monotone polygon and two
    chain nodes. The vertices are numbered from 1.
    */
    private static void prepareTables(int n) {
        monotoneChainNodes = new _MonotoneChainNode[5 * n + 1];
        for (int i = 0; i < monotoneChainNodes.length; i++) {
            monotoneChainNodes[i] = new _MonotoneChainNode();
        }
        vertexChains = new _VertexChain[n + 1];
        for (int i = 0; i < vertexChains.length; i++) {
            vertexChains[i] = new _VertexChain();
        }
        monotonePolygonEntryNode = new int[2 * n + 1];
        visitedTrapezoids = new int[_Construct.getTrapezoids().size()];
        reflexChain = new int[n + 1];
        pendingTrapezoids.clear();
    }

    private _Monotone() {}

    private static int newMonotone() { return ++nextMonotonePolygonIndex; }
    private static int newChainElement() { return ++nextChainNodeIndex; }

    /**
    @return true if the edge from the base to a needs a smaller counterclockwise
    turn than the one to b, to reach the direction of the other point
    */
    private static boolean isCloserEdge(Vector2Dd base, Vector2Dd a, Vector2Dd b, Vector2Dd other) {
        boolean isSmallTurnA = _PlanarPredicates.orientation(base, a, other) >= 0;
        boolean isSmallTurnB = _PlanarPredicates.orientation(base, b, other) >= 0;

        if (isSmallTurnA != isSmallTurnB) return isSmallTurnA;
        return _PlanarPredicates.orientation(base, b, a) > 0;
    }

    /**
    A vertex with diagonals belongs to several monotone polygons.
    @return slot of the edge of the vertex that starts the polygon where the
    diagonal to the other point is
    */
    private static int findSlot(_VertexChain vertex, Vector2Dd other) {
        int slot = 0;
        for (int i = 1; i < vertex.getAdjacencySlotCount(); i++) {
            if (isCloserEdge(vertex.getPoint(),
                    vertexChains[vertex.getAdjacentVertexIndices()[i]].getPoint(),
                    vertexChains[vertex.getAdjacentVertexIndices()[slot]].getPoint(), other)) {
                slot = i;
            }
        }
        return slot;
    }

    private static int makeNewMonotonePolygon(int mcur, int v0, int v1) {
        int mnew;

        if (v0 <= 0 || v1 <= 0) {
            return mcur;
        }

        /// BORROW: `get`; valid in this method.
        _VertexChain vp0Ref = vertexChains[v0];
        /// BORROW: `get`; valid in this method.
        _VertexChain vp1Ref = vertexChains[v1];

        if (vp0Ref.getAdjacencySlotCount() >= vp0Ref.getAdjacentVertexIndices().length ||
            vp1Ref.getAdjacencySlotCount() >= vp1Ref.getAdjacentVertexIndices().length ||
            nextMonotonePolygonIndex + 1 >= monotonePolygonEntryNode.length ||
            nextChainNodeIndex + 2 >= monotoneChainNodes.length) {
            throw new VSDKFatalException(_Construct.INVALID_CONTOURS);
        }

        mnew = newMonotone();

        int ip = findSlot(vp0Ref, vp1Ref.getPoint());
        int iq = findSlot(vp1Ref, vp0Ref.getPoint());

        int p = vp0Ref.getChainNodeIndicesByAdjacency()[ip];
        int q = vp1Ref.getChainNodeIndicesByAdjacency()[iq];

        int i = newChainElement();
        int j = newChainElement();

        monotoneChainNodes[i].setVertexIndex(v0);
        monotoneChainNodes[j].setVertexIndex(v1);

        monotoneChainNodes[i].setNextNodeIndex(monotoneChainNodes[p].getNextNodeIndex());
        monotoneChainNodes[monotoneChainNodes[p].getNextNodeIndex()].setPreviousNodeIndex(i);
        monotoneChainNodes[i].setPreviousNodeIndex(j);
        monotoneChainNodes[j].setNextNodeIndex(i);
        monotoneChainNodes[j].setPreviousNodeIndex(monotoneChainNodes[q].getPreviousNodeIndex());
        monotoneChainNodes[monotoneChainNodes[q].getPreviousNodeIndex()].setNextNodeIndex(j);

        monotoneChainNodes[p].setNextNodeIndex(q);
        monotoneChainNodes[q].setPreviousNodeIndex(p);

        int nf0 = vp0Ref.getAdjacencySlotCount();
        int nf1 = vp1Ref.getAdjacencySlotCount();

        vp0Ref.getAdjacentVertexIndices()[ip] = v1;

        vp0Ref.getChainNodeIndicesByAdjacency()[nf0] = i;
        vp0Ref.getAdjacentVertexIndices()[nf0] = monotoneChainNodes[monotoneChainNodes[i].getNextNodeIndex()].getVertexIndex();
        vp1Ref.getChainNodeIndicesByAdjacency()[nf1] = j;
        vp1Ref.getAdjacentVertexIndices()[nf1] = v0;

        vp0Ref.setAdjacencySlotCount(vp0Ref.getAdjacencySlotCount() + 1);
        vp1Ref.setAdjacencySlotCount(vp1Ref.getAdjacencySlotCount() + 1);

        monotonePolygonEntryNode[mcur] = p;
        monotonePolygonEntryNode[mnew] = i;
        return mnew;
    }

    public static int monotonateTrapezoids(int n) {
        prepareTables(n);

        int trapezoidStart = -1;
        for (int i = 0; i < _Construct.getTrapezoids().size(); i++) {
            /// BORROW: element of the list of `getTrapezoids`; valid in this method.
            _TriangulationTrapezoid tRef = _Construct.getTrapezoids().get(i);
            if (tRef != null && tRef.insidePolygon() != 0) {
                trapezoidStart = i;
                break;
            }
        }
        if (trapezoidStart < 0) return 0;

        for (int i = 1; i <= n; i++) {
            monotoneChainNodes[i].setPreviousNodeIndex(_Construct.segmentAt(i).getPreviousSegmentIndex());
            monotoneChainNodes[i].setNextNodeIndex(_Construct.segmentAt(i).getNextSegmentIndex());
            monotoneChainNodes[i].setVertexIndex(i);
            vertexChains[i].getPoint().set(_Construct.segmentAt(i).getStartPoint());
            vertexChains[i].getAdjacentVertexIndices()[0] = _Construct.segmentAt(i).getNextSegmentIndex();
            vertexChains[i].getChainNodeIndicesByAdjacency()[0] = i;
            vertexChains[i].setAdjacencySlotCount(1);
        }

        nextChainNodeIndex = n;
        nextMonotonePolygonIndex = 0;
        monotonePolygonEntryNode[0] = 1;

        /// BORROW: result of `_Construct.trapezoidAt`; valid in this method.
        _TriangulationTrapezoid startRef = _Construct.trapezoidAt(trapezoidStart);
        if (startRef.getUpperLeftTrapezoidIndex() > 0) {
            traversePolygon(trapezoidStart, startRef.getUpperLeftTrapezoidIndex(), TR_FROM_UP);
        }
        else if (startRef.getLowerLeftTrapezoidIndex() > 0) {
            traversePolygon(trapezoidStart, startRef.getLowerLeftTrapezoidIndex(), TR_FROM_DN);
        }

        return newMonotone();
    }

    /**
    The trapezoids are visited in depth, without recursion: the ones that are added
    to the list by a trapezoid are visited in the same order, before the previous
    ones of the list.
    */
    private static void traversePolygon(int trnum, int from, int dir) {
        visitLater(0, trnum, from, dir);
        while (!pendingTrapezoids.isEmpty()) {
            int[] next = pendingTrapezoids.remove(pendingTrapezoids.size() - 1);
            int previousCount = pendingTrapezoids.size();
            visitTrapezoid(next[0], next[1], next[2], next[3]);
            Collections.reverse(
                pendingTrapezoids.subList(previousCount, pendingTrapezoids.size()));
        }
    }

    private static void visitLater(int mcur, int trnum, int from, int dir) {
        if (trnum > 0 && visitedTrapezoids[trnum] == 0) {
            pendingTrapezoids.add(new int[] { mcur, trnum, from, dir });
        }
    }

    private static void visitTrapezoid(int mcur, int trnum, int from, int dir) {
        /// BORROW: result of `_Construct.trapezoidAt`; valid in this method.
        _TriangulationTrapezoid trapezoidRef;
        int mnew;
        int v0;
        int v1;

        if (visitedTrapezoids[trnum] != 0) return;
        trapezoidRef = _Construct.trapezoidAt(trnum);
        visitedTrapezoids[trnum] = 1;

        if ((trapezoidRef.getUpperLeftTrapezoidIndex() <= 0) && (trapezoidRef.getUpperRightTrapezoidIndex() <= 0)) {
            if ((trapezoidRef.getLowerLeftTrapezoidIndex() > 0) && (trapezoidRef.getLowerRightTrapezoidIndex() > 0)) {
                v0 = _Construct.trapezoidAt(trapezoidRef.getLowerRightTrapezoidIndex()).getLeftSegmentIndex();
                v1 = trapezoidRef.getLeftSegmentIndex();
                if (from == trapezoidRef.getLowerRightTrapezoidIndex()) {
                    mnew = makeNewMonotonePolygon(mcur, v1, v0);
                    visitLater(mcur, trapezoidRef.getLowerRightTrapezoidIndex(), trnum, TR_FROM_UP);
                    visitLater(mnew, trapezoidRef.getLowerLeftTrapezoidIndex(), trnum, TR_FROM_UP);
                }
                else {
                    mnew = makeNewMonotonePolygon(mcur, v0, v1);
                    visitLater(mcur, trapezoidRef.getLowerLeftTrapezoidIndex(), trnum, TR_FROM_UP);
                    visitLater(mnew, trapezoidRef.getLowerRightTrapezoidIndex(), trnum, TR_FROM_UP);
                }
            }
            else {
                visitLater(mcur, trapezoidRef.getUpperLeftTrapezoidIndex(), trnum, TR_FROM_DN);
                visitLater(mcur, trapezoidRef.getUpperRightTrapezoidIndex(), trnum, TR_FROM_DN);
                visitLater(mcur, trapezoidRef.getLowerLeftTrapezoidIndex(), trnum, TR_FROM_UP);
                visitLater(mcur, trapezoidRef.getLowerRightTrapezoidIndex(), trnum, TR_FROM_UP);
            }
        }
        else if ((trapezoidRef.getLowerLeftTrapezoidIndex() <= 0) && (trapezoidRef.getLowerRightTrapezoidIndex() <= 0)) {
            if ((trapezoidRef.getUpperLeftTrapezoidIndex() > 0) && (trapezoidRef.getUpperRightTrapezoidIndex() > 0)) {
                v0 = trapezoidRef.getRightSegmentIndex();
                v1 = _Construct.trapezoidAt(trapezoidRef.getUpperLeftTrapezoidIndex()).getRightSegmentIndex();
                if (from == trapezoidRef.getUpperRightTrapezoidIndex()) {
                    mnew = makeNewMonotonePolygon(mcur, v1, v0);
                    visitLater(mcur, trapezoidRef.getUpperRightTrapezoidIndex(), trnum, TR_FROM_DN);
                    visitLater(mnew, trapezoidRef.getUpperLeftTrapezoidIndex(), trnum, TR_FROM_DN);
                }
                else {
                    mnew = makeNewMonotonePolygon(mcur, v0, v1);
                    visitLater(mcur, trapezoidRef.getUpperLeftTrapezoidIndex(), trnum, TR_FROM_DN);
                    visitLater(mnew, trapezoidRef.getUpperRightTrapezoidIndex(), trnum, TR_FROM_DN);
                }
            }
            else {
                visitLater(mcur, trapezoidRef.getUpperLeftTrapezoidIndex(), trnum, TR_FROM_DN);
                visitLater(mcur, trapezoidRef.getUpperRightTrapezoidIndex(), trnum, TR_FROM_DN);
                visitLater(mcur, trapezoidRef.getLowerLeftTrapezoidIndex(), trnum, TR_FROM_UP);
                visitLater(mcur, trapezoidRef.getLowerRightTrapezoidIndex(), trnum, TR_FROM_UP);
            }
        }
        else if ((trapezoidRef.getUpperLeftTrapezoidIndex() > 0) && (trapezoidRef.getUpperRightTrapezoidIndex() > 0)) {
            if ((trapezoidRef.getLowerLeftTrapezoidIndex() > 0) && (trapezoidRef.getLowerRightTrapezoidIndex() > 0)) {
                v0 = _Construct.trapezoidAt(trapezoidRef.getLowerRightTrapezoidIndex()).getLeftSegmentIndex();
                v1 = _Construct.trapezoidAt(trapezoidRef.getUpperLeftTrapezoidIndex()).getRightSegmentIndex();
                if (((dir == TR_FROM_DN) && (trapezoidRef.getLowerRightTrapezoidIndex() == from)) ||
                    ((dir == TR_FROM_UP) && (trapezoidRef.getUpperRightTrapezoidIndex() == from))) {
                    mnew = makeNewMonotonePolygon(mcur, v1, v0);
                    visitLater(mcur, trapezoidRef.getUpperRightTrapezoidIndex(), trnum, TR_FROM_DN);
                    visitLater(mcur, trapezoidRef.getLowerRightTrapezoidIndex(), trnum, TR_FROM_UP);
                    visitLater(mnew, trapezoidRef.getUpperLeftTrapezoidIndex(), trnum, TR_FROM_DN);
                    visitLater(mnew, trapezoidRef.getLowerLeftTrapezoidIndex(), trnum, TR_FROM_UP);
                }
                else {
                    mnew = makeNewMonotonePolygon(mcur, v0, v1);
                    visitLater(mcur, trapezoidRef.getUpperLeftTrapezoidIndex(), trnum, TR_FROM_DN);
                    visitLater(mcur, trapezoidRef.getLowerLeftTrapezoidIndex(), trnum, TR_FROM_UP);
                    visitLater(mnew, trapezoidRef.getUpperRightTrapezoidIndex(), trnum, TR_FROM_DN);
                    visitLater(mnew, trapezoidRef.getLowerRightTrapezoidIndex(), trnum, TR_FROM_UP);
                }
            }
            else {
                if (_Construct.equalTo(trapezoidRef.getLowerPoint(), _Construct.segmentAt(trapezoidRef.getLeftSegmentIndex()).getEndPoint())) {
                    v0 = _Construct.trapezoidAt(trapezoidRef.getUpperLeftTrapezoidIndex()).getRightSegmentIndex();
                    v1 = _Construct.segmentAt(trapezoidRef.getLeftSegmentIndex()).getNextSegmentIndex();
                    if ((dir == TR_FROM_UP) && (trapezoidRef.getUpperLeftTrapezoidIndex() == from)) {
                        mnew = makeNewMonotonePolygon(mcur, v1, v0);
                        visitLater(mcur, trapezoidRef.getUpperLeftTrapezoidIndex(), trnum, TR_FROM_DN);
                        visitLater(mnew, trapezoidRef.getLowerLeftTrapezoidIndex(), trnum, TR_FROM_UP);
                        visitLater(mnew, trapezoidRef.getUpperRightTrapezoidIndex(), trnum, TR_FROM_DN);
                        visitLater(mnew, trapezoidRef.getLowerRightTrapezoidIndex(), trnum, TR_FROM_UP);
                    }
                    else {
                        mnew = makeNewMonotonePolygon(mcur, v0, v1);
                        visitLater(mcur, trapezoidRef.getUpperRightTrapezoidIndex(), trnum, TR_FROM_DN);
                        visitLater(mcur, trapezoidRef.getLowerLeftTrapezoidIndex(), trnum, TR_FROM_UP);
                        visitLater(mcur, trapezoidRef.getLowerRightTrapezoidIndex(), trnum, TR_FROM_UP);
                        visitLater(mnew, trapezoidRef.getUpperLeftTrapezoidIndex(), trnum, TR_FROM_DN);
                    }
                }
                else {
                    v0 = trapezoidRef.getRightSegmentIndex();
                    v1 = _Construct.trapezoidAt(trapezoidRef.getUpperLeftTrapezoidIndex()).getRightSegmentIndex();
                    if ((dir == TR_FROM_UP) && (trapezoidRef.getUpperRightTrapezoidIndex() == from)) {
                        mnew = makeNewMonotonePolygon(mcur, v1, v0);
                        visitLater(mcur, trapezoidRef.getUpperRightTrapezoidIndex(), trnum, TR_FROM_DN);
                        visitLater(mnew, trapezoidRef.getLowerRightTrapezoidIndex(), trnum, TR_FROM_UP);
                        visitLater(mnew, trapezoidRef.getLowerLeftTrapezoidIndex(), trnum, TR_FROM_UP);
                        visitLater(mnew, trapezoidRef.getUpperLeftTrapezoidIndex(), trnum, TR_FROM_DN);
                    }
                    else {
                        mnew = makeNewMonotonePolygon(mcur, v0, v1);
                        visitLater(mcur, trapezoidRef.getUpperLeftTrapezoidIndex(), trnum, TR_FROM_DN);
                        visitLater(mcur, trapezoidRef.getLowerLeftTrapezoidIndex(), trnum, TR_FROM_UP);
                        visitLater(mcur, trapezoidRef.getLowerRightTrapezoidIndex(), trnum, TR_FROM_UP);
                        visitLater(mnew, trapezoidRef.getUpperRightTrapezoidIndex(), trnum, TR_FROM_DN);
                    }
                }
            }
        }
        else if ((trapezoidRef.getUpperLeftTrapezoidIndex() > 0) || (trapezoidRef.getUpperRightTrapezoidIndex() > 0)) {
            if ((trapezoidRef.getLowerLeftTrapezoidIndex() > 0) && (trapezoidRef.getLowerRightTrapezoidIndex() > 0)) {
                if (_Construct.equalTo(trapezoidRef.getUpperPoint(), _Construct.segmentAt(trapezoidRef.getLeftSegmentIndex()).getStartPoint())) {
                    v0 = _Construct.trapezoidAt(trapezoidRef.getLowerRightTrapezoidIndex()).getLeftSegmentIndex();
                    v1 = trapezoidRef.getLeftSegmentIndex();
                    if (!((dir == TR_FROM_DN) && (trapezoidRef.getLowerLeftTrapezoidIndex() == from))) {
                        mnew = makeNewMonotonePolygon(mcur, v1, v0);
                        visitLater(mcur, trapezoidRef.getUpperRightTrapezoidIndex(), trnum, TR_FROM_DN);
                        visitLater(mcur, trapezoidRef.getLowerRightTrapezoidIndex(), trnum, TR_FROM_UP);
                        visitLater(mcur, trapezoidRef.getUpperLeftTrapezoidIndex(), trnum, TR_FROM_DN);
                        visitLater(mnew, trapezoidRef.getLowerLeftTrapezoidIndex(), trnum, TR_FROM_UP);
                    }
                    else {
                        mnew = makeNewMonotonePolygon(mcur, v0, v1);
                        visitLater(mcur, trapezoidRef.getLowerLeftTrapezoidIndex(), trnum, TR_FROM_UP);
                        visitLater(mnew, trapezoidRef.getUpperLeftTrapezoidIndex(), trnum, TR_FROM_DN);
                        visitLater(mnew, trapezoidRef.getUpperRightTrapezoidIndex(), trnum, TR_FROM_DN);
                        visitLater(mnew, trapezoidRef.getLowerRightTrapezoidIndex(), trnum, TR_FROM_UP);
                    }
                }
                else {
                    v0 = _Construct.trapezoidAt(trapezoidRef.getLowerRightTrapezoidIndex()).getLeftSegmentIndex();
                    v1 = _Construct.segmentAt(trapezoidRef.getRightSegmentIndex()).getNextSegmentIndex();
                    if ((dir == TR_FROM_DN) && (trapezoidRef.getLowerRightTrapezoidIndex() == from)) {
                        mnew = makeNewMonotonePolygon(mcur, v1, v0);
                        visitLater(mcur, trapezoidRef.getLowerRightTrapezoidIndex(), trnum, TR_FROM_UP);
                        visitLater(mnew, trapezoidRef.getUpperRightTrapezoidIndex(), trnum, TR_FROM_DN);
                        visitLater(mnew, trapezoidRef.getUpperLeftTrapezoidIndex(), trnum, TR_FROM_DN);
                        visitLater(mnew, trapezoidRef.getLowerLeftTrapezoidIndex(), trnum, TR_FROM_UP);
                    }
                    else {
                        mnew = makeNewMonotonePolygon(mcur, v0, v1);
                        visitLater(mcur, trapezoidRef.getUpperLeftTrapezoidIndex(), trnum, TR_FROM_DN);
                        visitLater(mcur, trapezoidRef.getLowerLeftTrapezoidIndex(), trnum, TR_FROM_UP);
                        visitLater(mcur, trapezoidRef.getUpperRightTrapezoidIndex(), trnum, TR_FROM_DN);
                        visitLater(mnew, trapezoidRef.getLowerRightTrapezoidIndex(), trnum, TR_FROM_UP);
                    }
                }
            }
            else {
                if (trapezoidRef.getLeftSegmentIndex() <= 0 || trapezoidRef.getRightSegmentIndex() <= 0) {
                    visitLater(mcur, trapezoidRef.getUpperLeftTrapezoidIndex(), trnum, TR_FROM_DN);
                    visitLater(mcur, trapezoidRef.getUpperRightTrapezoidIndex(), trnum, TR_FROM_DN);
                    visitLater(mcur, trapezoidRef.getLowerLeftTrapezoidIndex(), trnum, TR_FROM_UP);
                    visitLater(mcur, trapezoidRef.getLowerRightTrapezoidIndex(), trnum, TR_FROM_UP);
                    return;
                }
                if (_Construct.equalTo(trapezoidRef.getUpperPoint(), _Construct.segmentAt(trapezoidRef.getLeftSegmentIndex()).getStartPoint()) &&
                    _Construct.equalTo(trapezoidRef.getLowerPoint(), _Construct.segmentAt(trapezoidRef.getRightSegmentIndex()).getStartPoint())) {
                    v0 = trapezoidRef.getRightSegmentIndex();
                    v1 = trapezoidRef.getLeftSegmentIndex();
                    if (dir == TR_FROM_UP) {
                        mnew = makeNewMonotonePolygon(mcur, v1, v0);
                        visitLater(mcur, trapezoidRef.getUpperLeftTrapezoidIndex(), trnum, TR_FROM_DN);
                        visitLater(mcur, trapezoidRef.getUpperRightTrapezoidIndex(), trnum, TR_FROM_DN);
                        visitLater(mnew, trapezoidRef.getLowerRightTrapezoidIndex(), trnum, TR_FROM_UP);
                        visitLater(mnew, trapezoidRef.getLowerLeftTrapezoidIndex(), trnum, TR_FROM_UP);
                    }
                    else {
                        mnew = makeNewMonotonePolygon(mcur, v0, v1);
                        visitLater(mcur, trapezoidRef.getLowerRightTrapezoidIndex(), trnum, TR_FROM_UP);
                        visitLater(mcur, trapezoidRef.getLowerLeftTrapezoidIndex(), trnum, TR_FROM_UP);
                        visitLater(mnew, trapezoidRef.getUpperLeftTrapezoidIndex(), trnum, TR_FROM_DN);
                        visitLater(mnew, trapezoidRef.getUpperRightTrapezoidIndex(), trnum, TR_FROM_DN);
                    }
                }
                else if (_Construct.equalTo(trapezoidRef.getUpperPoint(), _Construct.segmentAt(trapezoidRef.getRightSegmentIndex()).getEndPoint()) &&
                         _Construct.equalTo(trapezoidRef.getLowerPoint(), _Construct.segmentAt(trapezoidRef.getLeftSegmentIndex()).getEndPoint())) {
                    v0 = _Construct.segmentAt(trapezoidRef.getRightSegmentIndex()).getNextSegmentIndex();
                    v1 = _Construct.segmentAt(trapezoidRef.getLeftSegmentIndex()).getNextSegmentIndex();
                    if (dir == TR_FROM_UP) {
                        mnew = makeNewMonotonePolygon(mcur, v1, v0);
                        visitLater(mcur, trapezoidRef.getUpperLeftTrapezoidIndex(), trnum, TR_FROM_DN);
                        visitLater(mcur, trapezoidRef.getUpperRightTrapezoidIndex(), trnum, TR_FROM_DN);
                        visitLater(mnew, trapezoidRef.getLowerRightTrapezoidIndex(), trnum, TR_FROM_UP);
                        visitLater(mnew, trapezoidRef.getLowerLeftTrapezoidIndex(), trnum, TR_FROM_UP);
                    }
                    else {
                        mnew = makeNewMonotonePolygon(mcur, v0, v1);
                        visitLater(mcur, trapezoidRef.getLowerRightTrapezoidIndex(), trnum, TR_FROM_UP);
                        visitLater(mcur, trapezoidRef.getLowerLeftTrapezoidIndex(), trnum, TR_FROM_UP);
                        visitLater(mnew, trapezoidRef.getUpperLeftTrapezoidIndex(), trnum, TR_FROM_DN);
                        visitLater(mnew, trapezoidRef.getUpperRightTrapezoidIndex(), trnum, TR_FROM_DN);
                    }
                }
                else {
                    visitLater(mcur, trapezoidRef.getUpperLeftTrapezoidIndex(), trnum, TR_FROM_DN);
                    visitLater(mcur, trapezoidRef.getLowerLeftTrapezoidIndex(), trnum, TR_FROM_UP);
                    visitLater(mcur, trapezoidRef.getUpperRightTrapezoidIndex(), trnum, TR_FROM_DN);
                    visitLater(mcur, trapezoidRef.getLowerRightTrapezoidIndex(), trnum, TR_FROM_UP);
                }
            }
        }
    }

    public static int triangulateMonotonePolygons(int numberOfVertices, int numberOfMonotonePolygons, List<int[]> op) {
        int i;
        Vector2Dd yMaxPoint;
        Vector2Dd yMinPoint;
        int p;
        int vfirst;
        int posmax;
        int v;
        int vcount;
        boolean processed;

        for (i = 0; i < numberOfMonotonePolygons; i++) {
            vcount = 1;
            processed = false;
            vfirst = monotoneChainNodes[monotonePolygonEntryNode[i]].getVertexIndex();
            yMaxPoint = new Vector2Dd(vertexChains[vfirst].getPoint());
            yMinPoint = new Vector2Dd(vertexChains[vfirst].getPoint());
            posmax = monotonePolygonEntryNode[i];
            monotoneChainNodes[monotonePolygonEntryNode[i]].setMarked(true);
            p = monotoneChainNodes[monotonePolygonEntryNode[i]].getNextNodeIndex();
            while ((v = monotoneChainNodes[p].getVertexIndex()) != vfirst) {
                if (monotoneChainNodes[p].isMarked()) {
                    processed = true;
                    break;
                }
                else {
                    monotoneChainNodes[p].setMarked(true);
                }

                if (_Construct.greaterThan(vertexChains[v].getPoint(), yMaxPoint)) {
                    yMaxPoint = new Vector2Dd(vertexChains[v].getPoint());
                    posmax = p;
                }
                if (_Construct.lessThan(vertexChains[v].getPoint(), yMinPoint)) {
                    yMinPoint = new Vector2Dd(vertexChains[v].getPoint());
                }
                p = monotoneChainNodes[p].getNextNodeIndex();
                vcount++;
            }

            if (processed) continue;

            if (vcount == 3) {
                addTriangle(numberOfVertices, monotoneChainNodes[p].getVertexIndex(),
                    monotoneChainNodes[monotoneChainNodes[p].getNextNodeIndex()].getVertexIndex(),
                    monotoneChainNodes[monotoneChainNodes[p].getPreviousNodeIndex()].getVertexIndex(), op);
            }
            else {
                v = monotoneChainNodes[monotoneChainNodes[posmax].getNextNodeIndex()].getVertexIndex();
                if (_Construct.equalTo(vertexChains[v].getPoint(), yMinPoint)) {
                    triangulateSinglePolygon(numberOfVertices, posmax, TRI_LHS, op);
                }
                else {
                    triangulateSinglePolygon(numberOfVertices, posmax, TRI_RHS, op);
                }
            }
        }

        return op.size();
    }

    private static void addTriangle(int numberOfVertices, int v0, int v1, int v2, List<int[]> op) {
        if (op.size() >= 2 * numberOfVertices) {
            throw new VSDKFatalException(_Construct.INVALID_CONTOURS);
        }
        op.add(new int[] { v0, v1, v2 });
    }

    /**
    Third stage: one of the two monotone chains of the polygon is a single edge, so
    the convex corners of the other one are cut.
    */
    private static int triangulateSinglePolygon(int nvert, int posmax, int side, List<int[]> op) {
        int v;
        int[] rc = reflexChain;
        int ri = 0;
        int endv;
        int tmp;
        int chainNodeIndicesByAdjacency;

        if (side == TRI_RHS) {
            rc[0] = monotoneChainNodes[posmax].getVertexIndex();
            tmp = monotoneChainNodes[posmax].getNextNodeIndex();
            rc[1] = monotoneChainNodes[tmp].getVertexIndex();
            ri = 1;

            chainNodeIndicesByAdjacency = monotoneChainNodes[tmp].getNextNodeIndex();
            v = monotoneChainNodes[chainNodeIndicesByAdjacency].getVertexIndex();

            endv = monotoneChainNodes[monotoneChainNodes[posmax].getPreviousNodeIndex()].getVertexIndex();
            if (endv == 0) endv = nvert;
        }
        else {
            tmp = monotoneChainNodes[posmax].getNextNodeIndex();
            rc[0] = monotoneChainNodes[tmp].getVertexIndex();
            tmp = monotoneChainNodes[tmp].getNextNodeIndex();
            rc[1] = monotoneChainNodes[tmp].getVertexIndex();
            ri = 1;

            chainNodeIndicesByAdjacency = monotoneChainNodes[tmp].getNextNodeIndex();
            v = monotoneChainNodes[chainNodeIndicesByAdjacency].getVertexIndex();

            endv = monotoneChainNodes[posmax].getVertexIndex();
        }

        while ((v != endv) || (ri > 1)) {
            if (ri >= nvert) {
                throw new VSDKFatalException(_Construct.INVALID_CONTOURS);
            }
            if (ri > 0) {
                if (_PlanarPredicates.orientation(
                    vertexChains[v].getPoint(), vertexChains[rc[ri - 1]].getPoint(), vertexChains[rc[ri]].getPoint()) > 0) {
                    addTriangle(nvert, rc[ri - 1], rc[ri], v, op);
                    ri--;
                }
                else {
                    ri++;
                    rc[ri] = v;
                    chainNodeIndicesByAdjacency = monotoneChainNodes[chainNodeIndicesByAdjacency].getNextNodeIndex();
                    v = monotoneChainNodes[chainNodeIndicesByAdjacency].getVertexIndex();
                }
            }
            else {
                rc[++ri] = v;
                chainNodeIndicesByAdjacency = monotoneChainNodes[chainNodeIndicesByAdjacency].getNextNodeIndex();
                v = monotoneChainNodes[chainNodeIndicesByAdjacency].getVertexIndex();
            }
        }

        if (ri < 1) {
            throw new VSDKFatalException(_Construct.INVALID_CONTOURS);
        }
        addTriangle(nvert, rc[ri - 1], rc[ri], v, op);

        return 0;
    }
}
