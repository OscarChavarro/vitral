#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/surface/polygon/_Polygon2DContour.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonClippers/planarPolygonClipper/PlanarPolygonClipper.h"

double
PlanarPolygonClipper::cross(const Vector2Dd &a, const Vector2Dd &b) {
    return a.x() * b.y() - a.y() * b.x();
}

double
PlanarPolygonClipper::distanceToSegment(const Vector2Dd &p, const Vector2Dd &a, const Vector2Dd &b) {
    const Vector2Dd ab = b.subtract(a);
    const double lengthSquared = ab.lengthSquared();
    double t = 0.0;
    if ( lengthSquared > 0.0 ) {
        const Vector2Dd ap = p.subtract(a);
        t = (ap.x() * ab.x() + ap.y() * ab.y()) / lengthSquared;
        t = t < 0.0 ? 0.0 : (t > 1.0 ? 1.0 : t);
    }
    return p.subtract(a.add(ab.multiply(t))).length();
}

double
PlanarPolygonClipper::doubleSignedArea(const java::ArrayList<Vector2Dd> &polygon) {
    double area = 0.0;
    const long n = polygon.size();
    for ( long i = 0; i < n; i++ ) {
        area += cross(polygon.get(i), polygon.get((i + 1) % n));
    }
    return area;
}

void
PlanarPolygonClipper::makeCounterClockwise(java::ArrayList<Vector2Dd> *polygonRef) {
    if ( doubleSignedArea(*polygonRef) >= 0.0 ) {
        return;
    }
    const long n = polygonRef->size();
    for ( long i = 0; i < n / 2; i++ ) {
        const Vector2Dd t = polygonRef->get(i);
        polygonRef->set(i, polygonRef->get(n - 1 - i));
        polygonRef->set(n - 1 - i, t);
    }
}

bool
PlanarPolygonClipper::clipSegmentToConvex(
    const java::ArrayList<Vector2Dd> &convex,
    Vector2Dd *aRef,
    Vector2Dd *bRef,
    double tolerance)
{
    double tIn = 0.0;
    double tOut = 1.0;
    const Vector2Dd d = bRef->subtract(*aRef);
    const long n = convex.size();
    for ( long i = 0; i < n; i++ ) {
        const Vector2Dd &p = convex.get(i);
        const Vector2Dd edge = convex.get((i + 1) % n).subtract(p);
        const double edgeLength = edge.length();
        if ( edgeLength <= 0.0 ) {
            continue;
        }
        // Inside is on the left: cross(edge, x - p) >= -tolerance * |edge|
        const double f0 = cross(edge, aRef->subtract(p)) + tolerance * edgeLength;
        const double df = cross(edge, d);
        if ( df == 0.0 ) {
            if ( f0 < 0.0 ) {
                return false;
            }
            continue;
        }
        const double t = -f0 / df;
        if ( df > 0.0 ) {
            if ( t > tIn ) {
                tIn = t;
            }
        } else if ( t < tOut ) {
            tOut = t;
        }
        if ( tIn > tOut ) {
            return false;
        }
    }
    const Vector2Dd start = aRef->add(d.multiply(tIn));
    const Vector2Dd end = aRef->add(d.multiply(tOut));
    *aRef = start;
    *bRef = end;
    return true;
}

void
PlanarPolygonClipper::clipToConvex(
    const java::ArrayList<Vector2Dd> &subject,
    const java::ArrayList<Vector2Dd> &convex,
    java::ArrayList<Vector2Dd> *clippedRef)
{
    java::ArrayList<Vector2Dd> current;
    for ( long i = 0; i < subject.size(); i++ ) {
        current.add(subject.get(i));
    }
    const long n = convex.size();
    for ( long e = 0; e < n && current.size() > 0; e++ ) {
        const Vector2Dd &p = convex.get(e);
        const Vector2Dd edge = convex.get((e + 1) % n).subtract(p);
        java::ArrayList<Vector2Dd> next;
        const long m = current.size();
        for ( long i = 0; i < m; i++ ) {
            const Vector2Dd &s = current.get(i);
            const Vector2Dd &t = current.get((i + 1) % m);
            const double fs = cross(edge, s.subtract(p));
            const double ft = cross(edge, t.subtract(p));
            if ( fs >= 0.0 ) {
                next.add(s);
            }
            if ( (fs >= 0.0) != (ft >= 0.0) ) {
                const double u = fs / (fs - ft);
                next.add(s.add(t.subtract(s).multiply(u)));
            }
        }
        current.clear();
        for ( long i = 0; i < next.size(); i++ ) {
            current.add(next.get(i));
        }
    }
    clippedRef->clear();
    for ( long i = 0; i < current.size(); i++ ) {
        clippedRef->add(current.get(i));
    }
}

