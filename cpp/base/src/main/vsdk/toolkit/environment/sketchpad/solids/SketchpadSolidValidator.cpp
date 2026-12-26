#include <cmath>

#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"

#include "vsdk/toolkit/environment/sketchpad/solids/SketchpadPolyhedron.h"
#include "vsdk/toolkit/environment/sketchpad/solids/SketchpadSolidValidator.h"

typedef SketchpadSolidProblem P;

static java::String
number(int value)
{
    return java::String::valueOf(value);
}

static double
distanceToSegment(const Vector3Dd &point, const Vector3Dd &a, const Vector3Dd &b)
{
    const Vector3Dd along = b.subtract(a);
    const double squared = along.dotProduct(along);
    double t = squared > 0.0 ? point.subtract(a).dotProduct(along) / squared : 0.0;
    t = java::Math::max(0.0, java::Math::min(1.0, t));
    return point.subtract(a.add(along.multiply(t))).length();
}

// Two segments of a plane that cross, or that touch
static bool
isCrossing(const Vector3Dd &a, const Vector3Dd &b, const Vector3Dd &c, const Vector3Dd &d, const Vector3Dd &normal,
    double tolerance)
{
    if ( distanceToSegment(a, c, d) <= tolerance || distanceToSegment(b, c, d) <= tolerance ||
        distanceToSegment(c, a, b) <= tolerance || distanceToSegment(d, a, b) <= tolerance ) {
        return true;
    }
    const double sideC = b.subtract(a).crossProduct(c.subtract(a)).dotProduct(normal);
    const double sideD = b.subtract(a).crossProduct(d.subtract(a)).dotProduct(normal);
    const double sideA = d.subtract(c).crossProduct(a.subtract(c)).dotProduct(normal);
    const double sideB = d.subtract(c).crossProduct(b.subtract(c)).dotProduct(normal);
    return (sideC > 0.0) != (sideD > 0.0) && (sideA > 0.0) != (sideB > 0.0);
}

/** 1 inside a loop, 0 on its border, -1 outside; the point is on the plane */
int
SketchpadSolidValidator::classify(const java::ArrayList<Vector3Dd> &positions, const java::ArrayList<int> &loop,
    const Vector3Dd &normal, const Vector3Dd &point, double tolerance)
{
    const int dropped = normal.dominantAxis();
    const int axisU = (dropped + 1) % 3;
    const int axisV = (dropped + 2) % 3;
    bool inside = false;
    for ( long i = 0; i < loop.size(); i++ ) {
        const Vector3Dd &a = positions.get(loop.get(i));
        const Vector3Dd &b = positions.get(loop.get((i + 1) % loop.size()));
        if ( distanceToSegment(point, a, b) <= tolerance ) {
            return 0;
        }
        const double av = a.component(axisV) - point.component(axisV);
        const double bv = b.component(axisV) - point.component(axisV);
        if ( (av > 0.0) != (bv > 0.0) ) {
            const double au = a.component(axisU) - point.component(axisU);
            const double bu = b.component(axisU) - point.component(axisU);
            if ( au + (bu - au) * av / (av - bv) > 0.0 ) {
                inside = !inside;
            }
        }
    }
    return inside ? 1 : -1;
}

bool
SketchpadSolidValidator::isSimple(const java::ArrayList<Vector3Dd> &positions, const java::ArrayList<int> &loop,
    const Vector3Dd &normal, double tolerance)
{
    const long n = loop.size();
    for ( long i = 0; i < n; i++ ) {
        const Vector3Dd &a = positions.get(loop.get(i));
        const Vector3Dd &b = positions.get(loop.get((i + 1) % n));
        for ( long j = i + 1; j < n; j++ ) {
            const Vector3Dd &c = positions.get(loop.get(j));
            const Vector3Dd &d = positions.get(loop.get((j + 1) % n));
            if ( j == i + 1 || (i == 0 && j == n - 1) ) {
                // Neighbours: they can only go back over each other
                const Vector3Dd &ownEnd = j == i + 1 ? a : b;
                const Vector3Dd &otherEnd = j == i + 1 ? d : c;
                if ( n > 3 && (distanceToSegment(ownEnd, c, d) <= tolerance ||
                    distanceToSegment(otherEnd, a, b) <= tolerance) ) {
                    return false;
                }
                continue;
            }
            if ( isCrossing(a, b, c, d, normal, tolerance) ) {
                return false;
            }
        }
    }
    return true;
}

