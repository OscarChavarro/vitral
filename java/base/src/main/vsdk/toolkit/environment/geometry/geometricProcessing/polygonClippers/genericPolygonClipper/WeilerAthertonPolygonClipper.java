//= References:                                                             =
//= [WEIL1977] Kevin Weiler and Peter Atherton. "HIDDEN SURFACE REMOVAL     =
//= USING POLYGON AREA SORTING",                                            =
//= Program of Computer Graphics, Cornell University. Ithaca, New York, 1977=
package vsdk.toolkit.environment.geometry.geometricProcessing.polygonClippers.genericPolygonClipper;

import java.util.ArrayList;
import java.util.HashMap;
import vsdk.toolkit.environment.geometry.element.Vertex2D;
import vsdk.toolkit.environment.geometry.surface.polygon.Polygon2D;
import vsdk.toolkit.environment.geometry.surface.polygon._Polygon2DContour;

/**
Boolean operations between two polygons in the plane, in the way of Weiler
and Atherton: the contours of both operands get the points where they cross
or touch as shared nodes, and the contours of the result are walked over the
parts of the edges of both operands, going from one to the other at the
shared nodes.

An operand is any set of contours, and a point is inside it when it is
inside an odd number of its contours: the orientation of the contours does
not matter, and they can touch, cross or overlap each other or themselves.
In the result the interior is at the left of each contour (outer contours
counterclockwise, holes clockwise), and the contours do not cross.

The operation has three steps, none of them with a limit other than the
memory:

1. Arrangement. The vertices at less than the contact distance (a fraction
   of the diagonal of the combined bounding box of the operands) are one
   node, at the first of them (a vertex of the subject, if any). A node at
   less than the contact distance of an edge is inserted in it, and two
   edges that cross get a new node in both. A vertex of the clip inserted in
   one edge of the subject moves to that edge, so that the subject keeps its
   shape where the clip touches it. This is repeated until nothing changes:
   each input edge receives each node at most once, and each pair of input
   edges at most one crossing node, so it ends.
2. Classification. The parts of the edges between nodes are grouped by
   their ends (parts over the same two nodes are one group). For each group
   and each operand, the inside of the operand at each side of the group is
   found by a ray from the middle of the group, which does not cross the
   parts of the group: they change the inside an odd or an even number of
   times.
3. Walk. A group with the result at only one side is a part of the result,
   oriented with the result at its left. The parts are walked into
   contours: from each node the walk takes the part which turns most to the
   left, which keeps the contours separated at the nodes where they touch.
   Each part is walked once, so the walk ends.

`isLastClipAbandoned` tells if a walk found a part without continuation,
which only an inconsistent classification (a rounding error in a nearly
degenerate arrangement) can give.
*/
public class WeilerAthertonPolygonClipper {

    // Flag of the nodes of `getClipPolyWA` and `getSubjectPolyWA` that are
    // not vertices of their operand (the flags 0x01 and 0x02 are free)
    private static final byte INSERTED_CUT = 0x04;
    // Operands, also used as bits of the inside of both
    private static final int SUBJECT = 0;
    private static final int CLIP = 1;
    // Operations
    private static final int INTERSECTION = 0;
    private static final int DIFFERENCE = 1;
    private static final int UNION = 2;
    // Default and least values of `contactFraction`
    private static final double CONTACT_FRACTION = 0.0001;
    private static final double MINIMUM_CONTACT_FRACTION = 1.0e-9;
    private static final long PAIR_BASE = 4294967296L;

    private double scale;
    private final double contactFraction;
    private double contactDistance;
    // Lower corner of the operands, origin of the cells of the nodes
    private double originX;
    private double originY;
    // Nodes in square cells as large as the contact distance
    private final HashMap<Long, ArrayList<Integer>> nodeCells;
    /// OWN: part of this object; released with it, or in
    /// `WeilerAthertonPolygonClipper.buildPolygonsWA`.
    private _Polygon2DWA clipPolyWA;
    /// OWN: part of this object; released with it, or in
    /// `WeilerAthertonPolygonClipper.buildPolygonsWA`.
    private _Polygon2DWA subjectPolyWA;
    private boolean lastClipAbandoned;

    // Nodes: coordinates, color, the operands (bits) with a vertex there, and
    // the times each one was inserted in an edge
    private final ArrayList<Double> nodeX;
    private final ArrayList<Double> nodeY;
    private final ArrayList<Double> nodeR;
    private final ArrayList<Double> nodeG;
    private final ArrayList<Double> nodeB;
    private final ArrayList<Integer> nodeVertexOf;
    private final ArrayList<Integer> nodeInsertions;

    // Contours of both operands as nodes; for each part of an edge, the
    // input edge it comes from
    private final ArrayList<ArrayList<Integer>> loopNodes;
    private final ArrayList<ArrayList<Integer>> loopInputEdges;
    private final ArrayList<Integer> loopOperand;
    private int inputEdgeCount;

    // Keys (input edge, node) inserted, and (input edge, input edge) cut
    private final HashMap<Long, Integer> insertedNodes;
    private final HashMap<Long, Integer> crossedEdges;

    // Insertions of one pass of the arrangement
    private final ArrayList<Integer> insertionLoop;
    private final ArrayList<Integer> insertionPosition;
    private final ArrayList<Integer> insertionNode;
    private final ArrayList<Double> insertionParameter;

    // Groups of parts of edges, from their lower node to the higher one, and
    // the inside of both operands (bits) at their left and at their right
    private final ArrayList<Integer> groupFrom;
    private final ArrayList<Integer> groupTo;
    private final ArrayList<Integer> groupLeft;
    private final ArrayList<Integer> groupRight;
    // Input edge of the first part of each group
    private final ArrayList<Integer> groupInputEdge;

    public WeilerAthertonPolygonClipper()
    {
        this(CONTACT_FRACTION);
    }

