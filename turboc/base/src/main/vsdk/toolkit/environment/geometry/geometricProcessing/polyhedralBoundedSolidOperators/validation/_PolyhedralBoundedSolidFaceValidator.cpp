#include <stddef.h>
#include <math.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/validation/_PolyhedralBoundedSolidFaceValidator.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidGeometricValidator.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.h"
#include "java/lang/Math.h"


class FaceSegment {
private:
    Vector3Dd start;
    Vector3Dd end;

public:
    /// Needed by the storage of `ArrayList`
    // Only used by ArrayList
    FaceSegment() : start(), end() {}

    FaceSegment(const Vector3Dd& start, const Vector3Dd& end)
        : start(start), end(end) {}

    BOOLEAN sharesEndpointWith(const FaceSegment& other, double tolerance) const
    {
        return start.subtract(other.start).length() <= tolerance ||
            start.subtract(other.end).length() <= tolerance ||
            end.subtract(other.start).length() <= tolerance ||
            end.subtract(other.end).length() <= tolerance;
    }

    const Vector3Dd& getStart() const { return start; }
    const Vector3Dd& getEnd() const { return end; }
};

static double clamp(double value, double min, double max)
{
    if ( value < min ) {
        return min;
    }
    if ( value > max ) {
        return max;
    }
    return value;
}

/// BORROW: `faceRef`: valid during the call; never deleted here.
static ArrayList<FaceSegment> collectFaceSegments(_PolyhedralBoundedSolidFace* faceRef)
{
    ArrayList<FaceSegment> segments;
    for ( long i = 0; i < faceRef->getBoundariesList().size(); i++ ) {
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidLoop* loopRef = faceRef->getBoundariesList().get(i);
        /// BORROW: `nextRef`, result of `_PolyhedralBoundedSolidLoop::getBoundaryStartHalfEdge`;
        /// valid in this function; never deleted here.
        _PolyhedralBoundedSolidHalfEdge* heRef = loopRef->getBoundaryStartHalfEdge();
        if ( heRef == NULL ) {
            continue;
        }
        /// BORROW: `heRef`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidHalfEdge* startRef = heRef;
        do {
            /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::next`; valid in this function;
            /// never deleted here.
            _PolyhedralBoundedSolidHalfEdge* nextRef = heRef->next();
            if ( nextRef == NULL ) {
                break;
            }
            segments.add(FaceSegment(heRef->getStartingVertex()->getPosition(),
                nextRef->getStartingVertex()->getPosition()));
            heRef = nextRef;
        } while ( heRef != startRef );
    }
    return segments;
}

static double segmentDistance(const Vector3Dd& p1, const Vector3Dd& q1,
                       const Vector3Dd& p2, const Vector3Dd& q2)
{
    Vector3Dd d1 = q1.subtract(p1);
    Vector3Dd d2 = q2.subtract(p2);
    Vector3Dd r = p1.subtract(p2);
    double a = d1.dotProduct(d1);
    double e = d2.dotProduct(d2);
    double f = d2.dotProduct(r);
    double s;
    double t;

    if ( a <= VSDK::EPSILON && e <= VSDK::EPSILON ) {
        return p1.subtract(p2).length();
    }
    if ( a <= VSDK::EPSILON ) {
        s = 0.0;
        t = clamp(f / e, 0.0, 1.0);
    }
    else {
        double c = d1.dotProduct(r);
        if ( e <= VSDK::EPSILON ) {
            t = 0.0;
            s = clamp(-c / a, 0.0, 1.0);
        }
        else {
            double b = d1.dotProduct(d2);
            double denom = a * e - b * b;
            if ( denom != 0.0 ) {
                s = clamp((b * f - c * e) / denom, 0.0, 1.0);
            }
            else {
                s = 0.0;
            }
            t = (b * s + f) / e;
            if ( t < 0.0 ) {
                t = 0.0;
                s = clamp(-c / a, 0.0, 1.0);
            }
            else if ( t > 1.0 ) {
                t = 1.0;
                s = clamp((b - c) / a, 0.0, 1.0);
            }
        }
    }

    return p1.add(d1.multiply(s)).subtract(p2.add(d2.multiply(t))).length();
}


BOOLEAN _PolyhedralBoundedSolidFaceValidator::isSurfaceDegenerate(
    _PolyhedralBoundedSolidFace* faceRef)
{
    PolyhedralBoundedSolidNumericPolicy::ToleranceContext numericContext =
        PolyhedralBoundedSolidNumericPolicy::forFace(faceRef);
    ArrayList<Vector3Dd> points;
    if ( !PolyhedralBoundedSolidGeometricValidator::extractPointsFromFace(
             faceRef, points) ||
         !PolyhedralBoundedSolidGeometricValidator
             ::validateFacePointsAreCoplanar(points, numericContext) ) {
        return TRUE;
    }
    if ( faceArea(faceRef) <= numericContext.bigEpsilon() *
         numericContext.bigEpsilon() ) {
        return TRUE;
    }
    return hasCloseNonAdjacentEdges(faceRef, numericContext);
}

double _PolyhedralBoundedSolidFaceValidator::faceArea(
    _PolyhedralBoundedSolidFace* faceRef)
{
    double area = 0.0;
    for ( long i = 0; i < faceRef->getBoundariesList().size(); i++ ) {
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidLoop* loopRef = faceRef->getBoundariesList().get(i);
        /// BORROW: `nextRef`, result of `_PolyhedralBoundedSolidLoop::getBoundaryStartHalfEdge`;
        /// valid in this function; never deleted here.
        _PolyhedralBoundedSolidHalfEdge* heRef = loopRef->getBoundaryStartHalfEdge();
        if ( heRef == NULL ) {
            continue;
        }
        /// BORROW: `heRef`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidHalfEdge* startRef = heRef;
        Vector3Dd vectorArea;
        do {
            /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::next`; valid in this function;
            /// never deleted here.
            _PolyhedralBoundedSolidHalfEdge* nextRef = heRef->next();
            if ( nextRef == NULL ) {
                break;
            }
            vectorArea = vectorArea.add(
                heRef->getStartingVertex()->getPosition().crossProduct(
                    nextRef->getStartingVertex()->getPosition()));
            heRef = nextRef;
        } while ( heRef != startRef );
        area += 0.5 * vectorArea.length();
    }
    return area;
}

BOOLEAN _PolyhedralBoundedSolidFaceValidator::hasCloseNonAdjacentEdges(
    _PolyhedralBoundedSolidFace* faceRef,
    const PolyhedralBoundedSolidNumericPolicy::ToleranceContext& numericContext)
{
    ArrayList<FaceSegment> segments = collectFaceSegments(faceRef);
    double tolerance = Math::max(numericContext.bigEpsilon() * 10.0,
        numericContext.modelScale() * 1.0e-5);
    for ( long i = 0; i < segments.size(); i++ ) {
        for ( long j = i + 1; j < segments.size(); j++ ) {
            const FaceSegment& a = segments.get(i);
            const FaceSegment& b = segments.get(j);
            if ( a.sharesEndpointWith(b, numericContext.bigEpsilon()) ) {
                continue;
            }
            if ( segmentDistance(a.getStart(), a.getEnd(), b.getStart(), b.getEnd()) <=
                 tolerance ) {
                return TRUE;
            }
        }
    }
    return FALSE;
}