SketchpadSolidCheck
SketchpadSolidValidator::checkFace(const SketchpadPolyhedron &solid, int face)
{
    const java::ArrayList<int> &loop = solid.getFaces().get(face);
    const java::ArrayList<Vector3Dd> &positions = solid.getPositions();
    const double tolerance = TOLERANCE * solid.getScale();
    const int faceId = solid.getFaceIds().get(face);
    const java::String name = java::String("the face ") + number(faceId);

    SketchpadSolidCheck degenerate(P::DEGENERATE_FACE, name + " has less than three points or no area");
    degenerate.setFaces(faceId, 0);
    if ( loop.size() < 3 || solid.getScale() <= 0.0 ) {
        return degenerate;
    }
    for ( long i = 0; i < loop.size(); i++ ) {
        for ( long j = i + 1; j < loop.size(); j++ ) {
            if ( loop.get(i) == loop.get(j) ) {
                SketchpadSolidCheck result(P::SELF_INTERSECTION, name + " passes twice by the point " +
                    number(solid.getPointIds().get(loop.get(i))));
                result.setFaces(faceId, 0);
                result.setPoints(solid.getPointIds().get(loop.get(i)), 0);
                return result;
            }
        }
    }

    Vector3Dd normal;
    double offset;
    double area = SketchpadPolyhedron::computePlane(positions, loop, normal, offset);
    double length = 0.0;
    for ( long i = 0; i < loop.size(); i++ ) {
        length += Vector3Dd::distance(positions.get(loop.get(i)), positions.get(loop.get((i + 1) % loop.size())));
    }
    if ( area <= tolerance * length ) {
        // Without area because it is a line, or because it crosses itself as
        // an 8: then three of its points give the plane
        double best = 0.0;
        for ( long i = 1; i + 1 < loop.size(); i++ ) {
            java::ArrayList<int> triangle;
            triangle.add(loop.get(0L));
            triangle.add(loop.get(i));
            triangle.add(loop.get(i + 1));
            Vector3Dd other;
            double otherOffset;
            const double otherArea = SketchpadPolyhedron::computePlane(positions, triangle, other, otherOffset);
            if ( otherArea > best ) {
                best = otherArea;
                normal = other;
                offset = otherOffset;
            }
        }
        if ( best <= tolerance * length ) {
            return degenerate;
        }
        area = 0.0;
    }
    for ( long i = 0; i < loop.size(); i++ ) {
        const double distance = std::fabs(normal.dotProduct(positions.get(loop.get(i))) - offset);
        if ( distance > tolerance ) {
            const int pointId = solid.getPointIds().get(loop.get(i));
            SketchpadSolidCheck result(P::NON_PLANAR_FACE, name + " is not flat: the point " + number(pointId) +
                java::String::format(" is at %g of its mean plane", distance));
            result.setFaces(faceId, 0);
            result.setPoints(pointId, 0);
            return result;
        }
    }
    if ( area == 0.0 || !isSimple(positions, loop, normal, tolerance) ) {
        SketchpadSolidCheck result(P::SELF_INTERSECTION, name + " crosses or touches itself");
        result.setFaces(faceId, 0);
        return result;
    }
    return SketchpadSolidCheck();
}

