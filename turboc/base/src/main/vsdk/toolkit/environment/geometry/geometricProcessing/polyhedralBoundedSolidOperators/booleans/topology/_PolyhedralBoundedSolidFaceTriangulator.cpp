#include <float.h>

#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/topology/_PolyhedralBoundedSolidFaceTriangulator.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidEulerOperators.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.h"

typedef _PolyhedralBoundedSolidFaceTriangulator FaceTriangulator;

_PolyhedralBoundedSolidFaceTriangulator::_PolyhedralBoundedSolidFaceTriangulator(
    PolyhedralBoundedSolid* solid, _PolyhedralBoundedSolidFace* face,
    const Vector3Dd& normal)
    : solid(solid), face(face),
      numericContext(PolyhedralBoundedSolidNumericPolicy::forFace(face)),
      normal(normal)
{
}

int FaceTriangulator::triangulate(PolyhedralBoundedSolid* solid,
    _PolyhedralBoundedSolidFace* face)
{
    Vector3Dd normal;

    if ( !meanNormal(face->getBoundariesList().get(0), &normal) ) {
        return 0;
    }
    _PolyhedralBoundedSolidFaceTriangulator triangulator(solid, face, normal);
    if ( !triangulator.joinRings() ) {
        return 0;
    }
    return triangulator.cutEars();
}

/**
Unit vector of the area of the loop (Newell).
@return false (Java null) without area
*/
BOOLEAN FaceTriangulator::meanNormal(_PolyhedralBoundedSolidLoop* loop,
    Vector3Dd* out)
{
    Vector3Dd origin = loop->getBoundaryStartHalfEdge()->getStartingVertex()->getPosition();
    Vector3Dd area(0, 0, 0);
    _PolyhedralBoundedSolidHalfEdge* he = loop->getBoundaryStartHalfEdge();

    do {
        area = area.add(position(he).subtract(origin).crossProduct(
            position(he->next()).subtract(origin)));
        he = he->next();
    } while ( he != loop->getBoundaryStartHalfEdge() );
    if ( !(area.length() > 0.0) ) {
        return FALSE;
    }
    *out = area.multiply(1.0 / area.length());
    return TRUE;
}

const Vector3Dd& FaceTriangulator::position(
    _PolyhedralBoundedSolidHalfEdge* he)
{
    return he->getStartingVertex()->getPosition();
}

/** Twice the area of the projected triangle, positive on the left. */
double FaceTriangulator::turn(const Vector3Dd& a, const Vector3Dd& b,
    const Vector3Dd& c) const
{
    return b.subtract(a).crossProduct(c.subtract(a)).dotProduct(normal);
}

//= Rings ==================================================================

/** Joins each ring with the outer loop by the shortest free segment. */
BOOLEAN FaceTriangulator::joinRings()
{
    while ( face->getBoundariesList().size() > 1 ) {
        _PolyhedralBoundedSolidHalfEdge* bestOuter = NULL;
        _PolyhedralBoundedSolidHalfEdge* bestInner = NULL;
        double best = DBL_MAX;
        _PolyhedralBoundedSolidLoop* outerLoop = face->getBoundariesList().get(0);
        int i;
        int j;
        int k;

        for ( i = 1; i < face->getBoundariesList().size(); i++ ) {
            _PolyhedralBoundedSolidLoop* ring = face->getBoundariesList().get(i);
            for ( j = 0; j < outerLoop->getHalfEdgesList().size(); j++ ) {
                for ( k = 0; k < ring->getHalfEdgesList().size(); k++ ) {
                    _PolyhedralBoundedSolidHalfEdge* outer =
                        outerLoop->getHalfEdgesList().get(j);
                    _PolyhedralBoundedSolidHalfEdge* inner =
                        ring->getHalfEdgesList().get(k);
                    double length = position(outer).subtract(
                        position(inner)).length();
                    if ( length < best &&
                         pointsInside(outer, position(inner)) &&
                         isFree(outer, inner) ) {
                        best = length;
                        bestOuter = outer;
                        bestInner = inner;
                    }
                }
            }
        }
        if ( bestOuter == NULL ) {
            return FALSE;
        }
        PolyhedralBoundedSolidEulerOperators::lmekr(solid, bestOuter,
            bestInner);
    }
    return TRUE;
}

/** True when `target` is in the angle of the loop at the start of `he`. */
BOOLEAN FaceTriangulator::pointsInside(_PolyhedralBoundedSolidHalfEdge* he,
    const Vector3Dd& target) const
{
    Vector3Dd before = position(he->previous());
    Vector3Dd corner = position(he);
    Vector3Dd after = position(he->next());
    BOOLEAN leftOfAfter = turn(corner, after, target) > 0.0;
    BOOLEAN leftOfBefore = turn(before, corner, target) > 0.0;

    return turn(before, corner, after) >= 0.0 ?
        leftOfAfter && leftOfBefore : leftOfAfter || leftOfBefore;
}

