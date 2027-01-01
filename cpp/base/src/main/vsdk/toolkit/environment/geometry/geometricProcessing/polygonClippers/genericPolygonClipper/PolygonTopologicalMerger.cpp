#include <cmath>
#include <cstddef>
#include <cstdint>

#include "java/util/ArrayList.txx"
#include "java/util/HashMap.h"
#include "vsdk/toolkit/environment/geometry/surface/polygon/_Polygon2DContour.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonClippers/genericPolygonClipper/PolygonTopologicalMerger.h"
static Vertex2D copyVertex(const Vertex2D& v)
{
    return Vertex2D(v.getX(), v.getY(), v.getColor().r(), v.getColor().g(), v.getColor().b());
}

static bool samePoint(const Vertex2D& a, const Vertex2D& b, double epsilon)
{
    return std::fabs(a.getX() - b.getX()) <= epsilon && std::fabs(a.getY() - b.getY()) <= epsilon;
}

static bool areCollinear(const Vertex2D& a, const Vertex2D& b, const Vertex2D& c, double epsilon)
{
    double abx = b.getX() - a.getX();
    double aby = b.getY() - a.getY();
    double bcx = c.getX() - b.getX();
    double bcy = c.getY() - b.getY();
    double cross = abx * bcy - aby * bcx;
    return std::fabs(cross) <= epsilon;
}