/** The faces around each point must be one closed fan */
SketchpadSolidCheck
SketchpadSolidValidator::checkFans(const SketchpadPolyhedron &solid)
{
    const long pointCount = solid.getPositions().size();
    java::ArrayList<java::ArrayList<int> > around;
    for ( long i = 0; i < pointCount; i++ ) {
        around.add(java::ArrayList<int>());
    }
    for ( long i = 0; i < solid.getEdges().size(); i++ ) {
        around.get(solid.getEdges().get(i).getStart()).add(static_cast<int>(i));
        around.get(solid.getEdges().get(i).getEnd()).add(static_cast<int>(i));
    }
    for ( long i = 0; i < pointCount; i++ ) {
        const java::ArrayList<int> &edges = around.get(i);
        if ( edges.isEmpty() ) {
            continue;
        }
        // From edge to edge through the face that they share
        long steps = 0;
        int edge = edges.get(0L);
        int face = solid.getEdges().get(edge).getFace();
        do {
            const SketchpadSolidEdge &current = solid.getEdges().get(edge);
            face = current.getFace() == face ? current.getOtherFace() : current.getFace();
            for ( long j = 0; j < edges.size(); j++ ) {
                const SketchpadSolidEdge &next = solid.getEdges().get(edges.get(j));
                if ( edges.get(j) != edge && (next.getFace() == face || next.getOtherFace() == face) ) {
                    edge = edges.get(j);
                    break;
                }
            }
            steps++;
        } while ( edge != edges.get(0L) && steps <= edges.size() );
        if ( steps != edges.size() ) {
            const int pointId = solid.getPointIds().get(i);
            SketchpadSolidCheck result(P::NON_MANIFOLD_VERTEX, java::String("two parts of the boundary have only ") +
                "the point " + number(pointId) + " in common");
            result.setPoints(pointId, 0);
            return result;
        }
    }
    return SketchpadSolidCheck();
}

/** Faces that cross or touch out of their common points */
SketchpadSolidCheck
SketchpadSolidValidator::checkIntersections(const SketchpadPolyhedron &solid)
{
    const java::ArrayList<Vector3Dd> &positions = solid.getPositions();
    const double tolerance = TOLERANCE * solid.getScale();
    const long faceCount = solid.getFaces().size();
    for ( long i = 0; i < faceCount; i++ ) {
        const java::ArrayList<int> &loop = solid.getFaces().get(i);
        const Vector3Dd &normal = solid.getNormal(static_cast<int>(i));
        Vector3Dd low = positions.get(loop.get(0L));
        Vector3Dd high = low;
        for ( long j = 1; j < loop.size(); j++ ) {
            const Vector3Dd &p = positions.get(loop.get(j));
            low = Vector3Dd(java::Math::min(low.x(), p.x()), java::Math::min(low.y(), p.y()),
                java::Math::min(low.z(), p.z()));
            high = Vector3Dd(java::Math::max(high.x(), p.x()), java::Math::max(high.y(), p.y()),
                java::Math::max(high.z(), p.z()));
        }
        for ( long j = 0; j < solid.getEdges().size(); j++ ) {
            const SketchpadSolidEdge &edge = solid.getEdges().get(j);
            if ( edge.getFace() == i || edge.getOtherFace() == i ) {
                continue;
            }
            const Vector3Dd &a = solid.getStart(edge);
            const Vector3Dd &b = solid.getEnd(edge);
            bool apart = false;
            for ( int k = 0; k < 3 && !apart; k++ ) {
                apart = java::Math::max(a.component(k), b.component(k)) < low.component(k) - tolerance ||
                    java::Math::min(a.component(k), b.component(k)) > high.component(k) + tolerance;
            }
            if ( apart ) {
                continue;
            }
            const double da = solid.getDistance(static_cast<int>(i), a);
            const double db = solid.getDistance(static_cast<int>(i), b);
            const bool flatA = std::fabs(da) <= tolerance;
            const bool flatB = std::fabs(db) <= tolerance;
            bool crossing = false;
            if ( flatA && flatB ) {
                // On the plane: an end or the middle inside, or across a side
                crossing = classify(positions, loop, normal, a, tolerance) > 0 ||
                    classify(positions, loop, normal, b, tolerance) > 0 ||
                    classify(positions, loop, normal, a.midpoint(b), tolerance) > 0;
                for ( long k = 0; k < loop.size() && !crossing; k++ ) {
                    const int c = loop.get(k);
                    const int d = loop.get((k + 1) % loop.size());
                    crossing = c != edge.getStart() && c != edge.getEnd() && d != edge.getStart() &&
                        d != edge.getEnd() &&
                        isCrossing(a, b, positions.get(c), positions.get(d), normal, tolerance);
                }
            }
            else if ( flatA || flatB ) {
                crossing = !loop.contains(flatA ? edge.getStart() : edge.getEnd()) &&
                    classify(positions, loop, normal, flatA ? a : b, tolerance) >= 0;
            }
            else if ( (da > 0.0) != (db > 0.0) ) {
                crossing = classify(positions, loop, normal, a.add(b.subtract(a).multiply(da / (da - db))),
                    tolerance) >= 0;
            }
            if ( crossing ) {
                const int startId = solid.getPointIds().get(edge.getStart());
                const int endId = solid.getPointIds().get(edge.getEnd());
                SketchpadSolidCheck result(P::SELF_INTERSECTION, java::String("the edge between the points ") +
                    number(startId) + " and " + number(endId) + " crosses or touches the face " +
                    number(solid.getFaceIds().get(i)));
                result.setFaces(solid.getFaceIds().get(i), solid.getFaceIds().get(edge.getFace()));
                result.setPoints(startId, endId);
                return result;
            }
        }
    }
    return SketchpadSolidCheck();
}