bool
PlanarPolygonClipper::liesOnConvexBoundary(
    const java::ArrayList<Vector2Dd> &convex,
    const Vector2Dd &a,
    const Vector2Dd &b,
    double tolerance)
{
    const long n = convex.size();
    for ( long i = 0; i < n; i++ ) {
        // The segment lies in the polygon: on the line of an edge means on the edge
        const Vector2Dd &p = convex.get(i);
        const Vector2Dd edge = convex.get((i + 1) % n).subtract(p);
        const double length = edge.length();
        if ( length > 0.0
          && java::Math::abs(cross(edge, a.subtract(p))) <= tolerance * length
          && java::Math::abs(cross(edge, b.subtract(p))) <= tolerance * length ) {
            return true;
        }
    }
    return false;
}

int
PlanarPolygonClipper::classifyPoint(const Polygon2D &polygon, const Vector2Dd &point, double tolerance) {
    bool inside = false;
    for ( long l = 0; l < polygon.getLoops().size(); l++ ) {
        const java::ArrayList<Vertex2D> &loop = polygon.getLoops().get(l)->getVertices();
        const long n = loop.size();
        if ( n < 3 ) {
            continue;
        }
        for ( long i = 0, j = n - 1; i < n; j = i++ ) {
            const Vector2Dd vi(loop.get(i).getX(), loop.get(i).getY());
            const Vector2Dd vj(loop.get(j).getX(), loop.get(j).getY());
            if ( distanceToSegment(point, vj, vi) <= tolerance ) {
                return 0;
            }
            if ( (vi.y() > point.y()) != (vj.y() > point.y()) ) {
                const double x = vj.x() + (point.y() - vj.y()) * (vi.x() - vj.x()) / (vi.y() - vj.y());
                if ( point.x() < x ) {
                    inside = !inside;
                }
            }
        }
    }
    return inside ? 1 : -1;
}

bool
PlanarPolygonClipper::hasArea(const Polygon2D &polygon) {
    for ( long l = 0; l < polygon.getLoops().size(); l++ ) {
        if ( polygon.getLoops().get(l)->getVertices().size() >= 3 ) {
            return true;
        }
    }
    return false;
}

void
PlanarPolygonClipper::clipSegmentToClosedPolygon(
    const Polygon2D &polygon,
    const Vector2Dd &a,
    const Vector2Dd &b,
    double tolerance,
    java::ArrayList<Vector2Dd> *piecesRef)
{
    const Vector2Dd d = b.subtract(a);
    const double length = d.length();
    if ( length <= tolerance ) {
        return;
    }
    // Parameters of the crossings with the edges, sorted (insertion sort)
    double cuts[MAXIMUM_CUTS + 2];
    int numberOfCuts = 0;
    cuts[numberOfCuts++] = 0.0;
    for ( long l = 0; l < polygon.getLoops().size(); l++ ) {
        const java::ArrayList<Vertex2D> &loop = polygon.getLoops().get(l)->getVertices();
        const long n = loop.size();
        if ( n < 3 ) {
            continue;
        }
        for ( long i = 0; i < n && numberOfCuts < MAXIMUM_CUTS; i++ ) {
            const Vector2Dd p(loop.get(i).getX(), loop.get(i).getY());
            const Vector2Dd q(loop.get((i + 1) % n).getX(), loop.get((i + 1) % n).getY());
            const Vector2Dd e = q.subtract(p);
            const double denominator = cross(d, e);
            if ( java::Math::abs(denominator) <= 1.0e-12 * length * e.length() ) {
                continue;
            }
            const Vector2Dd ap = p.subtract(a);
            const double t = cross(ap, e) / denominator;
            const double u = cross(ap, d) / denominator;
            if ( t > 0.0 && t < 1.0 && u >= 0.0 && u <= 1.0 ) {
                cuts[numberOfCuts++] = t;
            }
        }
    }
    cuts[numberOfCuts++] = 1.0;
    for ( int i = 1; i < numberOfCuts; i++ ) {
        const double t = cuts[i];
        int j = i - 1;
        while ( j >= 0 && cuts[j] > t ) {
            cuts[j + 1] = cuts[j];
            j--;
        }
        cuts[j + 1] = t;
    }

    // Keep the intervals whose midpoint is in the closed polygon, merging neighbors
    bool open = false;
    double start = 0.0;
    double end = 0.0;
    for ( int i = 0; i + 1 < numberOfCuts; i++ ) {
        if ( (cuts[i + 1] - cuts[i]) * length <= 0.0 ) {
            continue;
        }
        const Vector2Dd middle = a.add(d.multiply(0.5 * (cuts[i] + cuts[i + 1])));
        if ( classifyPoint(polygon, middle, tolerance) >= 0 ) {
            if ( !open ) {
                open = true;
                start = cuts[i];
            }
            end = cuts[i + 1];
        } else if ( open ) {
            piecesRef->add(a.add(d.multiply(start)));
            piecesRef->add(a.add(d.multiply(end)));
            open = false;
        }
    }
    if ( open ) {
        piecesRef->add(a.add(d.multiply(start)));
        piecesRef->add(a.add(d.multiply(end)));
    }
}