    /**
    @param contactFraction the tolerance of the operations: the contact distance,
    as a fraction of the diagonal of the combined bounding box of the operands.
    It is at least 1e-9 and less than 1
    */
    public WeilerAthertonPolygonClipper(double contactFraction)
    {
        // Also false for a NaN
        if ( !(contactFraction >= MINIMUM_CONTACT_FRACTION && contactFraction < 1) ) {
            throw new IllegalArgumentException("The contact fraction has to be at least 1e-9 and less than 1");
        }
        this.contactFraction = contactFraction;
        scale = 0;
        contactDistance = 0;
        originX = 0;
        originY = 0;
        nodeCells = new HashMap<Long, ArrayList<Integer>>();
        clipPolyWA = null;
        subjectPolyWA = null;
        lastClipAbandoned = false;
        nodeX = new ArrayList<Double>();
        nodeY = new ArrayList<Double>();
        nodeR = new ArrayList<Double>();
        nodeG = new ArrayList<Double>();
        nodeB = new ArrayList<Double>();
        nodeVertexOf = new ArrayList<Integer>();
        nodeInsertions = new ArrayList<Integer>();
        loopNodes = new ArrayList<ArrayList<Integer>>();
        loopInputEdges = new ArrayList<ArrayList<Integer>>();
        loopOperand = new ArrayList<Integer>();
        inputEdgeCount = 0;
        insertedNodes = new HashMap<Long, Integer>();
        crossedEdges = new HashMap<Long, Integer>();
        insertionLoop = new ArrayList<Integer>();
        insertionPosition = new ArrayList<Integer>();
        insertionNode = new ArrayList<Integer>();
        insertionParameter = new ArrayList<Double>();
        groupFrom = new ArrayList<Integer>();
        groupTo = new ArrayList<Integer>();
        groupLeft = new ArrayList<Integer>();
        groupRight = new ArrayList<Integer>();
        groupInputEdge = new ArrayList<Integer>();
    }

    /**
    @param polygonARef first operand
    @param polygonBRef second operand
    @param unionPolyOutRef receives the points inside `polygonARef` or `polygonBRef`;
    its contours have the vertices of the operands and the nodes where they
    go from an edge to another one
    */
    /// BORROW: `polygonARef`, `polygonBRef`, `unionPolyOutRef`: valid during the call.
    public void unionPolygons(Polygon2D polygonARef, Polygon2D polygonBRef,
        Polygon2D unionPolyOutRef)
    {
        if ( polygonARef == null || polygonBRef == null || unionPolyOutRef == null ) {
            return;
        }
        buildArrangement(polygonBRef, polygonARef);
        walkContours(UNION, unionPolyOutRef, true);
    }

    /**
    @param clipPolyRef clip operand
    @param subjectPolyRef subject operand
    @param innerPolyOutRef receives the points inside both polygons
    @param outerPolyOutRef receives the points of `subjectPolyRef` outside
    `clipPolyRef`
    */
    /// BORROW: `clipPolyRef`, `subjectPolyRef`, `innerPolyOutRef`, `outerPolyOutRef`: valid during
    /// the call.
    public void clipPolygons(Polygon2D clipPolyRef, Polygon2D subjectPolyRef,
        Polygon2D innerPolyOutRef, Polygon2D outerPolyOutRef)
    {
        if ( innerPolyOutRef == null || outerPolyOutRef == null ||
             clipPolyRef == null || subjectPolyRef == null ) {
            return;
        }
        buildArrangement(clipPolyRef, subjectPolyRef);
        walkContours(INTERSECTION, innerPolyOutRef, false);
        walkContours(DIFFERENCE, outerPolyOutRef, false);
    }

    /**
    @return true if a walk of the last operation found a part of the result
    without continuation, so its output is not complete
    */
    public boolean isLastClipAbandoned()
    {
        return lastClipAbandoned;
    }

    /**
    @return the contours of the clip polygon of the last operation, with the
    nodes of the arrangement: the ones shared with the other operand have
    their `pairNode`, and the inserted ones the flag 0x04
    */
    /// BORROW (return): attribute `clipPolyWA`.
    public _Polygon2DWA getClipPolyWA()
    {
        return clipPolyWA;
    }

    /**
    @return the contours of the subject polygon of the last operation, as
    the ones of `getClipPolyWA`
    */
    /// BORROW (return): attribute `subjectPolyWA`.
    public _Polygon2DWA getSubjectPolyWA()
    {
        return subjectPolyWA;
    }

    /**
    Sets the scale (the diagonal of the combined bounding box of the operands)
    and the origin of the cells of the nodes (its lower corner).
    */
    private void computeBounds(Polygon2D a, Polygon2D b)
    {
        boolean found = false;
        double minX = 0, minY = 0, maxX = 0, maxY = 0;
        /// BORROW: the two polygons of the caller; valid during the call.
        Polygon2D polygonsRef[] = {a, b};
        for ( int p = 0; p < 2; ++p ) {
            for ( int i = 0; i < polygonsRef[p].getLoops().size(); ++i ) {
                /// BORROW: element of a list; valid in this method.
                _Polygon2DContour loopRef = polygonsRef[p].getLoops().get(i);
                for ( int j = 0; j < loopRef.getVertices().size(); ++j ) {
                    Vertex2D v = loopRef.getVertices().get(j);
                    if ( !found ) {
                        minX = maxX = v.getX();
                        minY = maxY = v.getY();
                        found = true;
                    }
                    else {
                        if ( v.getX() < minX ) minX = v.getX();
                        if ( v.getX() > maxX ) maxX = v.getX();
                        if ( v.getY() < minY ) minY = v.getY();
                        if ( v.getY() > maxY ) maxY = v.getY();
                    }
                }
            }
        }
        scale = Math.sqrt((maxX - minX)*(maxX - minX) + (maxY - minY)*(maxY - minY));
        originX = minX;
        originY = minY;
    }

    private static long pairKey(long a, long b)
    {
        return a * PAIR_BASE + b;
    }

    /** @param inside bits of the inside of the subject and of the clip */
    private static boolean isInResult(int operation, int inside)
    {
        boolean subject = (inside & (1 << SUBJECT)) != 0;
        boolean clip = (inside & (1 << CLIP)) != 0;
        switch ( operation ) {
          case INTERSECTION:
            return subject && clip;
          case DIFFERENCE:
            return subject && !clip;
          default:
            return subject || clip;
        }
    }

    /// BORROW: `polygonRef`: valid during the call.
    private static void resetOutputPolygon(Polygon2D polygonRef)
    {
        polygonRef.getLoops().clear();
        polygonRef.nextLoop();
    }

    //= Arrangement ===========================================================

    /// BORROW: `clipPolyRef`, `subjectPolyRef`: valid during the call.
    private void buildArrangement(Polygon2D clipPolyRef, Polygon2D subjectPolyRef)
    {
        lastClipAbandoned = false;
        nodeX.clear();
        nodeY.clear();
        nodeR.clear();
        nodeG.clear();
        nodeB.clear();
        nodeVertexOf.clear();
        nodeInsertions.clear();
        loopNodes.clear();
        loopInputEdges.clear();
        loopOperand.clear();
        inputEdgeCount = 0;
        insertedNodes.clear();
        crossedEdges.clear();

        nodeCells.clear();
        computeBounds(clipPolyRef, subjectPolyRef);
        contactDistance = contactFraction * scale;
        addOperand(subjectPolyRef, SUBJECT);
        addOperand(clipPolyRef, CLIP);
        while ( splitEdges() ) {
        }
        classifyGroups();
        buildPolygonsWA();
    }

