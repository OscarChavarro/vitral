#include <math.h>
#include <stddef.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"
#include "java/util/HashMap.h"
#include "java/util/Objects.h"
#include "vsdk/toolkit/environment/geometry/surface/polygon/_Polygon2DContour.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonClippers/genericPolygonClipper/PolygonTopologicalMerger.h"
#include "vsdk/toolkit/common/Cpp98Support.h"
static Vertex2D copyVertex(const Vertex2D& v)
{
    return Vertex2D(v.getX(), v.getY(), v.getColor().r(), v.getColor().g(), v.getColor().b());
}

static BOOLEAN samePoint(const Vertex2D& a, const Vertex2D& b, double epsilon)
{
    return fabs(a.getX() - b.getX()) <= epsilon && fabs(a.getY() - b.getY()) <= epsilon;
}

static BOOLEAN areCollinear(const Vertex2D& a, const Vertex2D& b, const Vertex2D& c, double epsilon)
{
    double abx = b.getX() - a.getX();
    double aby = b.getY() - a.getY();
    double bcx = c.getX() - b.getX();
    double bcy = c.getY() - b.getY();
    double cross = abx * bcy - aby * bcx;
    return fabs(cross) <= epsilon;
}

/// BORROW: `contourRef`: valid during the call; never deleted here.
static ArrayList<Vertex2D> normalizeContour(_Polygon2DContour* contourRef, double epsilon)
{
    ArrayList<Vertex2D> withoutDuplicates;
    ArrayList<Vertex2D> simplified;
    long i;
    for (i = 0; i < contourRef->getVertices().size(); ++i) {
        Vertex2D v = contourRef->getVertices().get(i);
        if (withoutDuplicates.size() == 0 ||
            !samePoint(withoutDuplicates.get(withoutDuplicates.size() - 1), v, epsilon)) {
            withoutDuplicates.add(copyVertex(v));
        }
    }
    if (withoutDuplicates.size() > 1 &&
        samePoint(withoutDuplicates.get(0), withoutDuplicates.get(withoutDuplicates.size() - 1), epsilon)) {
        withoutDuplicates.remove(withoutDuplicates.size() - 1);
    }
    for (i = 0; i < withoutDuplicates.size(); ++i) {
        const Vertex2D& prev = withoutDuplicates.get((i + withoutDuplicates.size() - 1) % withoutDuplicates.size());
        const Vertex2D& cur = withoutDuplicates.get(i);
        const Vertex2D& next = withoutDuplicates.get((i + 1) % withoutDuplicates.size());
        if (withoutDuplicates.size() >= 3 && areCollinear(prev, cur, next, epsilon)) {
            continue;
        }
        simplified.add(copyVertex(cur));
    }
    return simplified;
}

static BOOLEAN areEquivalentContours(const ArrayList<Vertex2D>& a, const ArrayList<Vertex2D>& b, double epsilon)
{
    if (a.size() != b.size()) return FALSE;
    int n = ((int)(a.size()));
    if (n == 0) return TRUE;
    for (int start = 0; start < n; ++start) {
        if (!samePoint(a.get(0), b.get(start), epsilon)) continue;
        BOOLEAN forward = TRUE;
        int i;
        for (i = 0; i < n; ++i) {
            if (!samePoint(a.get(i), b.get((start + i) % n), epsilon)) {
                forward = FALSE;
                break;
            }
        }
        if (forward) return TRUE;
    }
    return FALSE;
}

class PointKey {
private:
    long long quantizedX;
    long long quantizedY;

public:
    // Only used by ArrayList
    PointKey() : quantizedX(0), quantizedY(0) {}
    explicit PointKey(const Vertex2D& p, double epsilon)
        : quantizedX(((long long)(Cpp98Support::llround(p.getX() / epsilon)))),
          quantizedY(((long long)(Cpp98Support::llround(p.getY() / epsilon)))) {}
    BOOLEAN equals(const PointKey& o) const { return quantizedX == o.quantizedX && quantizedY == o.quantizedY; }

