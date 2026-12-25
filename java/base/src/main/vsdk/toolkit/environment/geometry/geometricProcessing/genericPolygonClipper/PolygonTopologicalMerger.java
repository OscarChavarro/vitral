package vsdk.toolkit.environment.geometry.geometricProcessing.polygonClipper;

import java.util.ArrayList;
import java.util.Collections;
import java.util.HashMap;
import java.util.HashSet;
import java.util.List;
import java.util.Map;
import java.util.Set;
import vsdk.toolkit.environment.geometry.element.Vertex2D;
import vsdk.toolkit.environment.geometry.surface.polygon.Polygon2D;
import vsdk.toolkit.environment.geometry.surface.polygon._Polygon2DContour;

/**
 * Post-processes polygon boolean outputs to reduce topological redundancy.
 *
 * This merger performs lightweight canonicalization:
 * - drops empty contours
 * - removes consecutive duplicate vertices
 * - removes collinear vertices
 * - removes duplicated contours (cyclic, with the same orientation: the
 *   opposite one is a hole, and cancels its filling)
 * - welds contours with edges in common
 */
public class PolygonTopologicalMerger
{
    private static final double DEFAULT_EPSILON = 1E-9;

    public void mergeInPlace(Polygon2D polygon)
    {
        mergeInPlace(polygon, DEFAULT_EPSILON);
    }

    public void mergeInPlace(Polygon2D polygon, double epsilon)
    {
        int i;
        int j;
        int offset;
        List<List<Vertex2D>> canonicalContours;
        Map<Long, List<Integer>> contourBins;
        List<Integer> unindexedContours;
        Polygon2D merged;

        if ( polygon == null ) {
            return;
        }

        canonicalContours = new ArrayList<List<Vertex2D>>();
        contourBins = new HashMap<Long, List<Integer>>();
        unindexedContours = new ArrayList<Integer>();
        for ( i = 0; i < polygon.getLoops().size(); ++i ) {
            _Polygon2DContour contour = polygon.getLoops().get(i);
            List<Vertex2D> normalized = normalizeContour(contour, epsilon);
            if ( normalized.size() < 3 ) {
                continue;
            }

            double minX = normalized.get(0).getX();
            for ( j = 1; j < normalized.size(); ++j ) {
                if ( normalized.get(j).getX() < minX ) {
                    minX = normalized.get(j).getX();
                }
            }
            double cell = epsilon > 0 ? minX / epsilon : 0;
            // Outside this range floating-point bin numbers can no longer resolve
            // adjacent cells reliably. Compare those contours without an index.
            boolean indexed = epsilon > 0 && cell > -1.0e15 && cell < 1.0e15;
            long bin = indexed ? (long)Math.floor(cell) : 0;
            boolean duplicate = false;
            if ( indexed ) {
                for ( offset = -2; offset <= 2 && !duplicate; ++offset ) {
                    List<Integer> indices = contourBins.get(Long.valueOf(bin + offset));
                    if ( indices == null ) {
                        continue;
                    }
                    for ( j = 0; j < indices.size(); ++j ) {
                        if ( areEquivalentContours(canonicalContours.get(indices.get(j).intValue()), normalized, epsilon) ) {
                            duplicate = true;
                            break;
                        }
                    }
                }
                for ( j = 0; j < unindexedContours.size() && !duplicate; ++j ) {
                    duplicate = areEquivalentContours(canonicalContours.get(unindexedContours.get(j).intValue()), normalized, epsilon);
                }
            } else {
                for ( j = 0; j < canonicalContours.size() && !duplicate; ++j ) {
                    duplicate = areEquivalentContours(canonicalContours.get(j), normalized, epsilon);
                }
            }
            if ( !duplicate ) {
                int index = canonicalContours.size();
                canonicalContours.add(normalized);
                if ( indexed ) {
                    List<Integer> indices = contourBins.get(Long.valueOf(bin));
                    if ( indices != null ) {
                        indices.add(Integer.valueOf(index));
                    } else {
                        List<Integer> values = new ArrayList<Integer>();
                        values.add(Integer.valueOf(index));
                        contourBins.put(Long.valueOf(bin), values);
                    }
                } else {
                    unindexedContours.add(Integer.valueOf(index));
                }
            }
        }
        canonicalContours = weldInternalEdges(canonicalContours, epsilon);

        merged = new Polygon2D();
        merged.getLoops().clear();
        for ( i = 0; i < canonicalContours.size(); ++i ) {
            List<Vertex2D> contour = canonicalContours.get(i);
            merged.nextLoop();
            for ( Vertex2D v : contour ) {
                merged.addVertex(v.getX(), v.getY(), v.getColor().r(), v.getColor().g(), v.getColor().b());
            }
        }

        if ( merged.getLoops().isEmpty() ) {
            merged.nextLoop();
        }

        polygon.setLoops(merged.getLoops());
    }