    /**
    Adds the contours of an operand, with their vertices merged in the nodes at
    less than the contact distance. A contour that collapses to less than three
    nodes is not added; any other one without area gives parts over the same
    nodes an even number of times, which are not in the result.
    */
    /// BORROW: `polygonRef`: valid during the call.
    private void addOperand(Polygon2D polygonRef, int operand)
    {
        for ( int i = 0; i < polygonRef.getLoops().size(); i++ ) {
            /// BORROW: element of a list; valid in this method.
            _Polygon2DContour contourRef = polygonRef.getLoops().get(i);
            ArrayList<Integer> nodes = new ArrayList<Integer>();
            for ( int j = 0; j < contourRef.getVertices().size(); j++ ) {
                Vertex2D v = contourRef.getVertices().get(j);
                int node = nodeAt(v.getX(), v.getY(), -1);
                if ( node < 0 ) {
                    node = addNode(v.getX(), v.getY(), v.getColor().r(), v.getColor().g(), v.getColor().b(), 0);
                }
                nodeVertexOf.set(node, nodeVertexOf.get(node) | (1 << operand));
                if ( nodes.size() == 0 || nodes.get(nodes.size() - 1) != node ) {
                    nodes.add(node);
                }
            }
            removeRepeatedNodes(nodes);
            if ( nodes.size() < 3 ) {
                continue;
            }
            ArrayList<Integer> inputEdges = new ArrayList<Integer>();
            for ( int j = 0; j < nodes.size(); j++ ) {
                // The ends of an input edge are in it already: a part of the edge
                // that ends near one of them does not take it again
                insertedNodes.put(pairKey(inputEdgeCount, nodes.get(j)), 1);
                insertedNodes.put(pairKey(inputEdgeCount, nodes.get((j + 1) % nodes.size())), 1);
                inputEdges.add(inputEdgeCount++);
            }
            loopNodes.add(nodes);
            loopInputEdges.add(inputEdges);
            loopOperand.add(operand);
        }
    }

    /**
    @return the first node at less than the contact distance, or -1. The nodes
    are kept in square cells as large as the contact distance, so the nodes to
    test are in the cell of the point and in the eight around it.
    @param excluded a node that is not returned, or -1
    */
    private int nodeAt(double x, double y, int excluded)
    {
        if ( contactDistance <= 0 ) {
            return -1;
        }
        double limit = contactDistance*contactDistance;
        long column = cellCoordinate(x - originX);
        long row = cellCoordinate(y - originY);
        int found = -1;
        for ( long i = column - 1; i <= column + 1; i++ ) {
            for ( long j = row - 1; j <= row + 1; j++ ) {
                /// BORROW: element of `nodeCells`; valid in this method.
                ArrayList<Integer> cellRef = nodeCells.get(i*PAIR_BASE + j);
                if ( cellRef == null ) continue;
                for ( int k = 0; k < cellRef.size(); k++ ) {
                    int node = cellRef.get(k);
                    double dx = nodeX.get(node) - x;
                    double dy = nodeY.get(node) - y;
                    if ( node != excluded && dx*dx + dy*dy < limit && (found < 0 || node < found) ) {
                        found = node;
                    }
                }
            }
        }
        return found;
    }

    /** @return the cell of a coordinate relative to the origin, from 1 */
    private long cellCoordinate(double offset)
    {
        return (long)Math.floor(offset/contactDistance) + 2;
    }

    private long cellKey(int node)
    {
        return cellCoordinate(nodeX.get(node) - originX)*PAIR_BASE + cellCoordinate(nodeY.get(node) - originY);
    }

    private void addToCell(int node)
    {
        if ( contactDistance <= 0 ) {
            return;
        }
        long key = cellKey(node);
        /// BORROW: element of `nodeCells`; valid in this method.
        ArrayList<Integer> cellRef = nodeCells.get(key);
        if ( cellRef != null ) {
            cellRef.add(node);
        }
        else {
            ArrayList<Integer> nodes = new ArrayList<Integer>();
            nodes.add(node);
            nodeCells.put(key, nodes);
        }
    }

    private void removeFromCell(int node)
    {
        if ( contactDistance <= 0 ) {
            return;
        }
        /// BORROW: element of `nodeCells`; valid in this method.
        ArrayList<Integer> cellRef = nodeCells.get(cellKey(node));
        cellRef.remove(cellRef.indexOf(node));
    }

    private int addNode(double x, double y, double r, double g, double b, int vertexOf)
    {
        nodeX.add(x);
        nodeY.add(y);
        nodeR.add(r);
        nodeG.add(g);
        nodeB.add(b);
        nodeVertexOf.add(vertexOf);
        nodeInsertions.add(0);
        addToCell(nodeX.size() - 1);
        return nodeX.size() - 1;
    }

    /** Removes the repeated nodes and the spikes (a node between two equal ones) */
    private void removeRepeatedNodes(ArrayList<Integer> nodes)
    {
        boolean changed = true;
        while ( changed ) {
            changed = false;
            int n = nodes.size();
            for ( int i = 0; i < n; i++ ) {
                int next = (i + 1) % n;
                int previous = (i + n - 1) % n;
                if ( n >= 2 && nodes.get(i).intValue() == nodes.get(next).intValue() ) {
                    nodes.remove(next);
                    changed = true;
                    break;
                }
                if ( n >= 3 && nodes.get(previous).intValue() == nodes.get(next).intValue() ) {
                    if ( next > i ) {
                        nodes.remove(next);
                        nodes.remove(i);
                    }
                    else {
                        nodes.remove(i);
                        nodes.remove(next);
                    }
                    changed = true;
                    break;
                }
            }
        }
    }

    /** @return twice the signed area of a contour, positive if counterclockwise */
    private double loopArea(ArrayList<Integer> nodes)
    {
        double area = 0;
        if ( nodes.size() == 0 ) {
            return 0;
        }
        double x0 = nodeX.get(nodes.get(0));
        double y0 = nodeY.get(nodes.get(0));
        for ( int i = 1; i + 1 < nodes.size(); i++ ) {
            int a = nodes.get(i);
            int b = nodes.get(i + 1);
            area += (nodeX.get(a) - x0)*(nodeY.get(b) - y0) - (nodeY.get(a) - y0)*(nodeX.get(b) - x0);
        }
        return area;
    }

