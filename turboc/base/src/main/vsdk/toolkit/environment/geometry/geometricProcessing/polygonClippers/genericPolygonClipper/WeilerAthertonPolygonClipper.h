#ifndef __WLR_ATHRTN_PLYGN_CLPPR__
#define __WLR_ATHRTN_PLYGN_CLPPR__

// First: gcc 2.7.2 fails if _DoubleLinkedListNode is defined before it
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonClippers/genericPolygonClipper/_VertexNode2D.h"
#include "java/util/ArrayList.h"
#include "java/util/HashMap.h"
#include "java/util/Objects.h"
#include "vsdk/toolkit/environment/geometry/surface/polygon/Polygon2D.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonClippers/genericPolygonClipper/_CircularDoubleLinkedList.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonClippers/genericPolygonClipper/_DoubleLinkedListNode.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonClippers/genericPolygonClipper/_Polygon2DContourWA.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonClippers/genericPolygonClipper/_Polygon2DWA.h"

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

C++ port note: the keys of two indices of the maps are `PairKey`s, two
`long`s, instead of the `long long` of the cpp port (`a * 2^32 + b`), which
has 32 bits on Turbo C++; the counts are `long`, as `int` has 16 bits there.
*/
class WeilerAthertonPolygonClipper {
public:
    /**
    Key of the maps: two indices, or the column and the row of a cell. Public
    only for the functions of the keys of `HashMap` below.
    */
    class PairKey {
    public:
        long first;
        long second;
        PairKey() : first(0), second(0) {}
        PairKey(long a, long b) : first(a), second(b) {}
        BOOLEAN equals(const PairKey& other) const
        {
            return first == other.first && second == other.second;
        }

        /**
        The one of the Java `Long` with `first * 2^32 + second`: its two
        halves, xored. A negative second index takes one from the high half.
        */
        long hashCode() const
        {
            const unsigned long high = (unsigned long)first - (second < 0 ? 1UL : 0UL);
            return vsdkJavaInt(high ^ (unsigned long)second);
        }

        int compareTo(const PairKey& other) const
        {
            if ( first != other.first ) {
                return first < other.first ? -1 : 1;
            }
            return second < other.second ? -1 : (second > other.second ? 1 : 0);
        }
    };

private:
    // Flag of the nodes of `getClipPolyWA` and `getSubjectPolyWA` that are
    // not vertices of their operand (the flags 0x01 and 0x02 are free)
    enum { INSERTED_CUT = 0x04 };
    // Operands, also used as bits of the inside of both
    enum { SUBJECT = 0, CLIP = 1 };
    // Operations
    enum { INTERSECTION = 0, DIFFERENCE = 1, UNION = 2 };
    // Default and least values of `contactFraction`. The cells of the nodes
    // are integers of 32 bits, which is the reason of the least one
    static const double CONTACT_FRACTION;
    static const double MINIMUM_CONTACT_FRACTION;

    double scale;
    double contactFraction;
    double contactDistance;
    // Lower corner of the operands, origin of the cells of the nodes
    double originX;
    double originY;
    // Nodes in square cells as large as the contact distance
    HashMap<PairKey, ArrayList<long> > nodeCells;
    /// OWN: deleted in `WeilerAthertonPolygonClipper::buildPolygonsWA`,
    /// `WeilerAthertonPolygonClipper::~WeilerAthertonPolygonClipper`.
    _Polygon2DWA* clipPolyWA;
    /// OWN: deleted in `WeilerAthertonPolygonClipper::buildPolygonsWA`,
    /// `WeilerAthertonPolygonClipper::~WeilerAthertonPolygonClipper`.
    _Polygon2DWA* subjectPolyWA;
    BOOLEAN lastClipAbandoned;

    // Nodes: coordinates, color, the operands (bits) with a vertex there, and
    // the times each one was inserted in an edge
    ArrayList<double> nodeX;
    ArrayList<double> nodeY;
    ArrayList<double> nodeR;
    ArrayList<double> nodeG;
    ArrayList<double> nodeB;
    ArrayList<int> nodeVertexOf;
    ArrayList<long> nodeInsertions;

    // Contours of both operands as nodes; for each part of an edge, the
    // input edge it comes from
    ArrayList<ArrayList<long> > loopNodes;
    ArrayList<ArrayList<long> > loopInputEdges;
    ArrayList<int> loopOperand;
    long inputEdgeCount;

    // Keys (input edge, node) inserted, and (input edge, input edge) cut
    HashMap<PairKey, int> insertedNodes;
    HashMap<PairKey, int> crossedEdges;

    // Insertions of one pass of the arrangement
    ArrayList<long> insertionLoop;
    ArrayList<long> insertionPosition;
    ArrayList<long> insertionNode;
    ArrayList<double> insertionParameter;

    // Groups of parts of edges, from their lower node to the higher one, and
    // the inside of both operands (bits) at their left and at their right
    ArrayList<long> groupFrom;
    ArrayList<long> groupTo;
    ArrayList<int> groupLeft;
    ArrayList<int> groupRight;
    // Input edge of the first part of each group
    ArrayList<long> groupInputEdge;

    static void sortByKey(ArrayList<long>& order, const ArrayList<double>& keys);
    /// BORROW: `originRef`, `sizeRef`: valid during the call; never deleted here.
    static void bucketParts(const ArrayList<double>& low, const ArrayList<double>& high, long buckets,
        ArrayList<long>& start, ArrayList<long>& parts, double* originRef, double* sizeRef);
    static long bucketOf(double value, double origin, double size, long buckets);
    static PairKey pairKey(long a, long b);
    static BOOLEAN isInResult(int operation, int inside);
    /// BORROW: `polygonRef`: valid during the call; never deleted here.
    static void resetOutputPolygon(Polygon2D* polygonRef);
    static void removeAt(ArrayList<long>& list, long position);