    long hashCode() const
    {
        unsigned long h = 17UL;
        h = 31UL * h + (unsigned long)vsdkHashCode(quantizedX);
        h = 31UL * h + (unsigned long)vsdkHashCode(quantizedY);
        return vsdkJavaInt(h);
    }

    long long getQuantizedX() const { return quantizedX; }
    long long getQuantizedY() const { return quantizedY; }
};

/** Equality of two keys (see vsdkEquals in Objects.h) */
inline BOOLEAN
vsdkEquals(const PointKey& a, const PointKey& b)
{
    return a.equals(b);
}

/** Hash of a key (see vsdkHashCode in Objects.h) */
inline long
vsdkHashCode(const PointKey& value)
{
    return value.hashCode();
}

static int compareKeys(const PointKey& a, const PointKey& b)
{
    if (a.getQuantizedX() < b.getQuantizedX()) return -1;
    if (a.getQuantizedX() > b.getQuantizedX()) return 1;
    if (a.getQuantizedY() < b.getQuantizedY()) return -1;
    if (a.getQuantizedY() > b.getQuantizedY()) return 1;
    return 0;
}

static BOOLEAN containsIndex(const ArrayList<int>& values, int value)
{
    for (long int i = 0; i < values.size(); ++i) {
        if (values.get(i) == value) {
            return TRUE;
        }
    }
    return FALSE;
}

static void addOutgoingIndex(
    HashMap<PointKey, ArrayList<int> >& outgoing,
    const PointKey& key, int index)
{
    /// BORROW: result of `HashMap::get`; valid in this function; never deleted here.
    ArrayList<int>* valuesRef = outgoing.get(key);
    if (valuesRef == 0) {
        ArrayList<int> newValues;
        newValues.add(index);
        outgoing.put(key, newValues);
        return;
    }
    valuesRef->add(index);
}

/**
Cells of the ends of an edge, the same for both directions.
*/
class EdgeKey {
private:
    PointKey startKey;
    PointKey endKey;

public:
    // Only used by ArrayList
    EdgeKey() : startKey(), endKey() {}
    EdgeKey(const PointKey& a, const PointKey& b)
        : startKey(compareKeys(a, b) <= 0 ? a : b), endKey(compareKeys(a, b) <= 0 ? b : a) {}
    BOOLEAN equals(const EdgeKey& o) const { return startKey.equals(o.startKey) && endKey.equals(o.endKey); }

    long hashCode() const
    {
        unsigned long h = 17UL;
        h = 31UL * h + (unsigned long)startKey.hashCode();
        h = 31UL * h + (unsigned long)endKey.hashCode();
        return vsdkJavaInt(h);
    }
};

/** Equality of two keys (see vsdkEquals in Objects.h) */
inline BOOLEAN
vsdkEquals(const EdgeKey& a, const EdgeKey& b)
{
    return a.equals(b);
}

/** Hash of a key (see vsdkHashCode in Objects.h) */
inline long
vsdkHashCode(const EdgeKey& value)
{
    return value.hashCode();
}

class Segment2D {
private:
    Vertex2D start;
    Vertex2D end;

public:
    // Only used by ArrayList
    Segment2D() : start(), end() {}
    Segment2D(const Vertex2D& startIn, const Vertex2D& endIn) : start(startIn), end(endIn) {}

    const Vertex2D& getStart() const { return start; }
    const Vertex2D& getEnd() const { return end; }
};

class SplitPoint {
private:
    double segmentParameter;
    Vertex2D point;

public:
    // Only used by ArrayList
    SplitPoint() : segmentParameter(0.0), point() {}
    SplitPoint(double segmentParameterIn, const Vertex2D& pointIn) : segmentParameter(segmentParameterIn), point(pointIn) {}
    BOOLEAN operator<(const SplitPoint& o) const { return segmentParameter < o.segmentParameter; }

    double getSegmentParameter() const { return segmentParameter; }
    const Vertex2D& getPoint() const { return point; }
};

