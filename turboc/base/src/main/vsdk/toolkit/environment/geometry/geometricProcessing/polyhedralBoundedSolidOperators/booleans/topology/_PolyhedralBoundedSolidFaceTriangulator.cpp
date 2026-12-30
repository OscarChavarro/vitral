#include <float.h>

#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/topology/_PolyhedralBoundedSolidFaceTriangulator.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidEulerOperators.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.h"

typedef _PolyhedralBoundedSolidFaceTriangulator FaceTriangulator;

_PolyhedralBoundedSolidFaceTriangulator::_PolyhedralBoundedSolidFaceTriangulator(
    PolyhedralBoundedSolid* solidRef, _PolyhedralBoundedSolidFace* faceRef,
    const Vector3Dd& normal)
    : solidRef(solidRef), faceRef(faceRef),
      numericContext(PolyhedralBoundedSolidNumericPolicy::forFace(faceRef)),
      normal(normal)
{
}

int FaceTriangulator::triangulate(PolyhedralBoundedSolid* solidRef,
    _PolyhedralBoundedSolidFace* faceRef)
{
    Vector3Dd normal;

    if ( !meanNormal(faceRef->getBoundariesList().get(0), &normal) ) {
        return 0;
    }
    _PolyhedralBoundedSolidFaceTriangulator triangulator(solidRef, faceRef, normal);
    if ( !triangulator.joinRings() ) {
        return 0;
    }
    return triangulator.cutEars();
}

/**
Unit vector of the area of the loop (Newell).
@return false (Java null) without area
*/
BOOLEAN FaceTriangulator::meanNormal(_PolyhedralBoundedSolidLoop* loopRef,
    Vector3Dd* outRef)
{
    Vector3Dd origin = loopRef->getBoundaryStartHalfEdge()->getStartingVertex()->getPosition();
    Vector3Dd area(0, 0, 0);
    /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::next`, result of
    /// `_PolyhedralBoundedSolidLoop::getBoundaryStartHalfEdge`; valid in this function; never
    /// deleted here.
    _PolyhedralBoundedSolidHalfEdge* heRef = loopRef->getBoundaryStartHalfEdge();

    do {
        area = area.add(position(heRef).subtract(origin).crossProduct(
            position(heRef->next()).subtract(origin)));
        heRef = heRef->next();
    } while ( heRef != loopRef->getBoundaryStartHalfEdge() );
    if ( !(area.length() > 0.0) ) {
        return FALSE;
    }
    *outRef = area.multiply(1.0 / area.length());
    return TRUE;
}

const Vector3Dd& FaceTriangulator::position(
    _PolyhedralBoundedSolidHalfEdge* heRef)
{
    return heRef->getStartingVertex()->getPosition();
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
    while ( faceRef->getBoundariesList().size() > 1 ) {
        /// BORROW: `outerRef`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidHalfEdge* bestOuterRef = NULL;
        /// BORROW: `innerRef`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidHalfEdge* bestInnerRef = NULL;
        double best = DBL_MAX;
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidLoop* outerLoopRef = faceRef->getBoundariesList().get(0);
        int i;
        int j;
        int k;

        for ( i = 1; i < faceRef->getBoundariesList().size(); i++ ) {
            /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted
            /// here.
            _PolyhedralBoundedSolidLoop* ringRef = faceRef->getBoundariesList().get(i);
            for ( j = 0; j < outerLoopRef->getHalfEdgesList().size(); j++ ) {
                for ( k = 0; k < ringRef->getHalfEdgesList().size(); k++ ) {
                    /// BORROW: result of `CircularArrayList::get`; valid in this function; never
                    /// deleted here.
                    _PolyhedralBoundedSolidHalfEdge* outerRef =
                        outerLoopRef->getHalfEdgesList().get(j);
                    /// BORROW: result of `CircularArrayList::get`; valid in this function; never
                    /// deleted here.
                    _PolyhedralBoundedSolidHalfEdge* innerRef =
                        ringRef->getHalfEdgesList().get(k);
                    double length = position(outerRef).subtract(
                        position(innerRef)).length();
                    if ( length < best &&
                         pointsInside(outerRef, position(innerRef)) &&
                         isFree(outerRef, innerRef) ) {
                        best = length;
                        bestOuterRef = outerRef;
                        bestInnerRef = innerRef;
                    }
                }
            }
        }
        if ( bestOuterRef == NULL ) {
            return FALSE;
        }
        PolyhedralBoundedSolidEulerOperators::lmekr(solidRef, bestOuterRef,
            bestInnerRef);
    }
    return TRUE;
}

/** True when `target` is in the angle of the loop at the start of `heRef`. */
BOOLEAN FaceTriangulator::pointsInside(_PolyhedralBoundedSolidHalfEdge* heRef,
    const Vector3Dd& target) const
{
    Vector3Dd before = position(heRef->previous());
    Vector3Dd corner = position(heRef);
    Vector3Dd after = position(heRef->next());
    BOOLEAN leftOfAfter = turn(corner, after, target) > 0.0;
    BOOLEAN leftOfBefore = turn(before, corner, target) > 0.0;

    return turn(before, corner, after) >= 0.0 ?
        leftOfAfter && leftOfBefore : leftOfAfter || leftOfBefore;
}

/** True when no edge of the face touches the segment between two ends. */
BOOLEAN FaceTriangulator::isFree(_PolyhedralBoundedSolidHalfEdge* outerRef,
    _PolyhedralBoundedSolidHalfEdge* innerRef) const
{
    Vector3Dd a = position(outerRef);
    Vector3Dd b = position(innerRef);
    int i;
    int j;

    for ( i = 0; i < faceRef->getBoundariesList().size(); i++ ) {
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidLoop* loopRef = faceRef->getBoundariesList().get(i);
        for ( j = 0; j < loopRef->getHalfEdgesList().size(); j++ ) {
            /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted
            /// here.
            _PolyhedralBoundedSolidHalfEdge* heRef = loopRef->getHalfEdgesList().get(j);
            if ( isEnd(heRef, outerRef, innerRef) ||
                 isEnd(heRef->next(), outerRef, innerRef) ) {
                continue;
            }
            Vector3Dd c = position(heRef);
            Vector3Dd d = position(heRef->next());
            if ( turn(a, b, c) * turn(a, b, d) <= 0.0 &&
                 turn(c, d, a) * turn(c, d, b) <= 0.0 ) {
                return FALSE;
            }
        }
    }
    return TRUE;
}

BOOLEAN FaceTriangulator::isEnd(_PolyhedralBoundedSolidHalfEdge* heRef,
    _PolyhedralBoundedSolidHalfEdge* outerRef,
    _PolyhedralBoundedSolidHalfEdge* innerRef)
{
    return heRef->getStartingVertex() == outerRef->getStartingVertex() ||
        heRef->getStartingVertex() == innerRef->getStartingVertex();
}

//= Ears ===================================================================

int FaceTriangulator::cutEars()
{
    /// BORROW: `nextRef`, result of `_PolyhedralBoundedSolidLoop::getBoundaryStartHalfEdge`; valid
    /// in this function; never deleted here.
    _PolyhedralBoundedSolidHalfEdge* startRef =
        faceRef->getBoundariesList().get(0)->getBoundaryStartHalfEdge();
    int added = 0;

    while ( startRef->getParentLoop()->getHalfEdgesList().size() > 3 ) {
        /// BORROW: result of `_PolyhedralBoundedSolidFaceTriangulator::findEar`; valid in this
        /// function; never deleted here.
        _PolyhedralBoundedSolidHalfEdge* earRef = findEar(startRef);
        if ( earRef == NULL ) {
            return added;
        }
        /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::next`; valid in this function; never
        /// deleted here.
        _PolyhedralBoundedSolidHalfEdge* nextRef = earRef->next();
        if ( PolyhedralBoundedSolidEulerOperators::lmef(solidRef, nextRef,
                 earRef->previous(), solidRef->getMaxFaceId() + 1) == NULL ) {
            return added;
        }
        added++;
        startRef = nextRef;
    }
    return added;
}