    /**
    One pass over the pairs of parts of edges of both operands, from different
    input edges: a node of one part at less than the contact distance of the
    other part is inserted in it, and two parts without contacts that cross get
    a node in both.
    @return true if something was inserted
    */
    private boolean splitEdges()
    {
        insertionLoop.clear();
        insertionPosition.clear();
        insertionNode.clear();
        insertionParameter.clear();

        // The pairs of parts with overlapping boxes (grown by the contact
        // distance), by a sweep from the lowest x to the highest one
        ArrayList<Integer> partLoop = new ArrayList<Integer>();
        ArrayList<Integer> partPosition = new ArrayList<Integer>();
        ArrayList<Double> minX = new ArrayList<Double>();
        ArrayList<Double> maxX = new ArrayList<Double>();
        ArrayList<Double> minY = new ArrayList<Double>();
        ArrayList<Double> maxY = new ArrayList<Double>();
        for ( int a = 0; a < loopNodes.size(); a++ ) {
            ArrayList<Integer> nodes = loopNodes.get(a);
            for ( int i = 0; i < nodes.size(); i++ ) {
                int n0 = nodes.get(i);
                int n1 = nodes.get((i + 1) % nodes.size());
                partLoop.add(a);
                partPosition.add(i);
                minX.add(Math.min(nodeX.get(n0), nodeX.get(n1)) - contactDistance);
                maxX.add(Math.max(nodeX.get(n0), nodeX.get(n1)) + contactDistance);
                minY.add(Math.min(nodeY.get(n0), nodeY.get(n1)) - contactDistance);
                maxY.add(Math.max(nodeY.get(n0), nodeY.get(n1)) + contactDistance);
            }
        }
        ArrayList<Integer> order = new ArrayList<Integer>();
        sortByKey(order, minX);
        ArrayList<Integer> active = new ArrayList<Integer>();
        for ( int k = 0; k < order.size(); k++ ) {
            int part = order.get(k);
            int kept = 0;
            for ( int m = 0; m < active.size(); m++ ) {
                int other = active.get(m);
                if ( maxX.get(other) < minX.get(part) ) continue;
                active.set(kept++, other);
                if ( maxY.get(other) < minY.get(part) || minY.get(other) > maxY.get(part) ) continue;
                // The parts in the order of the contours, so the subject first
                if ( other < part ) {
                    splitEdgePair(partLoop.get(other), partPosition.get(other), partLoop.get(part), partPosition.get(part));
                }
                else {
                    splitEdgePair(partLoop.get(part), partPosition.get(part), partLoop.get(other), partPosition.get(other));
                }
            }
            while ( active.size() > kept ) {
                active.remove(active.size() - 1);
            }
            active.add(part);
        }
        if ( insertionNode.size() == 0 ) {
            return false;
        }
        applyInsertions();
        return true;
    }

    /**
    Stable merge sort of the indices of the keys, by the keys.
    @param order receives the indices
    */
    private static void sortByKey(ArrayList<Integer> order, ArrayList<Double> keys)
    {
        int n = keys.size();
        ArrayList<Integer> scratch = new ArrayList<Integer>();
        order.clear();
        for ( int i = 0; i < n; i++ ) {
            order.add(i);
            scratch.add(i);
        }
        for ( int width = 1; width < n; width *= 2 ) {
            for ( int begin = 0; begin < n; begin += 2*width ) {
                int middle = Math.min(begin + width, n);
                int end = Math.min(begin + 2*width, n);
                int a = begin;
                int b = middle;
                for ( int i = begin; i < end; i++ ) {
                    if ( b == end || (a < middle && keys.get(order.get(a)) <= keys.get(order.get(b))) ) {
                        scratch.set(i, order.get(a++));
                    }
                    else {
                        scratch.set(i, order.get(b++));
                    }
                }
            }
            for ( int i = 0; i < n; i++ ) {
                order.set(i, scratch.get(i));
            }
        }
    }

    private void splitEdgePair(int loopA, int positionA, int loopB, int positionB)
    {
        if ( loopInputEdges.get(loopA).get(positionA).intValue() == loopInputEdges.get(loopB).get(positionB).intValue() ) {
            return;
        }
        ArrayList<Integer> nodesA = loopNodes.get(loopA);
        ArrayList<Integer> nodesB = loopNodes.get(loopB);
        int a0 = nodesA.get(positionA);
        int a1 = nodesA.get((positionA + 1) % nodesA.size());
        int b0 = nodesB.get(positionB);
        int b1 = nodesB.get((positionB + 1) % nodesB.size());
        double margin = contactDistance;
        if ( Math.max(nodeX.get(b0), nodeX.get(b1)) < Math.min(nodeX.get(a0), nodeX.get(a1)) - margin ||
             Math.min(nodeX.get(b0), nodeX.get(b1)) > Math.max(nodeX.get(a0), nodeX.get(a1)) + margin ||
             Math.max(nodeY.get(b0), nodeY.get(b1)) < Math.min(nodeY.get(a0), nodeY.get(a1)) - margin ||
             Math.min(nodeY.get(b0), nodeY.get(b1)) > Math.max(nodeY.get(a0), nodeY.get(a1)) + margin ) {
            return;
        }
        boolean contact = false;
        if ( scheduleContact(b0, loopA, positionA, a0, a1) ) contact = true;
        if ( scheduleContact(b1, loopA, positionA, a0, a1) ) contact = true;
        if ( scheduleContact(a0, loopB, positionB, b0, b1) ) contact = true;
        if ( scheduleContact(a1, loopB, positionB, b0, b1) ) contact = true;
        if ( !contact && a0 != b0 && a0 != b1 && a1 != b0 && a1 != b1 ) {
            scheduleCrossing(loopA, positionA, loopB, positionB);
        }
    }

    /**
    Inserts a node in the part of an edge from `from` to `to`, at the position
    `position` of a contour, if the node is at less than the contact distance of
    the part and is not one of its ends.
    @return true if the node is at less than the contact distance of the part
    */
    private boolean scheduleContact(int node, int loop, int position, int from, int to)
    {
        if ( node == from || node == to ) {
            return false;
        }
        if ( distanceSquaredToSegment(nodeX.get(node), nodeY.get(node), from, to) >= contactDistance*contactDistance ) {
            return false;
        }
        scheduleInsertion(loop, position, node);
        return true;
    }