static void sortSplitPoints(ArrayList<SplitPoint>& values)
{
    for (size_t i = 1; i < (size_t)values.size(); ++i) {
        SplitPoint key = values.get(i);
        size_t j = i;
        while (j > 0 && key < values.get(j - 1)) {
            values.get(j) = values.get(j - 1);
            --j;
        }
        values.get(j) = key;
    }
}

class DirectedEdge {
private:
    Vertex2D start;
    Vertex2D end;

public:
    // Only used by ArrayList
    DirectedEdge() : start(), end() {}
    DirectedEdge(const Vertex2D& s, const Vertex2D& e) : start(s), end(e) {}

    const Vertex2D& getStart() const { return start; }
    const Vertex2D& getEnd() const { return end; }
};

static double parameterOnSegment(const Segment2D& seg, const Vertex2D& p, double epsilon)
{
    double dx = seg.getEnd().getX() - seg.getStart().getX();
    double dy = seg.getEnd().getY() - seg.getStart().getY();
    double len2 = dx * dx + dy * dy;
    if (len2 <= epsilon * epsilon) return -1.0;
    double t = ((p.getX() - seg.getStart().getX()) * dx + (p.getY() - seg.getStart().getY()) * dy) / len2;
    if (t < -epsilon || t > 1.0 + epsilon) return -1.0;
    if (t < 0.0) t = 0.0;
    else if (t > 1.0) t = 1.0;
    double projx = seg.getStart().getX() + t * dx;
    double projy = seg.getStart().getY() + t * dy;
    double dist2 = (p.getX() - projx) * (p.getX() - projx) + (p.getY() - projy) * (p.getY() - projy);
    if (dist2 > epsilon * epsilon) return -1.0;
    return t;
}

static void maybeAddPointOnSegment(const Segment2D& seg, const Vertex2D& p, double epsilon, ArrayList<SplitPoint>& out)
{
    double t = parameterOnSegment(seg, p, epsilon);
    if (t < -0.5) return;
    out.add(SplitPoint(t, copyVertex(p)));
}

static ArrayList<SplitPoint> dedupSplitPoints(const ArrayList<SplitPoint>& in, double epsilon)
{
    ArrayList<SplitPoint> out;
    for (size_t i = 0; i < (size_t)in.size(); ++i) {
        const SplitPoint& cur = in.get(i);
        if (out.size() == 0
            || fabs(out.get(out.size() - 1).getSegmentParameter() - cur.getSegmentParameter()) > epsilon
            || !samePoint(out.get(out.size() - 1).getPoint(), cur.getPoint(), epsilon)) {
            out.add(cur);
        }
    }
    return out;
}

/**
Gives the pieces of the segments, without repeated ones, and for each one the
times it is used in its direction minus the times in the opposite one.
*/
static void splitAndAccumulateSegments(
    const ArrayList<Segment2D>& segments, double epsilon,
    ArrayList<DirectedEdge>& edges, ArrayList<int>& balances)
{
    HashMap<EdgeKey, int> positions;
    for (size_t i = 0; i < (size_t)segments.size(); ++i) {
        const Segment2D& seg = segments.get(i);
        ArrayList<SplitPoint> splitPoints;
        splitPoints.add(SplitPoint(0.0, seg.getStart()));
        splitPoints.add(SplitPoint(1.0, seg.getEnd()));
        size_t j;
        for (j = 0; j < (size_t)segments.size(); ++j) {
            maybeAddPointOnSegment(seg, segments.get(j).getStart(), epsilon, splitPoints);
            maybeAddPointOnSegment(seg, segments.get(j).getEnd(), epsilon, splitPoints);
        }
        sortSplitPoints(splitPoints);
        ArrayList<SplitPoint> dedup = dedupSplitPoints(splitPoints, epsilon);
        for (j = 0; j + 1 < (size_t)dedup.size(); ++j) {
            const Vertex2D& p0 = dedup.get(j).getPoint();
            const Vertex2D& p1 = dedup.get(j + 1).getPoint();
            if (samePoint(p0, p1, epsilon)) continue;
            const PointKey key0(p0, epsilon);
            const PointKey key1(p1, epsilon);
            const EdgeKey key(key0, key1);
            /// BORROW: result of `HashMap::get`; valid in this function; never deleted here.
            const int *positionRef = positions.get(key);
            if (positionRef == 0) {
                positions.put(key, (int)edges.size());
                edges.add(DirectedEdge(p0, p1));
                balances.add(1);
            }
            else if (samePoint(edges.get(*positionRef).getStart(), p0, epsilon)) {
                balances.get(*positionRef) += 1;
            }
            else {
                balances.get(*positionRef) -= 1;
            }
        }
    }
    // In the order of Java, which goes through the entries of the map
    const ArrayList<int> order = positions.values();
    const ArrayList<DirectedEdge> foundEdges = edges;
    const ArrayList<int> foundBalances = balances;
    for (long k = 0; k < order.size(); ++k) {
        edges.set(k, foundEdges.get(order.get(k)));
        balances.set(k, foundBalances.get(order.get(k)));
    }
}