    private static List<Vertex2D> normalizeContour(_Polygon2DContour contour,
        double epsilon)
    {
        int i;
        List<Vertex2D> input;
        List<Vertex2D> withoutDuplicates;
        List<Vertex2D> simplified;

        input = contour.getVertices();
        withoutDuplicates = new ArrayList<Vertex2D>();
        for ( i = 0; i < input.size(); ++i ) {
            Vertex2D v = input.get(i);
            if ( withoutDuplicates.isEmpty() ||
                 !samePoint(withoutDuplicates.get(withoutDuplicates.size() - 1), v, epsilon) ) {
                withoutDuplicates.add(copyVertex(v));
            }
        }

        if ( withoutDuplicates.size() > 1 &&
             samePoint(withoutDuplicates.get(0),
                 withoutDuplicates.get(withoutDuplicates.size() - 1), epsilon) ) {
            withoutDuplicates.remove(withoutDuplicates.size() - 1);
        }

        simplified = new ArrayList<Vertex2D>();
        for ( i = 0; i < withoutDuplicates.size(); ++i ) {
            Vertex2D prev = withoutDuplicates.get((i - 1 + withoutDuplicates.size()) %
                withoutDuplicates.size());
            Vertex2D cur = withoutDuplicates.get(i);
            Vertex2D next = withoutDuplicates.get((i + 1) % withoutDuplicates.size());
            if ( withoutDuplicates.size() >= 3 && areCollinear(prev, cur, next, epsilon) ) {
                continue;
            }
            simplified.add(copyVertex(cur));
        }

        return simplified;
    }

    private static boolean areEquivalentContours(List<Vertex2D> a,
        List<Vertex2D> b, double epsilon)
    {
        int n;
        int start;
        int i;

        if ( a.size() != b.size() ) {
            return false;
        }
        n = a.size();
        if ( n == 0 ) {
            return true;
        }

        for ( start = 0; start < n; ++start ) {
            if ( !samePoint(a.get(0), b.get(start), epsilon) ) {
                continue;
            }

            boolean forward = true;
            for ( i = 0; i < n; ++i ) {
                if ( !samePoint(a.get(i), b.get((start + i) % n), epsilon) ) {
                    forward = false;
                    break;
                }
            }
            if ( forward ) {
                return true;
            }
        }
        return false;
    }

    private static Vertex2D copyVertex(Vertex2D v)
    {
        return new Vertex2D(v.getX(), v.getY(), v.getColor().r(), v.getColor().g(), v.getColor().b());
    }

    private static boolean samePoint(Vertex2D a, Vertex2D b, double epsilon)
    {
        return Math.abs(a.getX() - b.getX()) <= epsilon && Math.abs(a.getY() - b.getY()) <= epsilon;
    }

    private static boolean areCollinear(Vertex2D a, Vertex2D b, Vertex2D c,
        double epsilon)
    {
        double abx = b.getX() - a.getX();
        double aby = b.getY() - a.getY();
        double bcx = c.getX() - b.getX();
        double bcy = c.getY() - b.getY();
        double cross = abx * bcy - aby * bcx;
        return Math.abs(cross) <= epsilon;
    }

