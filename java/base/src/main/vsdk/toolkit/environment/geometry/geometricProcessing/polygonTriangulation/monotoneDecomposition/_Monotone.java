package vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.monotoneDecomposition;

import java.util.ArrayList;
import java.util.Collections;
import java.util.List;

import vsdk.toolkit.common.VSDKFatalException;
import vsdk.toolkit.common.linealAlgebra.Vector2Dd;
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
        visitedTrapezoids = new int[_Construct.trapezoids.size()];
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
        for (int i = 1; i < vertex.adjacencySlotCount; i++) {
            if (isCloserEdge(vertex.point,
                    vertexChains[vertex.adjacentVertexIndices[i]].point,
                    vertexChains[vertex.adjacentVertexIndices[slot]].point, other)) {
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

        _VertexChain vp0 = vertexChains[v0];
        _VertexChain vp1 = vertexChains[v1];

        if (vp0.adjacencySlotCount >= vp0.adjacentVertexIndices.length ||
            vp1.adjacencySlotCount >= vp1.adjacentVertexIndices.length ||
            nextMonotonePolygonIndex + 1 >= monotonePolygonEntryNode.length ||
            nextChainNodeIndex + 2 >= monotoneChainNodes.length) {
            throw new VSDKFatalException(_Construct.INVALID_CONTOURS);
        }

        mnew = newMonotone();

        int ip = findSlot(vp0, vp1.point);
        int iq = findSlot(vp1, vp0.point);

        int p = vp0.chainNodeIndicesByAdjacency[ip];
        int q = vp1.chainNodeIndicesByAdjacency[iq];

        int i = newChainElement();
        int j = newChainElement();

        monotoneChainNodes[i].vertexIndex = v0;
        monotoneChainNodes[j].vertexIndex = v1;

        monotoneChainNodes[i].nextNodeIndex = monotoneChainNodes[p].nextNodeIndex;
        monotoneChainNodes[monotoneChainNodes[p].nextNodeIndex].previousNodeIndex = i;
        monotoneChainNodes[i].previousNodeIndex = j;
        monotoneChainNodes[j].nextNodeIndex = i;
        monotoneChainNodes[j].previousNodeIndex = monotoneChainNodes[q].previousNodeIndex;
        monotoneChainNodes[monotoneChainNodes[q].previousNodeIndex].nextNodeIndex = j;

        monotoneChainNodes[p].nextNodeIndex = q;
        monotoneChainNodes[q].previousNodeIndex = p;

        int nf0 = vp0.adjacencySlotCount;
        int nf1 = vp1.adjacencySlotCount;

        vp0.adjacentVertexIndices[ip] = v1;

        vp0.chainNodeIndicesByAdjacency[nf0] = i;
        vp0.adjacentVertexIndices[nf0] = monotoneChainNodes[monotoneChainNodes[i].nextNodeIndex].vertexIndex;
        vp1.chainNodeIndicesByAdjacency[nf1] = j;
        vp1.adjacentVertexIndices[nf1] = v0;

        vp0.adjacencySlotCount++;
        vp1.adjacencySlotCount++;

        monotonePolygonEntryNode[mcur] = p;
        monotonePolygonEntryNode[mnew] = i;
        return mnew;
    }

    public static int monotonateTrapezoids(int n) {
        prepareTables(n);

        int trapezoidStart = -1;
        for (int i = 0; i < _Construct.trapezoids.size(); i++) {
            _TriangulationTrapezoid t = _Construct.trapezoids.get(i);
            if (t != null && t.insidePolygon() != 0) {
                trapezoidStart = i;
                break;
            }
        }
        if (trapezoidStart < 0) return 0;

        for (int i = 1; i <= n; i++) {
            monotoneChainNodes[i].previousNodeIndex = _Construct.segmentAt(i).previousSegmentIndex;
            monotoneChainNodes[i].nextNodeIndex = _Construct.segmentAt(i).nextSegmentIndex;
            monotoneChainNodes[i].vertexIndex = i;
            vertexChains[i].point.set(_Construct.segmentAt(i).startPoint);
            vertexChains[i].adjacentVertexIndices[0] = _Construct.segmentAt(i).nextSegmentIndex;
            vertexChains[i].chainNodeIndicesByAdjacency[0] = i;
            vertexChains[i].adjacencySlotCount = 1;
        }

        nextChainNodeIndex = n;
        nextMonotonePolygonIndex = 0;
        monotonePolygonEntryNode[0] = 1;

        _TriangulationTrapezoid start = _Construct.trapezoidAt(trapezoidStart);
        if (start.upperLeftTrapezoidIndex > 0) {
            traversePolygon(trapezoidStart, start.upperLeftTrapezoidIndex, TR_FROM_UP);
        }
        else if (start.lowerLeftTrapezoidIndex > 0) {
            traversePolygon(trapezoidStart, start.lowerLeftTrapezoidIndex, TR_FROM_DN);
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
        _TriangulationTrapezoid trapezoid;
        int mnew;
        int v0;
        int v1;

        if (visitedTrapezoids[trnum] != 0) return;
        trapezoid = _Construct.trapezoidAt(trnum);
        visitedTrapezoids[trnum] = 1;

        if ((trapezoid.upperLeftTrapezoidIndex <= 0) && (trapezoid.upperRightTrapezoidIndex <= 0)) {
            if ((trapezoid.lowerLeftTrapezoidIndex > 0) && (trapezoid.lowerRightTrapezoidIndex > 0)) {
                v0 = _Construct.trapezoidAt(trapezoid.lowerRightTrapezoidIndex).leftSegmentIndex;
                v1 = trapezoid.leftSegmentIndex;
                if (from == trapezoid.lowerRightTrapezoidIndex) {
                    mnew = makeNewMonotonePolygon(mcur, v1, v0);
                    visitLater(mcur, trapezoid.lowerRightTrapezoidIndex, trnum, TR_FROM_UP);
                    visitLater(mnew, trapezoid.lowerLeftTrapezoidIndex, trnum, TR_FROM_UP);
                }
                else {
                    mnew = makeNewMonotonePolygon(mcur, v0, v1);
                    visitLater(mcur, trapezoid.lowerLeftTrapezoidIndex, trnum, TR_FROM_UP);
                    visitLater(mnew, trapezoid.lowerRightTrapezoidIndex, trnum, TR_FROM_UP);
                }
            }
            else {
                visitLater(mcur, trapezoid.upperLeftTrapezoidIndex, trnum, TR_FROM_DN);
                visitLater(mcur, trapezoid.upperRightTrapezoidIndex, trnum, TR_FROM_DN);
                visitLater(mcur, trapezoid.lowerLeftTrapezoidIndex, trnum, TR_FROM_UP);
                visitLater(mcur, trapezoid.lowerRightTrapezoidIndex, trnum, TR_FROM_UP);
            }
        }
        else if ((trapezoid.lowerLeftTrapezoidIndex <= 0) && (trapezoid.lowerRightTrapezoidIndex <= 0)) {
            if ((trapezoid.upperLeftTrapezoidIndex > 0) && (trapezoid.upperRightTrapezoidIndex > 0)) {
                v0 = trapezoid.rightSegmentIndex;
                v1 = _Construct.trapezoidAt(trapezoid.upperLeftTrapezoidIndex).rightSegmentIndex;
                if (from == trapezoid.upperRightTrapezoidIndex) {
                    mnew = makeNewMonotonePolygon(mcur, v1, v0);
                    visitLater(mcur, trapezoid.upperRightTrapezoidIndex, trnum, TR_FROM_DN);
                    visitLater(mnew, trapezoid.upperLeftTrapezoidIndex, trnum, TR_FROM_DN);
                }
                else {
                    mnew = makeNewMonotonePolygon(mcur, v0, v1);
                    visitLater(mcur, trapezoid.upperLeftTrapezoidIndex, trnum, TR_FROM_DN);
                    visitLater(mnew, trapezoid.upperRightTrapezoidIndex, trnum, TR_FROM_DN);
                }
            }
            else {
                visitLater(mcur, trapezoid.upperLeftTrapezoidIndex, trnum, TR_FROM_DN);
                visitLater(mcur, trapezoid.upperRightTrapezoidIndex, trnum, TR_FROM_DN);
                visitLater(mcur, trapezoid.lowerLeftTrapezoidIndex, trnum, TR_FROM_UP);
                visitLater(mcur, trapezoid.lowerRightTrapezoidIndex, trnum, TR_FROM_UP);
            }
        }
        else if ((trapezoid.upperLeftTrapezoidIndex > 0) && (trapezoid.upperRightTrapezoidIndex > 0)) {
            if ((trapezoid.lowerLeftTrapezoidIndex > 0) && (trapezoid.lowerRightTrapezoidIndex > 0)) {
                v0 = _Construct.trapezoidAt(trapezoid.lowerRightTrapezoidIndex).leftSegmentIndex;
                v1 = _Construct.trapezoidAt(trapezoid.upperLeftTrapezoidIndex).rightSegmentIndex;
                if (((dir == TR_FROM_DN) && (trapezoid.lowerRightTrapezoidIndex == from)) ||
                    ((dir == TR_FROM_UP) && (trapezoid.upperRightTrapezoidIndex == from))) {
                    mnew = makeNewMonotonePolygon(mcur, v1, v0);
                    visitLater(mcur, trapezoid.upperRightTrapezoidIndex, trnum, TR_FROM_DN);
                    visitLater(mcur, trapezoid.lowerRightTrapezoidIndex, trnum, TR_FROM_UP);
                    visitLater(mnew, trapezoid.upperLeftTrapezoidIndex, trnum, TR_FROM_DN);
                    visitLater(mnew, trapezoid.lowerLeftTrapezoidIndex, trnum, TR_FROM_UP);
                }
                else {
                    mnew = makeNewMonotonePolygon(mcur, v0, v1);
                    visitLater(mcur, trapezoid.upperLeftTrapezoidIndex, trnum, TR_FROM_DN);
                    visitLater(mcur, trapezoid.lowerLeftTrapezoidIndex, trnum, TR_FROM_UP);
                    visitLater(mnew, trapezoid.upperRightTrapezoidIndex, trnum, TR_FROM_DN);
                    visitLater(mnew, trapezoid.lowerRightTrapezoidIndex, trnum, TR_FROM_UP);
                }
            }
            else {
                if (_Construct.equalTo(trapezoid.lowerPoint, _Construct.segmentAt(trapezoid.leftSegmentIndex).endPoint)) {
                    v0 = _Construct.trapezoidAt(trapezoid.upperLeftTrapezoidIndex).rightSegmentIndex;
                    v1 = _Construct.segmentAt(trapezoid.leftSegmentIndex).nextSegmentIndex;
                    if ((dir == TR_FROM_UP) && (trapezoid.upperLeftTrapezoidIndex == from)) {
                        mnew = makeNewMonotonePolygon(mcur, v1, v0);
                        visitLater(mcur, trapezoid.upperLeftTrapezoidIndex, trnum, TR_FROM_DN);
                        visitLater(mnew, trapezoid.lowerLeftTrapezoidIndex, trnum, TR_FROM_UP);
                        visitLater(mnew, trapezoid.upperRightTrapezoidIndex, trnum, TR_FROM_DN);
                        visitLater(mnew, trapezoid.lowerRightTrapezoidIndex, trnum, TR_FROM_UP);
                    }
                    else {
                        mnew = makeNewMonotonePolygon(mcur, v0, v1);
                        visitLater(mcur, trapezoid.upperRightTrapezoidIndex, trnum, TR_FROM_DN);
                        visitLater(mcur, trapezoid.lowerLeftTrapezoidIndex, trnum, TR_FROM_UP);
                        visitLater(mcur, trapezoid.lowerRightTrapezoidIndex, trnum, TR_FROM_UP);
                        visitLater(mnew, trapezoid.upperLeftTrapezoidIndex, trnum, TR_FROM_DN);
                    }
                }
                else {
                    v0 = trapezoid.rightSegmentIndex;
                    v1 = _Construct.trapezoidAt(trapezoid.upperLeftTrapezoidIndex).rightSegmentIndex;
                    if ((dir == TR_FROM_UP) && (trapezoid.upperRightTrapezoidIndex == from)) {
                        mnew = makeNewMonotonePolygon(mcur, v1, v0);
                        visitLater(mcur, trapezoid.upperRightTrapezoidIndex, trnum, TR_FROM_DN);
                        visitLater(mnew, trapezoid.lowerRightTrapezoidIndex, trnum, TR_FROM_UP);
                        visitLater(mnew, trapezoid.lowerLeftTrapezoidIndex, trnum, TR_FROM_UP);
                        visitLater(mnew, trapezoid.upperLeftTrapezoidIndex, trnum, TR_FROM_DN);
                    }
                    else {
                        mnew = makeNewMonotonePolygon(mcur, v0, v1);
                        visitLater(mcur, trapezoid.upperLeftTrapezoidIndex, trnum, TR_FROM_DN);
                        visitLater(mcur, trapezoid.lowerLeftTrapezoidIndex, trnum, TR_FROM_UP);
                        visitLater(mcur, trapezoid.lowerRightTrapezoidIndex, trnum, TR_FROM_UP);
                        visitLater(mnew, trapezoid.upperRightTrapezoidIndex, trnum, TR_FROM_DN);
                    }
                }
            }
        }
        else if ((trapezoid.upperLeftTrapezoidIndex > 0) || (trapezoid.upperRightTrapezoidIndex > 0)) {
            if ((trapezoid.lowerLeftTrapezoidIndex > 0) && (trapezoid.lowerRightTrapezoidIndex > 0)) {
                if (_Construct.equalTo(trapezoid.upperPoint, _Construct.segmentAt(trapezoid.leftSegmentIndex).startPoint)) {
                    v0 = _Construct.trapezoidAt(trapezoid.lowerRightTrapezoidIndex).leftSegmentIndex;
                    v1 = trapezoid.leftSegmentIndex;
                    if (!((dir == TR_FROM_DN) && (trapezoid.lowerLeftTrapezoidIndex == from))) {
                        mnew = makeNewMonotonePolygon(mcur, v1, v0);
                        visitLater(mcur, trapezoid.upperRightTrapezoidIndex, trnum, TR_FROM_DN);
                        visitLater(mcur, trapezoid.lowerRightTrapezoidIndex, trnum, TR_FROM_UP);
                        visitLater(mcur, trapezoid.upperLeftTrapezoidIndex, trnum, TR_FROM_DN);
                        visitLater(mnew, trapezoid.lowerLeftTrapezoidIndex, trnum, TR_FROM_UP);
                    }
                    else {
                        mnew = makeNewMonotonePolygon(mcur, v0, v1);
                        visitLater(mcur, trapezoid.lowerLeftTrapezoidIndex, trnum, TR_FROM_UP);
                        visitLater(mnew, trapezoid.upperLeftTrapezoidIndex, trnum, TR_FROM_DN);
                        visitLater(mnew, trapezoid.upperRightTrapezoidIndex, trnum, TR_FROM_DN);
                        visitLater(mnew, trapezoid.lowerRightTrapezoidIndex, trnum, TR_FROM_UP);
                    }
                }
                else {
                    v0 = _Construct.trapezoidAt(trapezoid.lowerRightTrapezoidIndex).leftSegmentIndex;
                    v1 = _Construct.segmentAt(trapezoid.rightSegmentIndex).nextSegmentIndex;
                    if ((dir == TR_FROM_DN) && (trapezoid.lowerRightTrapezoidIndex == from)) {
                        mnew = makeNewMonotonePolygon(mcur, v1, v0);
                        visitLater(mcur, trapezoid.lowerRightTrapezoidIndex, trnum, TR_FROM_UP);
                        visitLater(mnew, trapezoid.upperRightTrapezoidIndex, trnum, TR_FROM_DN);
                        visitLater(mnew, trapezoid.upperLeftTrapezoidIndex, trnum, TR_FROM_DN);
                        visitLater(mnew, trapezoid.lowerLeftTrapezoidIndex, trnum, TR_FROM_UP);
                    }
                    else {
                        mnew = makeNewMonotonePolygon(mcur, v0, v1);
                        visitLater(mcur, trapezoid.upperLeftTrapezoidIndex, trnum, TR_FROM_DN);
                        visitLater(mcur, trapezoid.lowerLeftTrapezoidIndex, trnum, TR_FROM_UP);
                        visitLater(mcur, trapezoid.upperRightTrapezoidIndex, trnum, TR_FROM_DN);
                        visitLater(mnew, trapezoid.lowerRightTrapezoidIndex, trnum, TR_FROM_UP);
                    }
                }
            }
            else {
                if (trapezoid.leftSegmentIndex <= 0 || trapezoid.rightSegmentIndex <= 0) {
                    visitLater(mcur, trapezoid.upperLeftTrapezoidIndex, trnum, TR_FROM_DN);
                    visitLater(mcur, trapezoid.upperRightTrapezoidIndex, trnum, TR_FROM_DN);
                    visitLater(mcur, trapezoid.lowerLeftTrapezoidIndex, trnum, TR_FROM_UP);
                    visitLater(mcur, trapezoid.lowerRightTrapezoidIndex, trnum, TR_FROM_UP);
                    return;
                }
                if (_Construct.equalTo(trapezoid.upperPoint, _Construct.segmentAt(trapezoid.leftSegmentIndex).startPoint) &&
                    _Construct.equalTo(trapezoid.lowerPoint, _Construct.segmentAt(trapezoid.rightSegmentIndex).startPoint)) {
                    v0 = trapezoid.rightSegmentIndex;
                    v1 = trapezoid.leftSegmentIndex;
                    if (dir == TR_FROM_UP) {
                        mnew = makeNewMonotonePolygon(mcur, v1, v0);
                        visitLater(mcur, trapezoid.upperLeftTrapezoidIndex, trnum, TR_FROM_DN);
                        visitLater(mcur, trapezoid.upperRightTrapezoidIndex, trnum, TR_FROM_DN);
                        visitLater(mnew, trapezoid.lowerRightTrapezoidIndex, trnum, TR_FROM_UP);
                        visitLater(mnew, trapezoid.lowerLeftTrapezoidIndex, trnum, TR_FROM_UP);
                    }
                    else {
                        mnew = makeNewMonotonePolygon(mcur, v0, v1);
                        visitLater(mcur, trapezoid.lowerRightTrapezoidIndex, trnum, TR_FROM_UP);
                        visitLater(mcur, trapezoid.lowerLeftTrapezoidIndex, trnum, TR_FROM_UP);
                        visitLater(mnew, trapezoid.upperLeftTrapezoidIndex, trnum, TR_FROM_DN);
                        visitLater(mnew, trapezoid.upperRightTrapezoidIndex, trnum, TR_FROM_DN);
                    }
                }
                else if (_Construct.equalTo(trapezoid.upperPoint, _Construct.segmentAt(trapezoid.rightSegmentIndex).endPoint) &&
                         _Construct.equalTo(trapezoid.lowerPoint, _Construct.segmentAt(trapezoid.leftSegmentIndex).endPoint)) {
                    v0 = _Construct.segmentAt(trapezoid.rightSegmentIndex).nextSegmentIndex;
                    v1 = _Construct.segmentAt(trapezoid.leftSegmentIndex).nextSegmentIndex;
                    if (dir == TR_FROM_UP) {
                        mnew = makeNewMonotonePolygon(mcur, v1, v0);
                        visitLater(mcur, trapezoid.upperLeftTrapezoidIndex, trnum, TR_FROM_DN);
                        visitLater(mcur, trapezoid.upperRightTrapezoidIndex, trnum, TR_FROM_DN);
                        visitLater(mnew, trapezoid.lowerRightTrapezoidIndex, trnum, TR_FROM_UP);
                        visitLater(mnew, trapezoid.lowerLeftTrapezoidIndex, trnum, TR_FROM_UP);
                    }
                    else {
                        mnew = makeNewMonotonePolygon(mcur, v0, v1);
                        visitLater(mcur, trapezoid.lowerRightTrapezoidIndex, trnum, TR_FROM_UP);
                        visitLater(mcur, trapezoid.lowerLeftTrapezoidIndex, trnum, TR_FROM_UP);
                        visitLater(mnew, trapezoid.upperLeftTrapezoidIndex, trnum, TR_FROM_DN);
                        visitLater(mnew, trapezoid.upperRightTrapezoidIndex, trnum, TR_FROM_DN);
                    }
                }
                else {
                    visitLater(mcur, trapezoid.upperLeftTrapezoidIndex, trnum, TR_FROM_DN);
                    visitLater(mcur, trapezoid.lowerLeftTrapezoidIndex, trnum, TR_FROM_UP);
                    visitLater(mcur, trapezoid.upperRightTrapezoidIndex, trnum, TR_FROM_DN);
                    visitLater(mcur, trapezoid.lowerRightTrapezoidIndex, trnum, TR_FROM_UP);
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
            vfirst = monotoneChainNodes[monotonePolygonEntryNode[i]].vertexIndex;
            yMaxPoint = new Vector2Dd(vertexChains[vfirst].point);
            yMinPoint = new Vector2Dd(vertexChains[vfirst].point);
            posmax = monotonePolygonEntryNode[i];
            monotoneChainNodes[monotonePolygonEntryNode[i]].isMarked = true;
            p = monotoneChainNodes[monotonePolygonEntryNode[i]].nextNodeIndex;
            while ((v = monotoneChainNodes[p].vertexIndex) != vfirst) {
                if (monotoneChainNodes[p].isMarked) {
                    processed = true;
                    break;
                }
                else {
                    monotoneChainNodes[p].isMarked = true;
                }

                if (_Construct.greaterThan(vertexChains[v].point, yMaxPoint)) {
                    yMaxPoint = new Vector2Dd(vertexChains[v].point);
                    posmax = p;
                }
                if (_Construct.lessThan(vertexChains[v].point, yMinPoint)) {
                    yMinPoint = new Vector2Dd(vertexChains[v].point);
                }
                p = monotoneChainNodes[p].nextNodeIndex;
                vcount++;
            }

            if (processed) continue;

            if (vcount == 3) {
                addTriangle(numberOfVertices, monotoneChainNodes[p].vertexIndex,
                    monotoneChainNodes[monotoneChainNodes[p].nextNodeIndex].vertexIndex,
                    monotoneChainNodes[monotoneChainNodes[p].previousNodeIndex].vertexIndex, op);
            }
            else {
                v = monotoneChainNodes[monotoneChainNodes[posmax].nextNodeIndex].vertexIndex;
                if (_Construct.equalTo(vertexChains[v].point, yMinPoint)) {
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
            rc[0] = monotoneChainNodes[posmax].vertexIndex;
            tmp = monotoneChainNodes[posmax].nextNodeIndex;
            rc[1] = monotoneChainNodes[tmp].vertexIndex;
            ri = 1;

            chainNodeIndicesByAdjacency = monotoneChainNodes[tmp].nextNodeIndex;
            v = monotoneChainNodes[chainNodeIndicesByAdjacency].vertexIndex;

            endv = monotoneChainNodes[monotoneChainNodes[posmax].previousNodeIndex].vertexIndex;
            if (endv == 0) endv = nvert;
        }
        else {
            tmp = monotoneChainNodes[posmax].nextNodeIndex;
            rc[0] = monotoneChainNodes[tmp].vertexIndex;
            tmp = monotoneChainNodes[tmp].nextNodeIndex;
            rc[1] = monotoneChainNodes[tmp].vertexIndex;
            ri = 1;

            chainNodeIndicesByAdjacency = monotoneChainNodes[tmp].nextNodeIndex;
            v = monotoneChainNodes[chainNodeIndicesByAdjacency].vertexIndex;

            endv = monotoneChainNodes[posmax].vertexIndex;
        }

        while ((v != endv) || (ri > 1)) {
            if (ri >= nvert) {
                throw new VSDKFatalException(_Construct.INVALID_CONTOURS);
            }
            if (ri > 0) {
                if (_PlanarPredicates.orientation(
                    vertexChains[v].point, vertexChains[rc[ri - 1]].point, vertexChains[rc[ri]].point) > 0) {
                    addTriangle(nvert, rc[ri - 1], rc[ri], v, op);
                    ri--;
                }
                else {
                    ri++;
                    rc[ri] = v;
                    chainNodeIndicesByAdjacency = monotoneChainNodes[chainNodeIndicesByAdjacency].nextNodeIndex;
                    v = monotoneChainNodes[chainNodeIndicesByAdjacency].vertexIndex;
                }
            }
            else {
                rc[++ri] = v;
                chainNodeIndicesByAdjacency = monotoneChainNodes[chainNodeIndicesByAdjacency].nextNodeIndex;
                v = monotoneChainNodes[chainNodeIndicesByAdjacency].vertexIndex;
            }
        }

        if (ri < 1) {
            throw new VSDKFatalException(_Construct.INVALID_CONTOURS);
        }
        addTriangle(nvert, rc[ri - 1], rc[ri], v, op);

        return 0;
    }
}