/**
Goes over the faces through their edges.
@param outShells the connected part of each face, from 0
@param outReversed the faces that do not agree with the first of their part
@return the number of parts, or 0 if some faces can not agree
*/
int
SketchpadSolidValidator::findShells(const SketchpadPolyhedron &solid, java::ArrayList<int> &outShells,
    java::ArrayList<bool> &outReversed)
{
    const long faceCount = solid.getFaces().size();
    java::ArrayList<java::ArrayList<int> > edgesOfFace;
    outShells.clear();
    outReversed.clear();
    for ( long i = 0; i < faceCount; i++ ) {
        edgesOfFace.add(java::ArrayList<int>());
        outShells.add(-1);
        outReversed.add(false);
    }
    for ( long i = 0; i < solid.getEdges().size(); i++ ) {
        edgesOfFace.get(solid.getEdges().get(i).getFace()).add(static_cast<int>(i));
        edgesOfFace.get(solid.getEdges().get(i).getOtherFace()).add(static_cast<int>(i));
    }
    int count = 0;
    java::ArrayList<int> pending;
    for ( long i = 0; i < faceCount; i++ ) {
        if ( outShells.get(i) >= 0 ) {
            continue;
        }
        outShells.set(i, count);
        pending.add(static_cast<int>(i));
        while ( !pending.isEmpty() ) {
            const int face = pending.get(pending.size() - 1);
            pending.remove(pending.size() - 1);
            for ( long j = 0; j < edgesOfFace.get(face).size(); j++ ) {
                const SketchpadSolidEdge &edge = solid.getEdges().get(edgesOfFace.get(face).get(j));
                const int other = edge.getFace() == face ? edge.getOtherFace() : edge.getFace();
                const bool reversed = outReversed.get(face) != !edge.isOpposed();
                if ( outShells.get(other) < 0 ) {
                    outShells.set(other, count);
                    outReversed.set(other, reversed);
                    pending.add(other);
                }
                else if ( outReversed.get(other) != reversed ) {
                    return 0;
                }
            }
        }
        count++;
    }
    return count;
}