    /**
    Inserts a node in both parts of edges if they cross. The color of a new node
    comes from the first part, which is the one of the subject if only one of
    them is.
    */
    private void scheduleCrossing(int loopS, int positionS, int loopC, int positionC)
    {
        ArrayList<Integer> nodesS = loopNodes.get(loopS);
        ArrayList<Integer> nodesC = loopNodes.get(loopC);
        int s0 = nodesS.get(positionS);
        int s1 = nodesS.get((positionS + 1) % nodesS.size());
        int c0 = nodesC.get(positionC);
        int c1 = nodesC.get((positionC + 1) % nodesC.size());
        int edgeS = loopInputEdges.get(loopS).get(positionS);
        int edgeC = loopInputEdges.get(loopC).get(positionC);
        double side0 = orientation(c0, c1, s0);
        double side1 = orientation(c0, c1, s1);
        double side2 = orientation(s0, s1, c0);
        double side3 = orientation(s0, s1, c1);
        if ( !((side0 < 0 && side1 > 0) || (side0 > 0 && side1 < 0)) ||
             !((side2 < 0 && side3 > 0) || (side2 > 0 && side3 < 0)) ) {
            return;
        }
        long key = edgeS < edgeC ? pairKey(edgeS, edgeC) : pairKey(edgeC, edgeS);
        if ( crossedEdges.containsKey(key) ) {
            return;
        }
        crossedEdges.put(key, 1);
        double t = side0 / (side0 - side1);
        double x = nodeX.get(s0) + t*(nodeX.get(s1) - nodeX.get(s0));
        double y = nodeY.get(s0) + t*(nodeY.get(s1) - nodeY.get(s0));
        int node = nodeAt(x, y, -1);
        if ( node < 0 ) {
            node = addNode(x, y,
                nodeR.get(s0) + t*(nodeR.get(s1) - nodeR.get(s0)),
                nodeG.get(s0) + t*(nodeG.get(s1) - nodeG.get(s0)),
                nodeB.get(s0) + t*(nodeB.get(s1) - nodeB.get(s0)), 0);
        }
        if ( node != s0 && node != s1 ) {
            scheduleInsertion(loopS, positionS, node);
        }
        if ( node != c0 && node != c1 ) {
            scheduleInsertion(loopC, positionC, node);
        }
    }

    /** Schedules the insertion of a node, if its input edge does not have it yet */
    private void scheduleInsertion(int loop, int position, int node)
    {
        long key = pairKey(loopInputEdges.get(loop).get(position), node);
        if ( insertedNodes.containsKey(key) ) {
            return;
        }
        insertedNodes.put(key, 1);
        ArrayList<Integer> nodes = loopNodes.get(loop);
        int from = nodes.get(position);
        int to = nodes.get((position + 1) % nodes.size());
        double dx = nodeX.get(to) - nodeX.get(from);
        double dy = nodeY.get(to) - nodeY.get(from);
        double length2 = dx*dx + dy*dy;
        double t = 0;
        if ( length2 > 0 ) {
            t = ((nodeX.get(node) - nodeX.get(from))*dx + (nodeY.get(node) - nodeY.get(from))*dy) / length2;
        }
        insertionLoop.add(loop);
        insertionPosition.add(position);
        insertionNode.add(node);
        insertionParameter.add(t);
    }

    /**
    Inserts the scheduled nodes. In each contour they go from the last position to
    the first one, and in each part from the last parameter to the first one, so
    that the positions do not change before their insertion.

    A vertex of the clip (only), inserted for the first time and in only one
    edge, of the subject, moves to its closest point on that edge, unless another
    node is at less than the contact distance of that point: the nodes stay
    apart, as an edge that ends near a node would take it again and fold back.
    */
    private void applyInsertions()
    {
        ArrayList<Integer> pass = new ArrayList<Integer>();
        for ( int i = 0; i < nodeX.size(); i++ ) {
            pass.add(0);
        }
        for ( int i = 0; i < insertionNode.size(); i++ ) {
            pass.set(insertionNode.get(i), pass.get(insertionNode.get(i)) + 1);
        }
        for ( int i = 0; i < insertionNode.size(); i++ ) {
            int node = insertionNode.get(i);
            int loop = insertionLoop.get(i);
            if ( loopOperand.get(loop) == SUBJECT && nodeVertexOf.get(node) == (1 << CLIP) &&
                 nodeInsertions.get(node) == 0 && pass.get(node) == 1 ) {
                ArrayList<Integer> nodes = loopNodes.get(loop);
                int from = nodes.get(insertionPosition.get(i));
                int to = nodes.get((insertionPosition.get(i) + 1) % nodes.size());
                double t = insertionParameter.get(i);
                if ( t < 0 ) t = 0;
                if ( t > 1 ) t = 1;
                double x = nodeX.get(from) + t*(nodeX.get(to) - nodeX.get(from));
                double y = nodeY.get(from) + t*(nodeY.get(to) - nodeY.get(from));
                if ( nodeAt(x, y, node) < 0 ) {
                    removeFromCell(node);
                    nodeX.set(node, x);
                    nodeY.set(node, y);
                    addToCell(node);
                }
            }
        }
        for ( int i = 0; i < nodeX.size(); i++ ) {
            nodeInsertions.set(i, nodeInsertions.get(i) + pass.get(i));
        }
        ArrayList<Integer> order = new ArrayList<Integer>();
        ArrayList<Integer> scratch = new ArrayList<Integer>();
        for ( int i = 0; i < insertionNode.size(); i++ ) {
            order.add(i);
            scratch.add(i);
        }
        sortInsertions(order, scratch, 0, order.size());
        for ( int k = 0; k < order.size(); k++ ) {
            int i = order.get(k);
            int loop = insertionLoop.get(i);
            int position = insertionPosition.get(i);
            ArrayList<Integer> nodes = loopNodes.get(loop);
            ArrayList<Integer> inputEdges = loopInputEdges.get(loop);
            nodes.add(position + 1, insertionNode.get(i));
            inputEdges.add(position + 1, inputEdges.get(position));
        }
    }

    private boolean isInsertionBefore(int a, int b)
    {
        int loopA = insertionLoop.get(a);
        int loopB = insertionLoop.get(b);
        if ( loopA != loopB ) {
            return loopA < loopB;
        }
        int positionA = insertionPosition.get(a);
        int positionB = insertionPosition.get(b);
        if ( positionA != positionB ) {
            return positionA > positionB;
        }
        return insertionParameter.get(a) > insertionParameter.get(b);
    }

    /** Stable merge sort of the insertions, by `isInsertionBefore` */
    private void sortInsertions(ArrayList<Integer> order, ArrayList<Integer> scratch, int begin, int end)
    {
        if ( end - begin < 2 ) {
            return;
        }
        int middle = begin + (end - begin)/2;
        sortInsertions(order, scratch, begin, middle);
        sortInsertions(order, scratch, middle, end);
        int a = begin;
        int b = middle;
        for ( int i = begin; i < end; i++ ) {
            if ( b == end || (a < middle && !isInsertionBefore(order.get(b), order.get(a))) ) {
                scratch.set(i, order.get(a++));
            }
            else {
                scratch.set(i, order.get(b++));
            }
        }
        for ( int i = begin; i < end; i++ ) {
            order.set(i, scratch.get(i));
        }
    }