    private static List<List<Vertex2D>> weldInternalEdges(
        List<List<Vertex2D>> contours, double epsilon)
    {
        int i;
        int j;
        List<Segment2D> segments;
        Map<EdgeKey, Integer> signedUsage;
        List<DirectedEdge> boundaryEdges;

        segments = new ArrayList<Segment2D>();
        for ( i = 0; i < contours.size(); ++i ) {
            List<Vertex2D> contour = contours.get(i);
            for ( j = 0; j < contour.size(); ++j ) {
                Vertex2D a = contour.get(j);
                Vertex2D b = contour.get((j + 1) % contour.size());
                if ( samePoint(a, b, epsilon) ) {
                    continue;
                }
                segments.add(new Segment2D(copyVertex(a), copyVertex(b)));
            }
        }
        if ( segments.isEmpty() ) {
            return contours;
        }

        signedUsage = new HashMap<EdgeKey, Integer>();
        splitAndAccumulateSegments(segments, epsilon, signedUsage);

        boundaryEdges = new ArrayList<DirectedEdge>();
        for ( Map.Entry<EdgeKey, Integer> e : signedUsage.entrySet() ) {
            int balance = e.getValue().intValue();
            if ( balance == 0 ) {
                continue;
            }
            if ( balance > 0 ) {
                boundaryEdges.add(new DirectedEdge(e.getKey().start, e.getKey().end));
            } else {
                boundaryEdges.add(new DirectedEdge(e.getKey().end, e.getKey().start));
            }
        }
        if ( boundaryEdges.isEmpty() ) {
            return new ArrayList<List<Vertex2D>>();
        }

        return extractLoopsFromBoundaryEdges(boundaryEdges, epsilon);
    }

    private static void splitAndAccumulateSegments(List<Segment2D> segments,
        double epsilon, Map<EdgeKey, Integer> signedUsage)
    {
        int i;
        int j;
        int vertexCount = 2 * segments.size();
        MergerVertexIndex vertices[] = new MergerVertexIndex[vertexCount];
        MergerVertexIndex scratch[] = new MergerVertexIndex[vertexCount];
        int candidates[] = new int[vertexCount];
        int candidateScratch[] = new int[vertexCount];
        for ( i = 0; i < vertexCount; ++i ) {
            Vertex2D p = i % 2 == 0 ? segments.get(i / 2).start : segments.get(i / 2).end;
            vertices[i] = new MergerVertexIndex(p.getX(), p.getY(), i);
        }
        sortMergerVertices(vertices, scratch, 0, vertexCount);
        for ( i = 0; i < segments.size(); ++i ) {
            Segment2D seg = segments.get(i);
            List<SplitPoint> splitPoints = new ArrayList<SplitPoint>();

            splitPoints.add(new SplitPoint(0.0, seg.start));
            splitPoints.add(new SplitPoint(1.0, seg.end));
            double minX = (seg.start.getX() < seg.end.getX() ? seg.start.getX() : seg.end.getX()) - epsilon;
            double maxX = (seg.start.getX() > seg.end.getX() ? seg.start.getX() : seg.end.getX()) + epsilon;
            double minY = (seg.start.getY() < seg.end.getY() ? seg.start.getY() : seg.end.getY()) - epsilon;
            double maxY = (seg.start.getY() > seg.end.getY() ? seg.start.getY() : seg.end.getY()) + epsilon;
            int low = 0;
            int high = vertexCount;
            while ( low < high ) {
                int middle = low + (high - low) / 2;
                if ( vertices[middle].x < minX ) {
                    low = middle + 1;
                } else {
                    high = middle;
                }
            }
            int candidateCount = 0;
            for ( j = low; j < vertexCount && vertices[j].x <= maxX; ++j ) {
                if ( vertices[j].y >= minY && vertices[j].y <= maxY ) {
                    candidates[candidateCount++] = vertices[j].order;
                }
            }
            // Keep the original order for equal split parameters and coordinates.
            sortMergerOrders(candidates, candidateScratch, 0, candidateCount);
            for ( j = 0; j < candidateCount; ++j ) {
                int order = candidates[j];
                Segment2D source = segments.get(order / 2);
                maybeAddPointOnSegment(seg, order % 2 == 0 ? source.start : source.end, epsilon, splitPoints);
            }

            Collections.sort(splitPoints);
            List<SplitPoint> dedup = dedupSplitPoints(splitPoints, epsilon);
            for ( j = 0; j + 1 < dedup.size(); ++j ) {
                Vertex2D p0 = dedup.get(j).point;
                Vertex2D p1 = dedup.get(j + 1).point;
                if ( samePoint(p0, p1, epsilon) ) {
                    continue;
                }
                EdgeKey key = new EdgeKey(p0, p1, epsilon);
                int delta = key.isForward(p0, epsilon) ? 1 : -1;
                Integer current = signedUsage.get(key);
                signedUsage.put(key, Integer.valueOf((current == null ? 0 : current.intValue()) + delta));
            }
        }
    }