/** Turns of a part of the boundary around a point, from the solid angle of its triangles */
double
SketchpadSolidValidator::getWinding(const SketchpadPolyhedron &solid, const java::ArrayList<int> &shells, int shell,
    const Vector3Dd &point)
{
    double sum = 0.0;
    for ( long i = 0; i < solid.getFaces().size(); i++ ) {
        if ( shells.get(i) != shell ) {
            continue;
        }
        const java::ArrayList<int> &loop = solid.getFaces().get(i);
        const Vector3Dd a = solid.getPositions().get(loop.get(0L)).subtract(point);
        for ( long j = 1; j + 1 < loop.size(); j++ ) {
            const Vector3Dd b = solid.getPositions().get(loop.get(j)).subtract(point);
            const Vector3Dd c = solid.getPositions().get(loop.get(j + 1)).subtract(point);
            const double la = a.length();
            const double lb = b.length();
            const double lc = c.length();
            sum += 2.0 * std::atan2(a.dotProduct(b.crossProduct(c)), la * lb * lc + a.dotProduct(b) * lc +
                b.dotProduct(c) * la + c.dotProduct(a) * lb);
        }
    }
    return sum / (4.0 * java::Math::PI);
}

bool
SketchpadSolidValidator::orient(SketchpadPolyhedron &solid, java::ArrayList<int> &outReversed)
{
    outReversed.clear();
    for ( long i = 0; i < solid.getEdges().size(); i++ ) {
        if ( solid.getEdges().get(i).getUseCount() != 2 ) {
            return false;
        }
    }
    java::ArrayList<int> shells;
    java::ArrayList<bool> reversed;
    const int shellCount = findShells(solid, shells, reversed);
    if ( shellCount == 0 ) {
        return false;
    }
    SketchpadPolyhedron oriented = solid;
    for ( long i = 0; i < reversed.size(); i++ ) {
        if ( reversed.get(i) ) {
            oriented.reverseFace(static_cast<int>(i));
        }
    }
    const Vector3Dd origin = oriented.getPositions().get(0);
    for ( int shell = 0; shell < shellCount; shell++ ) {
        double volume = 0.0;
        Vector3Dd inShell;
        for ( long i = 0; i < shells.size(); i++ ) {
            if ( shells.get(i) != shell ) {
                continue;
            }
            const java::ArrayList<int> &loop = oriented.getFaces().get(i);
            inShell = oriented.getPositions().get(loop.get(0L));
            const Vector3Dd a = inShell.subtract(origin);
            for ( long j = 1; j + 1 < loop.size(); j++ ) {
                volume += a.dotProduct(oriented.getPositions().get(loop.get(j)).subtract(origin).crossProduct(
                    oriented.getPositions().get(loop.get(j + 1)).subtract(origin)));
            }
        }
        // A part inside other is a hole: it looks to the inside of itself
        bool hole = false;
        for ( int other = 0; other < shellCount; other++ ) {
            if ( other != shell && std::fabs(getWinding(oriented, shells, other, inShell)) > 0.5 ) {
                hole = !hole;
            }
        }
        if ( (volume < 0.0) == hole ) {
            continue;
        }
        for ( long i = 0; i < shells.size(); i++ ) {
            if ( shells.get(i) == shell ) {
                oriented.reverseFace(static_cast<int>(i));
                reversed.set(i, !reversed.get(i));
            }
        }
    }
    bool changed = false;
    for ( long i = 0; i < reversed.size(); i++ ) {
        if ( reversed.get(i) ) {
            outReversed.add(static_cast<int>(i));
            changed = true;
        }
    }
    if ( changed ) {
        const java::ArrayList<SketchpadSolidEdge> before = solid.getEdges();
        oriented.complete();
        // The edges are found in other order: take their lines again
        for ( long i = 0; i < oriented.getEdges().size(); i++ ) {
            SketchpadSolidEdge &edge = oriented.getEdges().get(i);
            for ( long j = 0; j < before.size(); j++ ) {
                const SketchpadSolidEdge &old = before.get(j);
                if ( (old.getStart() == edge.getStart() && old.getEnd() == edge.getEnd()) ||
                    (old.getStart() == edge.getEnd() && old.getEnd() == edge.getStart()) ) {
                    edge.setLineId(old.getLineId());
                    edge.setSeam(old.isSeam());
                    edge.setEnds(old.getStart(), old.getEnd());
                    break;
                }
            }
        }
        solid = oriented;
    }
    return true;
}