    //= Classification ========================================================

    /**
    Groups the parts of the edges by their ends, and finds the inside of both
    operands at each side of each group. The ray of the test goes from the middle
    of the group along the axis closest to its normal, and does not cross the
    parts of the group: the inside at the other side of the group changes if they
    are an odd number. The middle is not over another part, which would cross
    the group or be in it.
    */
    private void classifyGroups()
    {
        groupFrom.clear();
        groupTo.clear();
        groupLeft.clear();
        groupRight.clear();
        groupInputEdge.clear();
        HashMap<Long, Integer> groupOf = new HashMap<Long, Integer>();
        ArrayList<ArrayList<Integer>> counts = new ArrayList<ArrayList<Integer>>();
        counts.add(new ArrayList<Integer>());
        counts.add(new ArrayList<Integer>());
        ArrayList<Integer> partFrom = new ArrayList<Integer>();
        ArrayList<Integer> partTo = new ArrayList<Integer>();
        ArrayList<Integer> partOperand = new ArrayList<Integer>();
        ArrayList<Integer> partGroup = new ArrayList<Integer>();
        for ( int i = 0; i < loopNodes.size(); i++ ) {
            ArrayList<Integer> nodes = loopNodes.get(i);
            int operand = loopOperand.get(i);
            for ( int j = 0; j < nodes.size(); j++ ) {
                int a = nodes.get(j);
                int b = nodes.get((j + 1) % nodes.size());
                if ( a == b ) continue;
                int low = a < b ? a : b;
                int high = a < b ? b : a;
                long key = pairKey(low, high);
                Integer found = groupOf.get(key);
                int group;
                if ( found != null ) {
                    group = found;
                }
                else {
                    group = groupFrom.size();
                    groupOf.put(key, group);
                    groupFrom.add(low);
                    groupTo.add(high);
                    groupLeft.add(0);
                    groupRight.add(0);
                    groupInputEdge.add(loopInputEdges.get(i).get(j));
                    counts.get(SUBJECT).add(0);
                    counts.get(CLIP).add(0);
                }
                counts.get(operand).set(group, counts.get(operand).get(group) + 1);
                partFrom.add(a);
                partTo.add(b);
                partOperand.add(operand);
                partGroup.add(group);
            }
        }

        // The parts by rows (for the rays to +x) and by columns (to +y): a ray
        // only needs the parts of its row or column, each one there once
        ArrayList<Double> partMinX = new ArrayList<Double>();
        ArrayList<Double> partMaxX = new ArrayList<Double>();
        ArrayList<Double> partMinY = new ArrayList<Double>();
        ArrayList<Double> partMaxY = new ArrayList<Double>();
        for ( int p = 0; p < partFrom.size(); p++ ) {
            int a = partFrom.get(p);
            int b = partTo.get(p);
            partMinX.add(Math.min(nodeX.get(a), nodeX.get(b)));
            partMaxX.add(Math.max(nodeX.get(a), nodeX.get(b)));
            partMinY.add(Math.min(nodeY.get(a), nodeY.get(b)));
            partMaxY.add(Math.max(nodeY.get(a), nodeY.get(b)));
        }
        int buckets = 2*(int)Math.ceil(Math.sqrt((double)partFrom.size())) + 1;
        ArrayList<Integer> rowStart = new ArrayList<Integer>();
        ArrayList<Integer> rowParts = new ArrayList<Integer>();
        ArrayList<Integer> columnStart = new ArrayList<Integer>();
        ArrayList<Integer> columnParts = new ArrayList<Integer>();
        // Origin and size of the buckets
        double[] rowOriginAndHeight = new double[2];
        double[] columnOriginAndWidth = new double[2];
        bucketParts(partMinY, partMaxY, buckets, rowStart, rowParts, rowOriginAndHeight);
        bucketParts(partMinX, partMaxX, buckets, columnStart, columnParts, columnOriginAndWidth);
        double rowOrigin = rowOriginAndHeight[0];
        double rowHeight = rowOriginAndHeight[1];
        double columnOrigin = columnOriginAndWidth[0];
        double columnWidth = columnOriginAndWidth[1];

        for ( int g = 0; g < groupFrom.size(); g++ ) {
            int low = groupFrom.get(g);
            int high = groupTo.get(g);
            double dx = nodeX.get(high) - nodeX.get(low);
            double dy = nodeY.get(high) - nodeY.get(low);
            if ( dx == 0 && dy == 0 ) continue;
            double x = (nodeX.get(low) + nodeX.get(high))/2;
            double y = (nodeY.get(low) + nodeY.get(high))/2;
            // A ray to +x for a part closer to the vertical, else to +y
            boolean alongX = Math.abs(dy) >= Math.abs(dx);
            boolean rayAtRight = alongX ? dy > 0 : dx < 0;
            boolean inside[] = {false, false};
            int bucket = alongX ? bucketOf(y, rowOrigin, rowHeight, buckets) :
                bucketOf(x, columnOrigin, columnWidth, buckets);
            ArrayList<Integer> start = alongX ? rowStart : columnStart;
            ArrayList<Integer> parts = alongX ? rowParts : columnParts;
            int startEnd = start.get(bucket + 1);
            for ( int k = start.get(bucket); k < startEnd; k++ ) {
                int p = parts.get(k);
                if ( partGroup.get(p) == g ) continue;
                int a = partFrom.get(p);
                int b = partTo.get(p);
                double ax = nodeX.get(a);
                double ay = nodeY.get(a);
                double bx = nodeX.get(b);
                double by = nodeY.get(b);
                boolean crosses;
                if ( alongX ) {
                    crosses = (ay > y) != (by > y) && x < ax + (y - ay)*(bx - ax)/(by - ay);
                }
                else {
                    crosses = (ax > x) != (bx > x) && y < ay + (x - ax)*(by - ay)/(bx - ax);
                }
                if ( crosses ) {
                    inside[partOperand.get(p)] = !inside[partOperand.get(p)];
                }
            }
            int left = 0;
            int right = 0;
            for ( int operand = 0; operand < 2; operand++ ) {
                boolean rayside = inside[operand];
                boolean other = (counts.get(operand).get(g) % 2 != 0) ? !rayside : rayside;
                boolean atRight = rayAtRight ? rayside : other;
                boolean atLeft = rayAtRight ? other : rayside;
                if ( atRight ) right |= 1 << operand;
                if ( atLeft ) left |= 1 << operand;
            }
            groupLeft.set(g, left);
            groupRight.set(g, right);
        }
    }