    private static void sortMergerVertices(MergerVertexIndex values[],
        MergerVertexIndex scratch[], int begin, int end)
    {
        int i;
        if ( end - begin < 2 ) {
            return;
        }
        int middle = begin + (end - begin) / 2;
        sortMergerVertices(values, scratch, begin, middle);
        sortMergerVertices(values, scratch, middle, end);
        int a = begin;
        int b = middle;
        for ( i = begin; i < end; ++i ) {
            if ( b == end || (a < middle && values[a].x <= values[b].x) ) {
                scratch[i] = values[a++];
            } else {
                scratch[i] = values[b++];
            }
        }
        for ( i = begin; i < end; ++i ) {
            values[i] = scratch[i];
        }
    }

    private static void sortMergerOrders(int values[], int scratch[],
        int begin, int end)
    {
        int i;
        if ( end - begin < 2 ) {
            return;
        }
        int middle = begin + (end - begin) / 2;
        sortMergerOrders(values, scratch, begin, middle);
        sortMergerOrders(values, scratch, middle, end);
        int a = begin;
        int b = middle;
        for ( i = begin; i < end; ++i ) {
            if ( b == end || (a < middle && values[a] <= values[b]) ) {
                scratch[i] = values[a++];
            } else {
                scratch[i] = values[b++];
            }
        }
        for ( i = begin; i < end; ++i ) {
            values[i] = scratch[i];
        }
    }

    private static void maybeAddPointOnSegment(Segment2D seg, Vertex2D p,
        double epsilon, List<SplitPoint> out)
    {
        double t = parameterOnSegment(seg, p, epsilon);
        if ( t < -0.5 ) {
            return;
        }
        out.add(new SplitPoint(t, copyVertex(p)));
    }

    private static double parameterOnSegment(Segment2D seg, Vertex2D p,
        double epsilon)
    {
        double dx = seg.end.getX() - seg.start.getX();
        double dy = seg.end.getY() - seg.start.getY();
        double len2 = dx * dx + dy * dy;
        double t;
        double projx;
        double projy;
        double dist2;

        if ( len2 <= epsilon * epsilon ) {
            return -1.0;
        }
        t = ((p.getX() - seg.start.getX()) * dx + (p.getY() - seg.start.getY()) * dy) / len2;
        if ( t < -epsilon || t > 1.0 + epsilon ) {
            return -1.0;
        }
        if ( t < 0.0 ) {
            t = 0.0;
        } else if ( t > 1.0 ) {
            t = 1.0;
        }
        projx = seg.start.getX() + t * dx;
        projy = seg.start.getY() + t * dy;
        dist2 = (p.getX() - projx) * (p.getX() - projx) + (p.getY() - projy) * (p.getY() - projy);
        if ( dist2 > epsilon * epsilon ) {
            return -1.0;
        }
        return t;
    }