static int chooseNextEdge(
    const ArrayList<DirectedEdge>& edges, const ArrayList<int>& candidates,
    const ArrayList<int>& used, double prevDx, double prevDy)
{
    int selected = -1;
    double bestAngle = 1e308;
    for (size_t i = 0; i < (size_t)candidates.size(); ++i) {
        int idx = candidates.get(i);
        if (containsIndex(used, idx)) continue;
        const DirectedEdge& e = edges.get(idx);
        double dx = e.getEnd().getX() - e.getStart().getX();
        double dy = e.getEnd().getY() - e.getStart().getY();
        double cross = prevDx * dy - prevDy * dx;
        double dot = prevDx * dx + prevDy * dy;
        double angle = atan2(cross, dot);
        if (angle <= 0.0) angle += 2.0 * M_PI;
        if (angle < bestAngle) {
            bestAngle = angle;
            selected = idx;
        }
    }
    return selected;
}

static ArrayList<Vertex2D> traceLoop(
    const ArrayList<DirectedEdge>& edges, int startEdgeIndex,
    const HashMap<PointKey, ArrayList<int> >& outgoing,
    ArrayList<int>& used, double epsilon)
{
    ArrayList<Vertex2D> loop;
    const DirectedEdge& startEdge = edges.get(startEdgeIndex);
    Vertex2D start = startEdge.getStart();
    Vertex2D current = startEdge.getEnd();
    double prevDx = startEdge.getEnd().getX() - startEdge.getStart().getX();
    double prevDy = startEdge.getEnd().getY() - startEdge.getStart().getY();
    int guard = ((int)(edges.size())) * 2 + 4;

    used.add(startEdgeIndex);
    loop.add(copyVertex(start));
    loop.add(copyVertex(current));

    while (!samePoint(current, start, epsilon) && guard > 0) {
        PointKey key(current, epsilon);
        int nextEdge = -1;
        /// BORROW: result of `HashMap::get`; valid in this function; never deleted here.
        const ArrayList<int>* candidatesRef = outgoing.get(key);
        if (candidatesRef != 0) {
            nextEdge = chooseNextEdge(edges, *candidatesRef, used, prevDx, prevDy);
        }
        if (nextEdge < 0) break;
        used.add(nextEdge);
        const DirectedEdge& e = edges.get(nextEdge);
        prevDx = e.getEnd().getX() - e.getStart().getX();
        prevDy = e.getEnd().getY() - e.getStart().getY();
        current = e.getEnd();
        if (!samePoint(current, start, epsilon)) {
            loop.add(copyVertex(current));
        }
        guard--;
    }
    if (loop.size() > 1 && samePoint(loop.get(0), loop.get(loop.size() - 1), epsilon)) {
        loop.remove(loop.size() - 1);
    }
    return loop;
}