    /**
    Distributes the parts in buckets of equal size along one axis: each part goes
    to the buckets of its interval.
    @param start receives, for each bucket, its first position in `parts`, and
    the end of the last one
    @param originAndSize receives the origin of the buckets and their size
    */
    private static void bucketParts(ArrayList<Double> low, ArrayList<Double> high,
        int buckets, ArrayList<Integer> start, ArrayList<Integer> parts, double[] originAndSize)
    {
        double minimum = 0;
        double maximum = 0;
        for ( int p = 0; p < low.size(); p++ ) {
            if ( p == 0 || low.get(p) < minimum ) minimum = low.get(p);
            if ( p == 0 || high.get(p) > maximum ) maximum = high.get(p);
        }
        double origin = minimum;
        double size = (maximum - minimum)/buckets;
        originAndSize[0] = origin;
        originAndSize[1] = size;
        start.clear();
        parts.clear();
        for ( int b = 0; b <= buckets; b++ ) {
            start.add(0);
        }
        for ( int p = 0; p < low.size(); p++ ) {
            int last = bucketOf(high.get(p), origin, size, buckets);
            for ( int b = bucketOf(low.get(p), origin, size, buckets); b <= last; b++ ) {
                start.set(b + 1, start.get(b + 1) + 1);
            }
        }
        for ( int b = 0; b < buckets; b++ ) {
            start.set(b + 1, start.get(b + 1) + start.get(b));
        }
        ArrayList<Integer> next = new ArrayList<Integer>();
        for ( int b = 0; b <= buckets; b++ ) {
            next.add(start.get(b));
        }
        for ( int k = 0; k < start.get(buckets); k++ ) {
            parts.add(0);
        }
        for ( int p = 0; p < low.size(); p++ ) {
            int last = bucketOf(high.get(p), origin, size, buckets);
            for ( int b = bucketOf(low.get(p), origin, size, buckets); b <= last; b++ ) {
                parts.set(next.get(b), p);
                next.set(b, next.get(b) + 1);
            }
        }
    }

    /**
    @return the bucket of a coordinate, which does not decrease with it, so the
    bucket of a point between the ends of a part is between theirs
    */
    private static int bucketOf(double value, double origin, double size, int buckets)
    {
        if ( !(size > 0) ) {
            return 0;
        }
        double position = Math.floor((value - origin)/size);
        if ( position < 0 ) return 0;
        if ( position > buckets - 1 ) return buckets - 1;
        return (int)position;
    }

    /** Builds the contours of `getClipPolyWA` and `getSubjectPolyWA` */
    private void buildPolygonsWA()
    {
        clipPolyWA = null;
        subjectPolyWA = null;
        ArrayList<Integer> usedBy = new ArrayList<Integer>();
        ArrayList<_DoubleLinkedListNode<_VertexNode2D>> subjectNodes =
            new ArrayList<_DoubleLinkedListNode<_VertexNode2D>>();
        ArrayList<_DoubleLinkedListNode<_VertexNode2D>> clipNodes =
            new ArrayList<_DoubleLinkedListNode<_VertexNode2D>>();
        for ( int i = 0; i < nodeX.size(); i++ ) {
            usedBy.add(0);
            subjectNodes.add(null);
            clipNodes.add(null);
        }
        for ( int i = 0; i < loopNodes.size(); i++ ) {
            ArrayList<Integer> nodes = loopNodes.get(i);
            for ( int j = 0; j < nodes.size(); j++ ) {
                usedBy.set(nodes.get(j), usedBy.get(nodes.get(j)) | (1 << loopOperand.get(i)));
            }
        }
        subjectPolyWA = buildPolygonWA(SUBJECT, usedBy, subjectNodes);
        clipPolyWA = buildPolygonWA(CLIP, usedBy, clipNodes);
        for ( int i = 0; i < nodeX.size(); i++ ) {
            if ( subjectNodes.get(i) != null && clipNodes.get(i) != null ) {
                subjectNodes.get(i).getData().setPairNode(clipNodes.get(i));
                clipNodes.get(i).getData().setPairNode(subjectNodes.get(i));
            }
        }
    }

    /// OWN (return): new object; the caller holds it.
    private _Polygon2DWA buildPolygonWA(int operand, ArrayList<Integer> usedBy,
        ArrayList<_DoubleLinkedListNode<_VertexNode2D>> firstNodes)
    {
        /// OWN: returned to the caller.
        _Polygon2DWA polygon = new _Polygon2DWA();
        boolean first = true;
        for ( int i = 0; i < loopNodes.size(); i++ ) {
            if ( loopOperand.get(i) != operand ) continue;
            if ( !first ) polygon.nextLoop();
            first = false;
            /// BORROW: element of a list; valid in this method.
            _Polygon2DContourWA contourRef = polygon.getLoops().get(polygon.getLoops().size() - 1);
            ArrayList<Integer> nodes = loopNodes.get(i);
            for ( int j = 0; j < nodes.size(); j++ ) {
                int node = nodes.get(j);
                contourRef.addVertex(nodeX.get(node), nodeY.get(node), nodeR.get(node), nodeG.get(node), nodeB.get(node));
            }
            contourRef.setHole(loopArea(nodes) < 0);
            /// BORROW: result of `_CircularDoubleLinkedList.getHead`, result of
            /// `_DoubleLinkedListNode.getNext`; valid in this method.
            _DoubleLinkedListNode<_VertexNode2D> listNodeRef = contourRef.getVertices().getHead();
            for ( int j = 0; j < nodes.size(); j++ ) {
                int node = nodes.get(j);
                if ( (nodeVertexOf.get(node) & (1 << operand)) == 0 ) {
                    listNodeRef.getData().setFlags(INSERTED_CUT);
                }
                if ( usedBy.get(node) == 3 ) {
                    contourRef.setClipped(true);
                }
                if ( firstNodes.get(node) == null ) {
                    firstNodes.set(node, listNodeRef);
                }
                listNodeRef = listNodeRef.getNext();
            }
        }
        return polygon;
    }

    //= Walk ==================================================================