/**
The first ear whose triangle has well separated sides, or else the one
with the widest angle. The triangle of an ear is inside the face.
*/
_PolyhedralBoundedSolidHalfEdge* FaceTriangulator::findEar(
    _PolyhedralBoundedSolidHalfEdge* startRef) const
{
    /// BORROW: parameter `startRef`, result of `_PolyhedralBoundedSolidHalfEdge::next`; valid in
    /// this function; never deleted here.
    _PolyhedralBoundedSolidHalfEdge* heRef = startRef;
    /// BORROW: `heRef`; valid in this function; never deleted here.
    _PolyhedralBoundedSolidHalfEdge* bestRef = NULL;
    double bestSine = 0.0;

    do {
        double sine = sineOfEar(heRef);
        if ( sine > bestSine && isEmpty(heRef) ) {
            if ( sine > numericContext.unitVectorTolerance() * 10.0 ) {
                return heRef;
            }
            bestSine = sine;
            bestRef = heRef;
        }
        heRef = heRef->next();
    } while ( heRef != startRef );
    return bestRef;
}

/** Sine of the smallest angle of the ear, 0 when it is not convex. */
double FaceTriangulator::sineOfEar(_PolyhedralBoundedSolidHalfEdge* heRef) const
{
    Vector3Dd a = position(heRef->previous());
    Vector3Dd b = position(heRef);
    Vector3Dd c = position(heRef->next());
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
BOOLEAN FaceTriangulator::isEmpty(_PolyhedralBoundedSolidHalfEdge* earRef) const
{
    /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::previous`; valid in this function; never
    /// deleted here.
    _PolyhedralBoundedSolidHalfEdge* previousRef = earRef->previous();
    /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::next`; valid in this function; never
    /// deleted here.
    _PolyhedralBoundedSolidHalfEdge* nextRef = earRef->next();
    /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::next`; valid in this function; never
    /// deleted here.
    _PolyhedralBoundedSolidHalfEdge* heRef = nextRef->next();

    for ( ; heRef != previousRef; heRef = heRef->next() ) {
        if ( heRef->getStartingVertex() != previousRef->getStartingVertex() &&
             heRef->getStartingVertex() != earRef->getStartingVertex() &&
             heRef->getStartingVertex() != nextRef->getStartingVertex() &&
             isLeftOrOn(previousRef, earRef, heRef) && isLeftOrOn(earRef, nextRef, heRef) &&
             isLeftOrOn(nextRef, previousRef, heRef) ) {
            return FALSE;
        }
    }
    return TRUE;
}

BOOLEAN FaceTriangulator::isLeftOrOn(_PolyhedralBoundedSolidHalfEdge* aRef,
    _PolyhedralBoundedSolidHalfEdge* bRef,
    _PolyhedralBoundedSolidHalfEdge* pRef) const
{
    return turn(position(aRef), position(bRef), position(pRef)) >=
        -numericContext.epsilon() *
        position(bRef).subtract(position(aRef)).length();
}