/// BORROW: `contourRef`: valid during the call; never deleted here.
static java::ArrayList<Vertex2D> normalizeContour(_Polygon2DContour* contourRef, double epsilon)
{
    java::ArrayList<Vertex2D> withoutDuplicates;
    java::ArrayList<Vertex2D> simplified;
    for (long int i = 0; i < contourRef->getVertices().size(); ++i) {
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
    for (size_t i = 0; i < static_cast<size_t>(withoutDuplicates.size()); ++i) {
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

static bool areEquivalentContours(const java::ArrayList<Vertex2D>& a, const java::ArrayList<Vertex2D>& b, double epsilon)
{
    if (a.size() != b.size()) return false;
    int n = static_cast<int>(a.size());
    if (n == 0) return true;
    for (int start = 0; start < n; ++start) {
        if (!samePoint(a.get(0), b.get(start), epsilon)) continue;
        bool forward = true;
        for (int i = 0; i < n; ++i) {
            if (!samePoint(a.get(i), b.get((start + i) % n), epsilon)) {
                forward = false;
                break;
            }
        }
        if (forward) return true;
    }
    return false;
}

class PointKey {
private:
    long long quantizedX;
    long long quantizedY;

public:
    explicit PointKey(const Vertex2D& p, double epsilon)
        : quantizedX(static_cast<long long>(std::llround(p.getX() / epsilon))),
          quantizedY(static_cast<long long>(std::llround(p.getY() / epsilon))) {}
    bool equals(const PointKey& o) const { return quantizedX == o.quantizedX && quantizedY == o.quantizedY; }

    int hashCode() const
    {
        unsigned int h = 17;
        h = 31 * h + static_cast<unsigned int>(java::Objects::hashCode(quantizedX));
        h = 31 * h + static_cast<unsigned int>(java::Objects::hashCode(quantizedY));
        return static_cast<int>(h);
    }

    long long getQuantizedX() const { return quantizedX; }
    long long getQuantizedY() const { return quantizedY; }
};

static int compareKeys(const PointKey& a, const PointKey& b)
{
    if (a.getQuantizedX() < b.getQuantizedX()) return -1;
    if (a.getQuantizedX() > b.getQuantizedX()) return 1;
    if (a.getQuantizedY() < b.getQuantizedY()) return -1;
    if (a.getQuantizedY() > b.getQuantizedY()) return 1;
    return 0;
}

static bool containsIndex(const java::ArrayList<int>& values, int value)
{
    for (long int i = 0; i < values.size(); ++i) {
        if (values.get(i) == value) {
            return true;
        }
    }
    return false;
}

static void addOutgoingIndex(
    java::HashMap<PointKey, java::ArrayList<int> >& outgoing,
    const PointKey& key, int index)
{
    /// BORROW: result of `HashMap::get`; valid in this function; never deleted here.
    java::ArrayList<int>* valuesRef = outgoing.get(key);
    if (valuesRef == 0) {
        java::ArrayList<int> newValues;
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
    EdgeKey(const PointKey& a, const PointKey& b)
        : startKey(compareKeys(a, b) <= 0 ? a : b), endKey(compareKeys(a, b) <= 0 ? b : a) {}
    bool equals(const EdgeKey& o) const { return startKey.equals(o.startKey) && endKey.equals(o.endKey); }

    int hashCode() const
    {
        unsigned int h = 17;
        h = 31 * h + static_cast<unsigned int>(startKey.hashCode());
        h = 31 * h + static_cast<unsigned int>(endKey.hashCode());
        return static_cast<int>(h);
    }
};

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
    bool operator<(const SplitPoint& o) const { return segmentParameter < o.segmentParameter; }

    double getSegmentParameter() const { return segmentParameter; }
    const Vertex2D& getPoint() const { return point; }
};

static void sortSplitPoints(java::ArrayList<SplitPoint>& values)
{
    for (size_t i = 1; i < static_cast<size_t>(values.size()); ++i) {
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

static void maybeAddPointOnSegment(const Segment2D& seg, const Vertex2D& p, double epsilon, java::ArrayList<SplitPoint>& out)
{
    double t = parameterOnSegment(seg, p, epsilon);
    if (t < -0.5) return;
    out.add(SplitPoint(t, copyVertex(p)));
}

static java::ArrayList<SplitPoint> dedupSplitPoints(const java::ArrayList<SplitPoint>& in, double epsilon)
{
    java::ArrayList<SplitPoint> out;
    for (size_t i = 0; i < static_cast<size_t>(in.size()); ++i) {
        const SplitPoint& cur = in.get(i);
        if (out.size() == 0
            || std::fabs(out.get(out.size() - 1).getSegmentParameter() - cur.getSegmentParameter()) > epsilon
            || !samePoint(out.get(out.size() - 1).getPoint(), cur.getPoint(), epsilon)) {
            out.add(cur);
        }
    }
    return out;
}

class MergerVertexIndex {
private:
    double x;
    double y;
    long order;

public:
    double getX() const { return x; }
    void setX(double value) { x = value; }
    double getY() const { return y; }
    void setY(double value) { y = value; }
    long getOrder() const { return order; }
    void setOrder(long value) { order = value; }
};

/// BORROW: `valuesRef`, `scratchRef`: valid during the call; never deleted here.
static void sortMergerVertices(MergerVertexIndex* valuesRef, MergerVertexIndex* scratchRef, long begin, long end)
{
    if (end - begin < 2) return;
    const long middle = begin + (end - begin) / 2;
    sortMergerVertices(valuesRef, scratchRef, begin, middle);
    sortMergerVertices(valuesRef, scratchRef, middle, end);
    long a = begin, b = middle;
    for (long i = begin; i < end; ++i) {
        if (b == end || (a < middle && valuesRef[a].getX() <= valuesRef[b].getX())) scratchRef[i] = valuesRef[a++];
        else scratchRef[i] = valuesRef[b++];
    }
    for (long i = begin; i < end; ++i) valuesRef[i] = scratchRef[i];
}

/// BORROW: `valuesRef`, `scratchRef`: valid during the call; never deleted here.
static void sortMergerOrders(long* valuesRef, long* scratchRef, long begin, long end)
{
    if (end - begin < 2) return;
    const long middle = begin + (end - begin) / 2;
    sortMergerOrders(valuesRef, scratchRef, begin, middle);
    sortMergerOrders(valuesRef, scratchRef, middle, end);
    long a = begin, b = middle;
    for (long i = begin; i < end; ++i) {
        if (b == end || (a < middle && valuesRef[a] <= valuesRef[b])) scratchRef[i] = valuesRef[a++];
        else scratchRef[i] = valuesRef[b++];
    }
    for (long i = begin; i < end; ++i) valuesRef[i] = scratchRef[i];
}

/**
Gives the pieces of the segments, without repeated ones, and for each one the
times it is used in its direction minus the times in the opposite one.
*/
static void splitAndAccumulateSegments(
    const java::ArrayList<Segment2D>& segments, double epsilon,
    java::ArrayList<DirectedEdge>& edges, java::ArrayList<int>& balances)
{
    java::HashMap<EdgeKey, int> positions;
    const long vertexCount = 2 * segments.size();
    /// OWN: deleted in this function.
    MergerVertexIndex* vertices = new MergerVertexIndex[vertexCount];
    /// OWN: deleted in this function.
    MergerVertexIndex* scratch = new MergerVertexIndex[vertexCount];
    /// OWN: deleted in this function.
    long* candidates = new long[vertexCount];
    /// OWN: deleted in this function.
    long* candidateScratch = new long[vertexCount];
    for (long i = 0; i < vertexCount; ++i) {
        const Vertex2D& p = i % 2 == 0 ? segments.get(i / 2).getStart() : segments.get(i / 2).getEnd();
        vertices[i].setX(p.getX());
        vertices[i].setY(p.getY());
        vertices[i].setOrder(i);
    }
    sortMergerVertices(vertices, scratch, 0, vertexCount);
    for (size_t i = 0; i < static_cast<size_t>(segments.size()); ++i) {
        const Segment2D& seg = segments.get(i);
        java::ArrayList<SplitPoint> splitPoints;
        splitPoints.add(SplitPoint(0.0, seg.getStart()));
        splitPoints.add(SplitPoint(1.0, seg.getEnd()));
        const double minX = (seg.getStart().getX() < seg.getEnd().getX() ? seg.getStart().getX() : seg.getEnd().getX()) - epsilon;
        const double maxX = (seg.getStart().getX() > seg.getEnd().getX() ? seg.getStart().getX() : seg.getEnd().getX()) + epsilon;
        const double minY = (seg.getStart().getY() < seg.getEnd().getY() ? seg.getStart().getY() : seg.getEnd().getY()) - epsilon;
        const double maxY = (seg.getStart().getY() > seg.getEnd().getY() ? seg.getStart().getY() : seg.getEnd().getY()) + epsilon;
        long low = 0, high = vertexCount;
        while (low < high) {
            const long middle = low + (high - low) / 2;
            if (vertices[middle].getX() < minX) low = middle + 1;
            else high = middle;
        }
        long candidateCount = 0;
        for (long j = low; j < vertexCount && vertices[j].getX() <= maxX; ++j) {
            if (vertices[j].getY() >= minY && vertices[j].getY() <= maxY) candidates[candidateCount++] = vertices[j].getOrder();
        }
        // Keep the original order for equal split parameters and coordinates.
        sortMergerOrders(candidates, candidateScratch, 0, candidateCount);
        for (long j = 0; j < candidateCount; ++j) {
            const long order = candidates[j];
            const Segment2D& source = segments.get(order / 2);
            maybeAddPointOnSegment(seg, order % 2 == 0 ? source.getStart() : source.getEnd(), epsilon, splitPoints);
        }
        sortSplitPoints(splitPoints);
        java::ArrayList<SplitPoint> dedup = dedupSplitPoints(splitPoints, epsilon);
        for (size_t j = 0; j + 1 < static_cast<size_t>(dedup.size()); ++j) {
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
    const java::ArrayList<int> order = positions.values();
    const java::ArrayList<DirectedEdge> foundEdges = edges;
    const java::ArrayList<int> foundBalances = balances;
    for (long i = 0; i < order.size(); ++i) {
        edges.set(i, foundEdges.get(order.get(i)));
        balances.set(i, foundBalances.get(order.get(i)));
    }
    delete[] candidateScratch;
    delete[] candidates;
    delete[] scratch;
    delete[] vertices;
}

static int chooseNextEdge(
    const java::ArrayList<DirectedEdge>& edges, const java::ArrayList<int>& candidates,
    const java::ArrayList<int>& used, double prevDx, double prevDy)
{
    int selected = -1;
    double bestAngle = 1e308;
    for (size_t i = 0; i < static_cast<size_t>(candidates.size()); ++i) {
        int idx = candidates.get(i);
        if (containsIndex(used, idx)) continue;
        const DirectedEdge& e = edges.get(idx);
        double dx = e.getEnd().getX() - e.getStart().getX();
        double dy = e.getEnd().getY() - e.getStart().getY();
        double cross = prevDx * dy - prevDy * dx;
        double dot = prevDx * dx + prevDy * dy;
        double angle = std::atan2(cross, dot);
        if (angle <= 0.0) angle += 2.0 * M_PI;
        if (angle < bestAngle) {
            bestAngle = angle;
            selected = idx;
        }
    }
    return selected;
}

static java::ArrayList<Vertex2D> traceLoop(
    const java::ArrayList<DirectedEdge>& edges, int startEdgeIndex,
    const java::HashMap<PointKey, java::ArrayList<int> >& outgoing,
    java::ArrayList<int>& used, double epsilon)
{
    java::ArrayList<Vertex2D> loop;
    const DirectedEdge& startEdge = edges.get(startEdgeIndex);
    Vertex2D start = startEdge.getStart();
    Vertex2D current = startEdge.getEnd();
    double prevDx = startEdge.getEnd().getX() - startEdge.getStart().getX();
    double prevDy = startEdge.getEnd().getY() - startEdge.getStart().getY();
    int guard = static_cast<int>(edges.size()) * 2 + 4;

    used.add(startEdgeIndex);
    loop.add(copyVertex(start));
    loop.add(copyVertex(current));

    while (!samePoint(current, start, epsilon) && guard > 0) {
        PointKey key(current, epsilon);
        int nextEdge = -1;
        /// BORROW: result of `HashMap::get`; valid in this function; never deleted here.
        const java::ArrayList<int>* candidatesRef = outgoing.get(key);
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

static java::ArrayList< java::ArrayList<Vertex2D> > extractLoopsFromBoundaryEdges(
    const java::ArrayList<DirectedEdge>& edges, double epsilon)
{
    java::HashMap<PointKey, java::ArrayList<int> > outgoing;
    java::ArrayList<int> used;
    java::ArrayList< java::ArrayList<Vertex2D> > loops;
    for (size_t i = 0; i < static_cast<size_t>(edges.size()); ++i) {
        PointKey key(edges.get(i).getStart(), epsilon);
        addOutgoingIndex(outgoing, key, static_cast<int>(i));
    }
    for (size_t i = 0; i < static_cast<size_t>(edges.size()); ++i) {
        if (containsIndex(used, static_cast<int>(i))) continue;
        java::ArrayList<Vertex2D> loop = traceLoop(edges, static_cast<int>(i), outgoing, used, epsilon);
        if (loop.size() >= 3) loops.add(loop);
    }
    return loops;
}

static java::ArrayList< java::ArrayList<Vertex2D> > weldInternalEdges(
    const java::ArrayList< java::ArrayList<Vertex2D> >& contours, double epsilon)
{
    java::ArrayList<Segment2D> segments;
    for (size_t i = 0; i < static_cast<size_t>(contours.size()); ++i) {
        const java::ArrayList<Vertex2D>& contour = contours.get(i);
        for (size_t j = 0; j < static_cast<size_t>(contour.size()); ++j) {
            const Vertex2D& a = contour.get(j);
            const Vertex2D& b = contour.get((j + 1) % contour.size());
            if (samePoint(a, b, epsilon)) continue;
            segments.add(Segment2D(copyVertex(a), copyVertex(b)));
        }
    }
    if (segments.size() == 0) return contours;

    java::ArrayList<DirectedEdge> edges;
    java::ArrayList<int> balances;
    splitAndAccumulateSegments(segments, epsilon, edges, balances);

    java::ArrayList<DirectedEdge> boundaryEdges;
    for (long int i = 0; i < edges.size(); ++i) {
        const DirectedEdge& edge = edges.get(i);
        if (balances.get(i) > 0) boundaryEdges.add(edge);
        else if (balances.get(i) < 0) boundaryEdges.add(DirectedEdge(edge.getEnd(), edge.getStart()));
    }
    if (boundaryEdges.size() == 0) return java::ArrayList< java::ArrayList<Vertex2D> >();
    return extractLoopsFromBoundaryEdges(boundaryEdges, epsilon);
}

void PolygonTopologicalMerger::mergeInPlace(Polygon2D* polygonRef) { mergeInPlace(polygonRef, 1E-9); }

void PolygonTopologicalMerger::mergeInPlace(Polygon2D* polygonRef, double epsilon)
{
    if (polygonRef == 0) return;
    java::ArrayList< java::ArrayList<Vertex2D> > canonicalContours;
    java::HashMap<long long, java::ArrayList<int> > contourBins;
    java::ArrayList<int> unindexedContours;

    for (long int i = 0; i < polygonRef->getLoops().size(); ++i) {
        /// BORROW: element of a list; valid in this function; never deleted here.
        _Polygon2DContour* contourRef = polygonRef->getLoops().get(i);
        java::ArrayList<Vertex2D> normalized = normalizeContour(contourRef, epsilon);
        if (normalized.size() < 3) continue;

        double minX = normalized.get(0).getX();
        for (long j = 1; j < normalized.size(); ++j) {
            if (normalized.get(j).getX() < minX) minX = normalized.get(j).getX();
        }
        const double cell = epsilon > 0 ? minX / epsilon : 0;
        // Outside this range floating-point bin numbers can no longer resolve
        // adjacent cells reliably. Compare those contours without an index.
        const bool indexed = epsilon > 0 && cell > -1.0e15 && cell < 1.0e15;
        const long long bin = indexed ? static_cast<long long>(std::floor(cell)) : 0;
        bool duplicate = false;
        if (indexed) {
            for (int offset = -2; offset <= 2 && !duplicate; ++offset) {
                /// BORROW: result of `HashMap::get`; valid in this function; never deleted here.
                const java::ArrayList<int>* indicesRef = contourBins.get(bin + offset);
                if (!indicesRef) continue;
                for (long j = 0; j < indicesRef->size(); ++j) {
                    if (areEquivalentContours(canonicalContours.get(indicesRef->get(j)), normalized, epsilon)) {
                        duplicate = true;
                        break;
                    }
                }
            }
            for (long j = 0; j < unindexedContours.size() && !duplicate; ++j) {
                duplicate = areEquivalentContours(canonicalContours.get(unindexedContours.get(j)), normalized, epsilon);
            }
        }
        else {
            for (long j = 0; j < canonicalContours.size() && !duplicate; ++j) {
                duplicate = areEquivalentContours(canonicalContours.get(j), normalized, epsilon);
            }
        }
        if (!duplicate) {
            const int index = static_cast<int>(canonicalContours.size());
            canonicalContours.add(normalized);
            if (indexed) {
                /// BORROW: result of `HashMap::get`; valid in this function; never deleted here.
                java::ArrayList<int>* indicesRef = contourBins.get(bin);
                if (indicesRef) indicesRef->add(index);
                else {
                    java::ArrayList<int> values;
                    values.add(index);
                    contourBins.put(bin, values);
                }
            }
            else unindexedContours.add(index);
        }
    }

    canonicalContours = weldInternalEdges(canonicalContours, epsilon);

    for (long int i = 0; i < polygonRef->getLoops().size(); ++i) {
        delete polygonRef->getLoops().get(i);
    }
    polygonRef->getLoops().clear();

    for (size_t i = 0; i < static_cast<size_t>(canonicalContours.size()); ++i) {
        polygonRef->nextLoop();
        const java::ArrayList<Vertex2D>& contour = canonicalContours.get(i);
        for (size_t j = 0; j < static_cast<size_t>(contour.size()); ++j) {
            const Vertex2D& v = contour.get(j);
            polygonRef->addVertex(v.getX(), v.getY(), v.getColor().r(), v.getColor().g(), v.getColor().b());
        }
    }

    if (polygonRef->getLoops().size() == 0) polygonRef->nextLoop();
}