    /**
    Walks the parts of the result of an operation into the contours of `outputRef`.
    @param simplify true to remove the nodes between two collinear parts
    */
    /// BORROW: `outputRef`: valid during the call.
    private void walkContours(int operation, Polygon2D outputRef, boolean simplify)
    {
        // The groups with the result at one side, with the result at their left
        ArrayList<Integer> from = new ArrayList<Integer>();
        ArrayList<Integer> to = new ArrayList<Integer>();
        ArrayList<Integer> inputEdge = new ArrayList<Integer>();
        for ( int g = 0; g < groupFrom.size(); g++ ) {
            boolean left = isInResult(operation, groupLeft.get(g));
            boolean right = isInResult(operation, groupRight.get(g));
            if ( left && !right ) {
                from.add(groupFrom.get(g));
                to.add(groupTo.get(g));
                inputEdge.add(groupInputEdge.get(g));
            }
            else if ( right && !left ) {
                from.add(groupTo.get(g));
                to.add(groupFrom.get(g));
                inputEdge.add(groupInputEdge.get(g));
            }
        }
        resetOutputPolygon(outputRef);

        // Outgoing parts of each node, in their order
        ArrayList<Integer> firstOut = new ArrayList<Integer>();
        ArrayList<Integer> nextOut = new ArrayList<Integer>();
        ArrayList<Integer> used = new ArrayList<Integer>();
        ArrayList<Integer> outDegree = new ArrayList<Integer>();
        for ( int i = 0; i < nodeX.size(); i++ ) {
            firstOut.add(-1);
            outDegree.add(0);
        }
        for ( int i = 0; i < from.size(); i++ ) {
            nextOut.add(-1);
            used.add(0);
        }
        for ( int i = from.size() - 1; i >= 0; i-- ) {
            nextOut.set(i, firstOut.get(from.get(i)));
            firstOut.set(from.get(i), i);
            outDegree.set(from.get(i), outDegree.get(from.get(i)) + 1);
        }

        boolean emptyOutput = true;
        for ( int start = 0; start < from.size(); start++ ) {
            if ( used.get(start) != 0 ) continue;
            // The nodes, and the input edge of the part going out of each one
            ArrayList<Integer> contour = new ArrayList<Integer>();
            ArrayList<Integer> contourEdges = new ArrayList<Integer>();
            boolean closed = false;
            int current = start;
            int startNode = from.get(start);
            used.set(start, 1);
            contour.add(startNode);
            contourEdges.add(inputEdge.get(start));
            while ( true ) {
                int node = to.get(current);
                int next = nextEdge(current, true, from, to, firstOut, nextOut, used);
                if ( node == startNode &&
                     (next < 0 || nextEdge(current, false, from, to, firstOut, nextOut, used) == start) ) {
                    closed = true;
                    break;
                }
                if ( next < 0 ) {
                    break;
                }
                contour.add(node);
                contourEdges.add(inputEdge.get(next));
                used.set(next, 1);
                current = next;
            }
            if ( !closed ) {
                lastClipAbandoned = true;
                continue;
            }
            if ( simplify ) {
                removeInsertedNodes(contour, contourEdges, outDegree);
            }
            if ( contour.size() < 3 ) continue;
            if ( !emptyOutput ) outputRef.nextLoop();
            emptyOutput = false;
            for ( int i = 0; i < contour.size(); i++ ) {
                int node = contour.get(i);
                outputRef.addVertex(nodeX.get(node), nodeY.get(node), nodeR.get(node), nodeG.get(node), nodeB.get(node));
            }
        }
    }

    /**
    The part that follows another one in a contour of the result: the one going
    out of its end that turns most to the left.
    @param onlyUnused true to consider only the parts not walked yet
    @return the part, or -1 if there is none
    */
    private int nextEdge(int edge, boolean onlyUnused, ArrayList<Integer> from,
        ArrayList<Integer> to, ArrayList<Integer> firstOut, ArrayList<Integer> nextOut,
        ArrayList<Integer> used)
    {
        int node = to.get(edge);
        double inX = nodeX.get(node) - nodeX.get(from.get(edge));
        double inY = nodeY.get(node) - nodeY.get(from.get(edge));
        int best = -1;
        double bestDot = 0;
        double bestCross = 0;
        boolean bestUpper = false;
        for ( int candidate = firstOut.get(node); candidate >= 0; candidate = nextOut.get(candidate) ) {
            if ( onlyUnused && used.get(candidate) != 0 ) continue;
            double outX = nodeX.get(to.get(candidate)) - nodeX.get(node);
            double outY = nodeY.get(to.get(candidate)) - nodeY.get(node);
            // The turn, as a direction relative to the incoming one: its angle
            // is in (0, pi] in the upper half and in (-pi, 0] in the lower one
            double dot = inX*outX + inY*outY;
            double cross = inX*outY - inY*outX;
            boolean upper = cross > 0 || (cross == 0 && dot < 0);
            boolean better = best < 0;
            if ( !better ) {
                if ( upper != bestUpper ) better = upper;
                else better = bestDot*cross - bestCross*dot > 0;
            }
            if ( better ) {
                best = candidate;
                bestDot = dot;
                bestCross = cross;
                bestUpper = upper;
            }
        }
        return best;
    }

    /**
    Removes the nodes between two parts of the same input edge, if no other part
    of the result goes out of them (a contour touching there would cross the
    edge): the parts are again the input edge, and the contour keeps the
    vertices of the operands and the nodes where it goes from an edge to
    another one.
    @param contourEdges the input edge of the part going out of each node
    */
    private void removeInsertedNodes(ArrayList<Integer> contour, ArrayList<Integer> contourEdges,
        ArrayList<Integer> outDegree)
    {
        boolean changed = true;
        while ( changed && contour.size() >= 3 ) {
            changed = false;
            for ( int i = 0; i < contour.size() && contour.size() >= 3; i++ ) {
                int previous = (i + contour.size() - 1) % contour.size();
                if ( outDegree.get(contour.get(i)) == 1 &&
                     contourEdges.get(previous).intValue() == contourEdges.get(i).intValue() ) {
                    contour.remove(i);
                    contourEdges.remove(i);
                    i--;
                    changed = true;
                }
            }
        }
    }

    private double orientation(int a, int b, int c)
    {
        return (nodeX.get(b) - nodeX.get(a))*(nodeY.get(c) - nodeY.get(a)) -
            (nodeY.get(b) - nodeY.get(a))*(nodeX.get(c) - nodeX.get(a));
    }

    private double distanceSquaredToSegment(double x, double y, int a, int b)
    {
        double ax = nodeX.get(a);
        double ay = nodeY.get(a);
        double dx = nodeX.get(b) - ax;
        double dy = nodeY.get(b) - ay;
        double length2 = dx*dx + dy*dy;
        double t = 0;
        if ( length2 > 0 ) {
            t = ((x - ax)*dx + (y - ay)*dy)/length2;
            if ( t < 0 ) t = 0;
            if ( t > 1 ) t = 1;
        }
        dx = ax + t*dx - x;
        dy = ay + t*dy - y;
        return dx*dx + dy*dy;
    }
}