SketchpadSolidCheck
SketchpadSolidValidator::check(const SketchpadPolyhedron &solid, bool complete)
{
    SketchpadSolidCheck result;
    for ( long i = 0; i < solid.getFaces().size() && result.isOk(); i++ ) {
        result = checkFace(solid, static_cast<int>(i));
    }
    if ( result.isOk() && solid.getFaces().isEmpty() ) {
        result = SketchpadSolidCheck(P::OPEN_LOOP, "there are no faces");
    }
    for ( long i = 0; i < solid.getEdges().size() && result.isOk(); i++ ) {
        const SketchpadSolidEdge &edge = solid.getEdges().get(i);
        const int startId = solid.getPointIds().get(edge.getStart());
        const int endId = solid.getPointIds().get(edge.getEnd());
        const java::String name = java::String("the edge between the points ") + number(startId) + " and " +
            number(endId);
        if ( edge.getUseCount() == 1 ) {
            result = SketchpadSolidCheck(P::OPEN_LOOP, name + " has only one face: the boundary is open");
        }
        else if ( edge.getUseCount() > 2 ) {
            result = SketchpadSolidCheck(P::NON_MANIFOLD_EDGE, name + " has " + number(edge.getUseCount()) +
                " faces");
        }
        if ( !result.isOk() ) {
            result.setPoints(startId, endId);
            result.setFaces(solid.getFaceIds().get(edge.getFace()),
                edge.getOtherFace() < 0 ? 0 : solid.getFaceIds().get(edge.getOtherFace()));
        }
    }
    if ( result.isOk() ) {
        result = checkFans(solid);
    }
    if ( result.isOk() ) {
        SketchpadPolyhedron oriented = solid;
        java::ArrayList<int> reversed;
        const bool correctable = SketchpadSolidValidator::orient(oriented, reversed);
        if ( !correctable || !reversed.isEmpty() ) {
            result = SketchpadSolidCheck(P::INWARD_ORIENTATION, "the faces look to the inside");
            for ( long i = 0; i < solid.getEdges().size(); i++ ) {
                const SketchpadSolidEdge &edge = solid.getEdges().get(i);
                if ( !edge.isOpposed() ) {
                    const int faceId = solid.getFaceIds().get(edge.getFace());
                    const int otherId = solid.getFaceIds().get(edge.getOtherFace());
                    result = SketchpadSolidCheck(P::INCONSISTENT_ORIENTATION, java::String("the faces ") +
                        number(faceId) + " and " + number(otherId) + " turn in opposite senses");
                    result.setFaces(faceId, otherId);
                    break;
                }
            }
            result.setCorrectable(correctable);
        }
        // A bad crossing can not be corrected by turning faces
        if ( complete && (result.isOk() || result.isCorrectable()) ) {
            const SketchpadSolidCheck crossings = checkIntersections(solid);
            if ( !crossings.isOk() ) {
                result = crossings;
            }
        }
    }
    result.setSolidId(solid.getSolidId());
    return result;
}

SketchpadSolidCheck
SketchpadSolidValidator::checkConvex(const SketchpadPolyhedron &solid)
{
    const double tolerance = TOLERANCE * solid.getScale();
    for ( long i = 0; i < solid.getFaces().size(); i++ ) {
        for ( long j = 0; j < solid.getPositions().size(); j++ ) {
            if ( solid.getDistance(static_cast<int>(i), solid.getPositions().get(j)) > tolerance ) {
                const int faceId = solid.getFaceIds().get(i);
                const int pointId = solid.getPointIds().get(j);
                SketchpadSolidCheck result(P::NOT_CONVEX, java::String("the solid is not convex: the point ") +
                    number(pointId) + " is outside the plane of the face " + number(faceId));
                result.setFaces(faceId, 0);
                result.setPoints(pointId, 0);
                result.setSolidId(solid.getSolidId());
                return result;
            }
        }
    }
    return SketchpadSolidCheck();
}