void
PlanarPolygonClipper::setPolygon(const java::ArrayList<Vector2Dd> &points, Polygon2D *targetRef) {
    for ( long i = 0; i < points.size(); i++ ) {
        targetRef->addVertex(points.get(i).x(), points.get(i).y());
    }
}

void
PlanarPolygonClipper::copyPolygon(const Polygon2D &source, Polygon2D *targetRef) {
    bool first = true;
    for ( long l = 0; l < source.getLoops().size(); l++ ) {
        const java::ArrayList<Vertex2D> &loop = source.getLoops().get(l)->getVertices();
        if ( loop.size() < 3 ) {
            continue;
        }
        if ( !first ) {
            targetRef->nextLoop();
        }
        first = false;
        for ( long i = 0; i < loop.size(); i++ ) {
            targetRef->addVertex(loop.get(i).getX(), loop.get(i).getY());
        }
    }
}

void
PlanarPolygonClipper::sanitizePolygon(const Polygon2D &source, double mergeDistance, double minimumWidth, Polygon2D *targetRef) {
    bool first = true;
    java::ArrayList<Vector2Dd> loop;
    for ( long l = 0; l < source.getLoops().size(); l++ ) {
        const java::ArrayList<Vertex2D> &vertices = source.getLoops().get(l)->getVertices();
        loop.clear();
        for ( long i = 0; i < vertices.size(); i++ ) {
            const Vector2Dd p(vertices.get(i).getX(), vertices.get(i).getY());
            if ( loop.size() == 0 || p.subtract(loop.get(loop.size() - 1)).length() > mergeDistance ) {
                loop.add(p);
            }
        }
        while ( loop.size() > 1 && loop.get(0).subtract(loop.get(loop.size() - 1)).length() <= mergeDistance ) {
            loop.remove(loop.size() - 1);
        }
        // Collinear vertices, until none is left
        bool removed = true;
        while ( removed && loop.size() >= 3 ) {
            removed = false;
            const long n = loop.size();
            for ( long i = 0; i < n && !removed; i++ ) {
                const Vector2Dd &a = loop.get((i + n - 1) % n);
                const Vector2Dd &b = loop.get(i);
                const Vector2Dd &c = loop.get((i + 1) % n);
                const Vector2Dd ac = c.subtract(a);
                const double acLength = ac.length();
                const double distance = acLength > 0.0
                    ? java::Math::abs(cross(ac, b.subtract(a))) / acLength
                    : b.subtract(a).length();
                if ( distance <= mergeDistance ) {
                    loop.remove(i);
                    removed = true;
                }
            }
        }
        if ( loop.size() < 3 ) {
            continue;
        }
        double perimeter = 0.0;
        const long n = loop.size();
        for ( long i = 0; i < n; i++ ) {
            perimeter += loop.get((i + 1) % n).subtract(loop.get(i)).length();
        }
        if ( java::Math::abs(doubleSignedArea(loop)) < minimumWidth * perimeter ) {
            continue;
        }
        if ( !first ) {
            targetRef->nextLoop();
        }
        first = false;
        for ( long i = 0; i < n; i++ ) {
            targetRef->addVertex(loop.get(i).x(), loop.get(i).y());
        }
    }
}

bool
PlanarPolygonClipper::lexicographicallyBefore(const Vector2Dd &a, const Vector2Dd &b) {
    return a.x() < b.x() || (a.x() == b.x() && a.y() < b.y());
}