    void computeBounds(const Polygon2D& a, const Polygon2D& b);
    long cellCoordinate(double offset);
    PairKey cellKey(long node);
    void addToCell(long node);
    void removeFromCell(long node);
    /// BORROW: `clipPolyRef`, `subjectPolyRef`: valid during the call; never deleted here.
    void buildArrangement(const Polygon2D* clipPolyRef, const Polygon2D* subjectPolyRef);
    /// BORROW: `polygonRef`: valid during the call; never deleted here.
    void addOperand(const Polygon2D* polygonRef, int operand);
    long nodeAt(double x, double y, long excluded);
    long addNode(double x, double y, double r, double g, double b, int vertexOf);
    void removeRepeatedNodes(ArrayList<long>& nodes);
    double loopArea(const ArrayList<long>& nodes);
    BOOLEAN splitEdges();
    void splitEdgePair(long loopA, long positionA, long loopB, long positionB);
    BOOLEAN scheduleContact(long node, long loop, long position, long from, long to);
    void scheduleCrossing(long loopA, long positionA, long loopB, long positionB);
    void scheduleInsertion(long loop, long position, long node);
    void applyInsertions();
    BOOLEAN isInsertionBefore(long a, long b);
    void sortInsertions(ArrayList<long>& order, ArrayList<long>& scratch, long begin, long end);
    void classifyGroups();
    void buildPolygonsWA();
    /// OWN (return): new object; the caller deletes it.
    _Polygon2DWA* buildPolygonWA(int operand, const ArrayList<int>& usedBy,
        ArrayList<_DoubleLinkedListNode<_VertexNode2D>*>& firstNodes);
    /// BORROW: `outputRef`: valid during the call; never deleted here.
    void walkContours(int operation, Polygon2D* outputRef, BOOLEAN simplify);
    long nextEdge(long edge, BOOLEAN onlyUnused, const ArrayList<long>& from, const ArrayList<long>& to,
        const ArrayList<long>& firstOut, const ArrayList<long>& nextOut, const ArrayList<int>& used);
    void removeInsertedNodes(ArrayList<long>& contour, ArrayList<long>& contourEdges,
        const ArrayList<long>& outDegree);
    double orientation(long a, long b, long c);
    double distanceSquaredToSegment(double x, double y, long a, long b);

public:
    /**
    @param contactFraction the tolerance of the operations: the contact distance,
    as a fraction of the diagonal of the combined bounding box of the operands.
    It is at least 1e-9 and less than 1
    */
    WeilerAthertonPolygonClipper(double contactFraction = CONTACT_FRACTION);
    ~WeilerAthertonPolygonClipper();
    /**
    @param unionPolyOutRef receives the points inside `polygonARef` or `polygonBRef`;
    its contours have the vertices of the operands and the nodes where they
    go from an edge to another one
    */
    /// BORROW: `polygonARef`, `polygonBRef`, `unionPolyOutRef`: valid during the call; never
    /// deleted here.
    void unionPolygons(Polygon2D* polygonARef, Polygon2D* polygonBRef, Polygon2D* unionPolyOutRef);
    /**
    @param innerPolyOutRef receives the points inside both polygons
    @param outerPolyOutRef receives the points of `subjectPolyRef` outside
    `clipPolyRef`
    */
    /// BORROW: `clipPolyRef`, `subjectPolyRef`, `innerPolyOutRef`, `outerPolyOutRef`: valid during
    /// the call; never deleted here.
    void clipPolygons(Polygon2D* clipPolyRef, Polygon2D* subjectPolyRef, Polygon2D* innerPolyOutRef, Polygon2D* outerPolyOutRef);
    /**
    @return true if a walk of the last operation found a part of the result
    without continuation, so its output is not complete
    */
    BOOLEAN isLastClipAbandoned() const;
    /**
    @return the contours of the clip polygon of the last operation, with the
    nodes of the arrangement: the ones shared with the other operand have
    their `pairNode`, and the inserted ones the flag 0x04
    */
    /// BORROW (return): attribute `clipPolyWA`; never deleted by the caller.
    _Polygon2DWA* getClipPolyWA();
    /// BORROW (return): attribute `subjectPolyWA`; never deleted by the caller.
    _Polygon2DWA* getSubjectPolyWA();
private:
    // Not copyable: declared and not defined
    WeilerAthertonPolygonClipper(const WeilerAthertonPolygonClipper&);
    WeilerAthertonPolygonClipper& operator=(const WeilerAthertonPolygonClipper&);
};

/** Equality of two keys (see vsdkEquals in Objects.h) */
inline BOOLEAN
vsdkEquals(const WeilerAthertonPolygonClipper::PairKey& a, const WeilerAthertonPolygonClipper::PairKey& b)
{
    return a.equals(b);
}

/** Hash of a key (see vsdkHashCode in Objects.h) */
inline long
vsdkHashCode(const WeilerAthertonPolygonClipper::PairKey& value)
{
    return value.hashCode();
}

/** Order of two keys (see vsdkCompareKeys in Objects.h) */
inline int
vsdkCompareKeys(const WeilerAthertonPolygonClipper::PairKey& a, const WeilerAthertonPolygonClipper::PairKey& b)
{
    return a.compareTo(b);
}

#endif