    private static List<SplitPoint> dedupSplitPoints(List<SplitPoint> in,
        double epsilon)
    {
        int i;
        List<SplitPoint> out = new ArrayList<SplitPoint>();
        for ( i = 0; i < in.size(); ++i ) {
            SplitPoint cur = in.get(i);
            if ( out.isEmpty() ||
                 Math.abs(out.get(out.size() - 1).segmentParameter - cur.segmentParameter) > epsilon ||
                 !samePoint(out.get(out.size() - 1).point, cur.point, epsilon) ) {
                out.add(cur);
            }
        }
        return out;
    }

    private static List<List<Vertex2D>> extractLoopsFromBoundaryEdges(
        List<DirectedEdge> edges, double epsilon)
    {
        int i;
        Map<PointKey, List<Integer>> outgoing = new HashMap<PointKey, List<Integer>>();
        Set<Integer> used = new HashSet<Integer>();
        List<List<Vertex2D>> loops = new ArrayList<List<Vertex2D>>();

        for ( i = 0; i < edges.size(); ++i ) {
            PointKey key = new PointKey(edges.get(i).start, epsilon);
            if ( !outgoing.containsKey(key) ) {
                outgoing.put(key, new ArrayList<Integer>());
            }
            outgoing.get(key).add(Integer.valueOf(i));
        }

        for ( i = 0; i < edges.size(); ++i ) {
            if ( used.contains(Integer.valueOf(i)) ) {
                continue;
            }
            List<Vertex2D> loop = traceLoop(edges, i, outgoing, used, epsilon);
            if ( loop.size() >= 3 ) {
                loops.add(loop);
            }
        }
        return loops;
    }

    private static List<Vertex2D> traceLoop(List<DirectedEdge> edges,
        int startEdgeIndex, Map<PointKey, List<Integer>> outgoing,
        Set<Integer> used, double epsilon)
    {
        List<Vertex2D> loop = new ArrayList<Vertex2D>();
        DirectedEdge startEdge = edges.get(startEdgeIndex);
        Vertex2D start = startEdge.start;
        Vertex2D current = startEdge.end;
        double prevDx = startEdge.end.getX() - startEdge.start.getX();
        double prevDy = startEdge.end.getY() - startEdge.start.getY();
        int guard = edges.size() * 2 + 4;
        int currentEdge = startEdgeIndex;

        used.add(Integer.valueOf(startEdgeIndex));
        loop.add(copyVertex(start));
        loop.add(copyVertex(current));

        while ( !samePoint(current, start, epsilon) && guard > 0 ) {
            PointKey key = new PointKey(current, epsilon);
            List<Integer> candidates = outgoing.get(key);
            int nextEdge = -1;
            if ( candidates != null ) {
                nextEdge = chooseNextEdge(edges, candidates, used, prevDx, prevDy);
            }
            if ( nextEdge < 0 ) {
                break;
            }
            used.add(Integer.valueOf(nextEdge));
            currentEdge = nextEdge;
            DirectedEdge e = edges.get(currentEdge);
            prevDx = e.end.getX() - e.start.getX();
            prevDy = e.end.getY() - e.start.getY();
            current = e.end;
            if ( !samePoint(current, start, epsilon) ) {
                loop.add(copyVertex(current));
            }
            guard--;
        }
        if ( loop.size() > 1 &&
             samePoint(loop.get(0), loop.get(loop.size() - 1), epsilon) ) {
            loop.remove(loop.size() - 1);
        }
        return loop;
    }

    private static int chooseNextEdge(List<DirectedEdge> edges,
        List<Integer> candidates, Set<Integer> used, double prevDx,
        double prevDy)
    {
        int i;
        int selected = -1;
        double bestAngle = Double.MAX_VALUE;

        for ( i = 0; i < candidates.size(); ++i ) {
            int idx = candidates.get(i).intValue();
            if ( used.contains(Integer.valueOf(idx)) ) {
                continue;
            }
            DirectedEdge e = edges.get(idx);
            double dx = e.end.getX() - e.start.getX();
            double dy = e.end.getY() - e.start.getY();
            double cross = prevDx * dy - prevDy * dx;
            double dot = prevDx * dx + prevDy * dy;
            double angle = Math.atan2(cross, dot);
            if ( angle <= 0.0 ) {
                angle += Math.PI * 2.0;
            }
            if ( angle < bestAngle ) {
                bestAngle = angle;
                selected = idx;
            }
        }
        return selected;
    }