void
PlanarPolygonClipper::convexHull(const java::ArrayList<Vector2Dd> &points, java::ArrayList<Vector2Dd> *hullRef) {
    hullRef->clear();
    const long n = points.size();
    // Bottom-up merge sort by x, then y
    java::ArrayList<Vector2Dd> sorted;
    java::ArrayList<Vector2Dd> buffer;
    for ( long i = 0; i < n; i++ ) {
        sorted.add(points.get(i));
        buffer.add(points.get(i));
    }
    for ( long width = 1; width < n; width *= 2 ) {
        for ( long low = 0; low < n; low += 2 * width ) {
            const long middle = low + width < n ? low + width : n;
            const long high = low + 2 * width < n ? low + 2 * width : n;
            long i = low;
            long j = middle;
            for ( long k = low; k < high; k++ ) {
                if ( i < middle && (j >= high || !lexicographicallyBefore(sorted.get(j), sorted.get(i))) ) {
                    buffer.set(k, sorted.get(i++));
                } else {
                    buffer.set(k, sorted.get(j++));
                }
            }
        }
        for ( long k = 0; k < n; k++ ) {
            sorted.set(k, buffer.get(k));
        }
    }
    if ( n < 3 ) {
        for ( long i = 0; i < n; i++ ) {
            hullRef->add(sorted.get(i));
        }
        return;
    }
    // Lower chain, then upper chain; a point making no left turn is dropped
    java::ArrayList<Vector2Dd> chain;
    for ( int pass = 0; pass < 2; pass++ ) {
        const long start = static_cast<long>(chain.size());
        for ( long k = 0; k < n; k++ ) {
            const Vector2Dd &p = sorted.get(pass == 0 ? k : n - 1 - k);
            while ( static_cast<long>(chain.size()) >= start + 2
              && cross(chain.get(chain.size() - 1).subtract(chain.get(chain.size() - 2)),
                       p.subtract(chain.get(chain.size() - 2))) <= 0.0 ) {
                chain.remove(chain.size() - 1);
            }
            chain.add(p);
        }
        // The last point of a chain is the first of the other
        chain.remove(chain.size() - 1);
    }
    for ( long i = 0; i < chain.size(); i++ ) {
        hullRef->add(chain.get(i));
    }
}

java::ArrayList<Vector2Dd>
PlanarPolygonClipper::clipToRightSide(
    const java::ArrayList<Vector2Dd> &polygon,
    const Vector2Dd &origin,
    const Vector2Dd &direction,
    double tolerance)
{
    java::ArrayList<Vector2Dd> result;
    const double length = direction.length();
    if ( length == 0.0 || polygon.size() < 3 ) {
        return polygon;
    }
    // The signed distance of each vertex to the line: positive on the left side
    java::ArrayList<double> distances;
    long i;
    for ( i = 0; i < polygon.size(); i++ ) {
        const Vector2Dd relative = polygon.get(i).subtract(origin);
        const double distance = (direction.x() * relative.y() - direction.y() * relative.x()) / length;
        distances.add(java::Math::abs(distance) < tolerance ? 0.0 : distance);
    }
    for ( i = 0; i < polygon.size(); i++ ) {
        const long next = (i + 1) % polygon.size();
        const double here = distances.get(i);
        const double there = distances.get(next);
        if ( here <= 0.0 ) {
            result.add(polygon.get(i));
        }
        if ( (here < 0.0 && there > 0.0) || (here > 0.0 && there < 0.0) ) {
            const double t = here / (here - there);
            result.add(polygon.get(i).add(polygon.get(next).subtract(polygon.get(i)).multiply(t)));
        }
    }
    if ( result.size() < 3 ) {
        result.clear();
    }
    return result;
}

java::ArrayList<Vector2Dd>
PlanarPolygonClipper::clipToHalfPlane(
    const java::ArrayList<Vertex2D> &contour,
    double a,
    double b,
    double c)
{
    java::ArrayList<Vector2Dd> clipped;
    const long n = contour.size();
    for ( long i = 0; i < n; i++ ) {
        const Vertex2D &p = contour.get(i);
        const Vertex2D &q = contour.get((i + 1) % n);
        const double fp = a * p.getX() + b * p.getY() + c;
        const double fq = a * q.getX() + b * q.getY() + c;
        if ( fp >= 0.0 ) {
            clipped.add(Vector2Dd(p.getX(), p.getY()));
        }
        if ( (fp >= 0.0) != (fq >= 0.0) ) {
            const double t = fp / (fp - fq);
            clipped.add(Vector2Dd(p.getX() + t * (q.getX() - p.getX()), p.getY() + t * (q.getY() - p.getY())));
        }
    }
    return clipped;
}