static ArrayList< ArrayList<Vertex2D> > extractLoopsFromBoundaryEdges(
    const ArrayList<DirectedEdge>& edges, double epsilon)
{
    HashMap<PointKey, ArrayList<int> > outgoing;
    ArrayList<int> used;
    ArrayList< ArrayList<Vertex2D> > loops;
    size_t i;
    for (i = 0; i < (size_t)edges.size(); ++i) {
        PointKey key(edges.get(i).getStart(), epsilon);
        addOutgoingIndex(outgoing, key, ((int)(i)));
    }
    for (i = 0; i < (size_t)edges.size(); ++i) {
        if (containsIndex(used, ((int)(i)))) continue;
        ArrayList<Vertex2D> loop = traceLoop(edges, ((int)(i)), outgoing, used, epsilon);
        if (loop.size() >= 3) loops.add(loop);
    }
    return loops;
}

static ArrayList< ArrayList<Vertex2D> > weldInternalEdges(
    const ArrayList< ArrayList<Vertex2D> >& contours, double epsilon)
{
    ArrayList<Segment2D> segments;
    size_t i;
    for (i = 0; i < (size_t)contours.size(); ++i) {
        const ArrayList<Vertex2D>& contour = contours.get(i);
        for (size_t j = 0; j < (size_t)contour.size(); ++j) {
            const Vertex2D& a = contour.get(j);
            const Vertex2D& b = contour.get((j + 1) % contour.size());
            if (samePoint(a, b, epsilon)) continue;
            segments.add(Segment2D(copyVertex(a), copyVertex(b)));
        }
    }
    if (segments.size() == 0) return contours;

    ArrayList<DirectedEdge> edges;
    ArrayList<int> balances;
    splitAndAccumulateSegments(segments, epsilon, edges, balances);

    ArrayList<DirectedEdge> boundaryEdges;
    for (i = 0; i < (size_t)edges.size(); ++i) {
        const DirectedEdge& edge = edges.get(i);
        if (balances.get(i) > 0) boundaryEdges.add(edge);
        else if (balances.get(i) < 0) boundaryEdges.add(DirectedEdge(edge.getEnd(), edge.getStart()));
    }
    if (boundaryEdges.size() == 0) return ArrayList< ArrayList<Vertex2D> >();
    return extractLoopsFromBoundaryEdges(boundaryEdges, epsilon);
}

void PolygonTopologicalMerger::mergeInPlace(Polygon2D* polygonRef) { mergeInPlace(polygonRef, 1E-9); }

void PolygonTopologicalMerger::mergeInPlace(Polygon2D* polygonRef, double epsilon)
{
    if (polygonRef == 0) return;
    ArrayList< ArrayList<Vertex2D> > canonicalContours;

    long i;
    for (i = 0; i < polygonRef->getLoops().size(); ++i) {
        /// BORROW: element of a list; valid in this function; never deleted here.
        _Polygon2DContour* contourRef = polygonRef->getLoops().get(i);
        ArrayList<Vertex2D> normalized = normalizeContour(contourRef, epsilon);
        if (normalized.size() < 3) continue;

        BOOLEAN duplicate = FALSE;
        for (size_t j = 0; j < (size_t)canonicalContours.size(); ++j) {
            if (areEquivalentContours(canonicalContours.get(j), normalized, epsilon)) {
                duplicate = TRUE;
                break;
            }
        }
        if (!duplicate) canonicalContours.add(normalized);
    }

    canonicalContours = weldInternalEdges(canonicalContours, epsilon);

    for (i = 0; i < polygonRef->getLoops().size(); ++i) {
        delete polygonRef->getLoops().get(i);
    }
    polygonRef->getLoops().clear();

    for (i = 0; i < canonicalContours.size(); ++i) {
        polygonRef->nextLoop();
        const ArrayList<Vertex2D>& contour = canonicalContours.get(i);
        for (size_t j = 0; j < (size_t)contour.size(); ++j) {
            const Vertex2D& v = contour.get(j);
            polygonRef->addVertex(v.getX(), v.getY(), v.getColor().r(), v.getColor().g(), v.getColor().b());
        }
    }

    if (polygonRef->getLoops().size() == 0) polygonRef->nextLoop();
}