    private static class Segment2D
    {
        final Vertex2D start;
        final Vertex2D end;

        Segment2D(Vertex2D a, Vertex2D b)
        {
            this.start = a;
            this.end = b;
        }
    }

    private static class MergerVertexIndex
    {
        final double x;
        final double y;
        final int order;

        MergerVertexIndex(double x, double y, int order)
        {
            this.x = x;
            this.y = y;
            this.order = order;
        }
    }

    private static class SplitPoint implements Comparable<SplitPoint>
    {
        final double segmentParameter;
        final Vertex2D point;

        SplitPoint(double t, Vertex2D p)
        {
            this.segmentParameter = t;
            this.point = p;
        }

        @Override
        public int compareTo(SplitPoint other)
        {
            return Double.compare(segmentParameter, other.segmentParameter);
        }
    }

    private static class DirectedEdge
    {
        final Vertex2D start;
        final Vertex2D end;

        DirectedEdge(Vertex2D start, Vertex2D end)
        {
            this.start = start;
            this.end = end;
        }
    }

    private static class PointKey
    {
        final long quantizedX;
        final long quantizedY;

        PointKey(Vertex2D p, double epsilon)
        {
            quantizedX = Math.round(p.getX() / epsilon);
            quantizedY = Math.round(p.getY() / epsilon);
        }

        @Override
        public int hashCode()
        {
            int h = 17;
            h = 31 * h + Long.hashCode(quantizedX);
            h = 31 * h + Long.hashCode(quantizedY);
            return h;
        }

        @Override
        public boolean equals(Object obj)
        {
            if ( this == obj ) {
                return true;
            }
            if ( !(obj instanceof PointKey) ) {
                return false;
            }
            PointKey other = (PointKey) obj;
            return quantizedX == other.quantizedX && quantizedY == other.quantizedY;
        }
    }

    private static class EdgeKey
    {
        final Vertex2D start;
        final Vertex2D end;
        final PointKey startKey;
        final PointKey endKey;

        EdgeKey(Vertex2D p0, Vertex2D p1, double epsilon)
        {
            PointKey k0 = new PointKey(p0, epsilon);
            PointKey k1 = new PointKey(p1, epsilon);
            if ( compareKeys(k0, k1) <= 0 ) {
                start = copyVertex(p0);
                end = copyVertex(p1);
                startKey = k0;
                endKey = k1;
            } else {
                start = copyVertex(p1);
                end = copyVertex(p0);
                startKey = k1;
                endKey = k0;
            }
        }

        boolean isForward(Vertex2D candidate, double epsilon)
        {
            return samePoint(start, candidate, epsilon);
        }

        @Override
        public int hashCode()
        {
            int h = 17;
            h = 31 * h + startKey.hashCode();
            h = 31 * h + endKey.hashCode();
            return h;
        }

        @Override
        public boolean equals(Object obj)
        {
            if ( this == obj ) {
                return true;
            }
            if ( !(obj instanceof EdgeKey) ) {
                return false;
            }
            EdgeKey other = (EdgeKey) obj;
            return startKey.equals(other.startKey) && endKey.equals(other.endKey);
        }

        private static int compareKeys(PointKey a, PointKey b)
        {
            if ( a.quantizedX < b.quantizedX ) {
                return -1;
            }
            if ( a.quantizedX > b.quantizedX ) {
                return 1;
            }
            if ( a.quantizedY < b.quantizedY ) {
                return -1;
            }
            if ( a.quantizedY > b.quantizedY ) {
                return 1;
            }
            return 0;
        }
    }
}