/** True when no edge of the face touches the segment between two ends. */
BOOLEAN FaceTriangulator::isFree(_PolyhedralBoundedSolidHalfEdge* outer,
    _PolyhedralBoundedSolidHalfEdge* inner) const
{
    Vector3Dd a = position(outer);
    Vector3Dd b = position(inner);
    int i;
    int j;

    for ( i = 0; i < face->getBoundariesList().size(); i++ ) {
        _PolyhedralBoundedSolidLoop* loop = face->getBoundariesList().get(i);
        for ( j = 0; j < loop->getHalfEdgesList().size(); j++ ) {
            _PolyhedralBoundedSolidHalfEdge* he = loop->getHalfEdgesList().get(j);
            if ( isEnd(he, outer, inner) ||
                 isEnd(he->next(), outer, inner) ) {
                continue;
            }
            Vector3Dd c = position(he);
            Vector3Dd d = position(he->next());
            if ( turn(a, b, c) * turn(a, b, d) <= 0.0 &&
                 turn(c, d, a) * turn(c, d, b) <= 0.0 ) {
                return FALSE;
            }
        }
    }
    return TRUE;
}

BOOLEAN FaceTriangulator::isEnd(_PolyhedralBoundedSolidHalfEdge* he,
    _PolyhedralBoundedSolidHalfEdge* outer,
    _PolyhedralBoundedSolidHalfEdge* inner)
{
    return he->getStartingVertex() == outer->getStartingVertex() ||
        he->getStartingVertex() == inner->getStartingVertex();
}

//= Ears ===================================================================

int FaceTriangulator::cutEars()
{
    _PolyhedralBoundedSolidHalfEdge* start =
        face->getBoundariesList().get(0)->getBoundaryStartHalfEdge();
    int added = 0;

    while ( start->getParentLoop()->getHalfEdgesList().size() > 3 ) {
        _PolyhedralBoundedSolidHalfEdge* ear = findEar(start);
        if ( ear == NULL ) {
            return added;
        }
        _PolyhedralBoundedSolidHalfEdge* next = ear->next();
        if ( PolyhedralBoundedSolidEulerOperators::lmef(solid, next,
                 ear->previous(), solid->getMaxFaceId() + 1) == NULL ) {
            return added;
        }
        added++;
        start = next;
    }
    return added;
}

/**
The first ear whose triangle has well separated sides, or else the one
with the widest angle. The triangle of an ear is inside the face.
*/
_PolyhedralBoundedSolidHalfEdge* FaceTriangulator::findEar(
    _PolyhedralBoundedSolidHalfEdge* start) const
{
    _PolyhedralBoundedSolidHalfEdge* he = start;
    _PolyhedralBoundedSolidHalfEdge* best = NULL;
    double bestSine = 0.0;

    do {
        double sine = sineOfEar(he);
        if ( sine > bestSine && isEmpty(he) ) {
            if ( sine > numericContext.unitVectorTolerance() * 10.0 ) {
                return he;
            }
            bestSine = sine;
            best = he;
        }
        he = he->next();
    } while ( he != start );
    return best;
}

/** Sine of the smallest angle of the ear, 0 when it is not convex. */
double FaceTriangulator::sineOfEar(_PolyhedralBoundedSolidHalfEdge* he) const
{
    Vector3Dd a = position(he->previous());
    Vector3Dd b = position(he);
    Vector3Dd c = position(he->next());
    double area = turn(a, b, c);
    double ab = b.subtract(a).length();
    double bc = c.subtract(b).length();
    double ca = a.subtract(c).length();
    double greatest = ab * bc;

    if ( area <= 0.0 || ab <= numericContext.epsilon() ||
         bc <= numericContext.epsilon() || ca <= numericContext.epsilon() ) {
        return 0.0;
    }
    if ( bc * ca > greatest ) {
        greatest = bc * ca;
    }
    if ( ca * ab > greatest ) {
        greatest = ca * ab;
    }
    return area / greatest;
}

/** True when no other vertex of the loop is in the triangle. */
BOOLEAN FaceTriangulator::isEmpty(_PolyhedralBoundedSolidHalfEdge* ear) const
{
    _PolyhedralBoundedSolidHalfEdge* previous = ear->previous();
    _PolyhedralBoundedSolidHalfEdge* next = ear->next();
    _PolyhedralBoundedSolidHalfEdge* he = next->next();

    for ( ; he != previous; he = he->next() ) {
        if ( he->getStartingVertex() != previous->getStartingVertex() &&
             he->getStartingVertex() != ear->getStartingVertex() &&
             he->getStartingVertex() != next->getStartingVertex() &&
             isLeftOrOn(previous, ear, he) && isLeftOrOn(ear, next, he) &&
             isLeftOrOn(next, previous, he) ) {
            return FALSE;
        }
    }
    return TRUE;
}

BOOLEAN FaceTriangulator::isLeftOrOn(_PolyhedralBoundedSolidHalfEdge* a,
    _PolyhedralBoundedSolidHalfEdge* b,
    _PolyhedralBoundedSolidHalfEdge* p) const
{
    return turn(position(a), position(b), position(p)) >=
        -numericContext.epsilon() *
        position(b).subtract(position(a)).length();
}
