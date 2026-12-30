#include <float.h>
#include <math.h>
#include <stdio.h>

#include "java/lang/Boolean.h"
#include "java/lang/Double.h"
#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/mathCore/statistics/PolyhedralBoundedSolidStatistics.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/_PolyhedralBoundedSolidOperator.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/fallbacks/_PolyhedralBoundedSolidIdNamespace.h"
#include "vsdk/toolkit/environment/geometry/surface/InfinitePlane.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidEulerOperators.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.h"
#include "vsdk/toolkit/common/Cpp98Support.h"

PolyhedralBoundedSolidNumericPolicy::ToleranceContext
    _PolyhedralBoundedSolidOperator::numericContext =
    PolyhedralBoundedSolidNumericPolicy::defaultContext();

_PolyhedralBoundedSolidIdNamespace* _PolyhedralBoundedSolidOperator::idNamespaceRef =
    NULL;


/**
The outer loop of a face as `_RingSideTest` needs it (Java private nested
class `_OuterLoopShadow`).
*/
class _OuterLoopShadow {
private:
    /** False when the loop has no start half-edge or is not closed. */
    BOOLEAN walkable;
    /** False when the face has no plane. */
    BOOLEAN planar;
    int dropAxis;
    ArrayList<Vector3Dd> points;
    ArrayList<double> u;
    ArrayList<double> v;

public:
    /// BORROW: `fRef`: valid during the call; never deleted here.
    explicit _OuterLoopShadow(_PolyhedralBoundedSolidFace* fRef);
    double clearance(const Vector3Dd& point) const;
    int contains(const Vector3Dd& point) const;
};

/**
Side of a face division on which a ring clearly lies, for many rings of the
same division (Java private nested class `_RingSideTest`).
*/
class _RingSideTest {
private:
    /// ARENA: face of the solid's `polygonsList`; deleted with the solid.
    _PolyhedralBoundedSolidFace* firstFaceRef;
    /// ARENA: face of the solid's `polygonsList`; deleted with the solid.
    _PolyhedralBoundedSolidFace* secondFaceRef;
    /// OWN: deleted in `_RingSideTest::~_RingSideTest`.
    _OuterLoopShadow* shadow1;
    /// OWN: deleted in `_RingSideTest::~_RingSideTest`.
    _OuterLoopShadow* shadow2;
    double tolerance;

    _RingSideTest(const _RingSideTest& other);
    _RingSideTest& operator=(const _RingSideTest& other);

public:
    /// ARENA: `f1Ref`, `f2Ref`: face of the solid's `polygonsList`; deleted with the solid.
    _RingSideTest(_PolyhedralBoundedSolidFace* f1Ref,
        _PolyhedralBoundedSolidFace* f2Ref);
    ~_RingSideTest();
    /// BORROW: `lRef`: valid during the call; never deleted here.
    int side(_PolyhedralBoundedSolidLoop* lRef);
};

/// Name of the system property that enables the pipeline traces
/// BORROW: string constant; never deleted.
static const char* const TRACE_PIPELINE_SUMMARY = "vsdk.setop.tracePipelineSummary";

/// BORROW: `eRef`: valid during the call; never deleted here.
static BOOLEAN searchForEdge(CircularArrayList<_PolyhedralBoundedSolidEdge*>& l,
                   _PolyhedralBoundedSolidEdge* eRef)
{
    long i;

    for ( i = 0; i < l.size(); i++ ) {
        if ( l.get(i) == eRef ) return TRUE;
    }
    return FALSE;
}

/// BORROW: `vRef`: valid during the call; never deleted here.
static BOOLEAN searchForVertex(CircularArrayList<_PolyhedralBoundedSolidVertex*>& l,
                     _PolyhedralBoundedSolidVertex* vRef)
{
    long i;

    for ( i = 0; i < l.size(); i++ ) {
        if ( l.get(i) == vRef ) return TRUE;
    }
    return FALSE;
}

/// BORROW (return): string constant; never deleted by the caller.
static const char* booleanName(BOOLEAN value)
{
    return value ? "true" : "false";
}


void _PolyhedralBoundedSolidOperator::setNumericContext(
    const PolyhedralBoundedSolidNumericPolicy::ToleranceContext* contextRef)
{
    if ( contextRef == NULL ) {
        numericContext = PolyhedralBoundedSolidNumericPolicy::defaultContext();
    }
    else {
        numericContext = *contextRef;
    }
}

void _PolyhedralBoundedSolidOperator::setIdNamespace(
    _PolyhedralBoundedSolidIdNamespace* nsRef)
{
    idNamespaceRef = nsRef;
}

BOOLEAN _PolyhedralBoundedSolidOperator::neighbor(
    _PolyhedralBoundedSolidHalfEdge* h1Ref, _PolyhedralBoundedSolidHalfEdge* h2Ref)
{
    return (h1Ref->getParentLoop()->getParentFace() == h2Ref->getParentLoop()->getParentFace()) &&
        ( (
          h1Ref == h1Ref->getParentEdge()->getRightHalf() && h2Ref == h2Ref->getParentEdge()->getLeftHalf()
          ) ||
          (
          h1Ref == h1Ref->getParentEdge()->getLeftHalf() && h2Ref == h2Ref->getParentEdge()->getRightHalf()
          ) );
}

void _PolyhedralBoundedSolidOperator::cleanup(PolyhedralBoundedSolid* sRef)
{
    long i;
    long j;
    /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
    _PolyhedralBoundedSolidFace* fRef;
    /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
    _PolyhedralBoundedSolidLoop* lRef;
    /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::next`, result of
    /// `_PolyhedralBoundedSolidLoop::getBoundaryStartHalfEdge`; valid in this function; never
    /// deleted here.
    _PolyhedralBoundedSolidHalfEdge* heRef;

    for ( i = 0; i < sRef->getPolygonsList().size(); i++ ) {
        fRef = sRef->getPolygonsList().get(i);
        for ( j = 0; j < fRef->getBoundariesList().size(); j++ ) {
            lRef = fRef->getBoundariesList().get(j);
            heRef = lRef->getBoundaryStartHalfEdge();
            do {
                //
                if ( !searchForEdge(sRef->getEdgesList(), heRef->getParentEdge()) ) {
                    sRef->getEdgesList().add(heRef->getParentEdge());
                }
                if ( !searchForVertex(sRef->getVerticesList(), heRef->getStartingVertex()) ) {
                    sRef->getVerticesList().add(heRef->getStartingVertex());
                    heRef->getStartingVertex()->setEmanatingHalfEdge(heRef);
                }
                //
                heRef = heRef->next();
            } while( heRef != lRef->getBoundaryStartHalfEdge() );
        }
    }
}

void _PolyhedralBoundedSolidOperator::movefac(_PolyhedralBoundedSolidFace* fRef,
                                              PolyhedralBoundedSolid* sRef)
{
    /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
    _PolyhedralBoundedSolidLoop* lRef;
    /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::next`, result of
    /// `_PolyhedralBoundedSolidLoop::getBoundaryStartHalfEdge`; valid in this function; never
    /// deleted here.
    _PolyhedralBoundedSolidHalfEdge* heRef;
    /// BORROW: result of `_PolyhedralBoundedSolidLoop::getParentFace`; valid in this function;
    /// never deleted here.
    _PolyhedralBoundedSolidFace* f2Ref;
    long i;

    if ( !canMoveFace(fRef) ) {
        return;
    }

    fRef->getParentSolid()->getPolygonsList().locateWindowAtElem(fRef);
    fRef->getParentSolid()->getPolygonsList().removeElemAtWindow();
    sRef->getPolygonsList().add(fRef);
    fRef->setParentSolid(sRef);

    for ( i = 0; i < fRef->getBoundariesList().size(); i++ ) {
        lRef = fRef->getBoundariesList().get(i);
        heRef = lRef->getBoundaryStartHalfEdge();
        do {
            /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::mirrorHalfEdge`; valid in this
            /// function; never deleted here.
            _PolyhedralBoundedSolidHalfEdge* mirrorRef = heRef->mirrorHalfEdge();
            if ( mirrorRef == NULL || mirrorRef->getParentLoop() == NULL ||
                 mirrorRef->getParentLoop()->getParentFace() == NULL ) {
                heRef = heRef->next();
                continue;
            }
            f2Ref = mirrorRef->getParentLoop()->getParentFace();
            if ( f2Ref->getParentSolid() != sRef && canMoveFace(f2Ref) ) {
                movefac(f2Ref, sRef);
            }
            heRef = heRef->next();
        } while( heRef != lRef->getBoundaryStartHalfEdge() );
    }
}

BOOLEAN _PolyhedralBoundedSolidOperator::canMoveFace(_PolyhedralBoundedSolidFace* fRef)
{
    long i;

    if ( fRef == NULL ) {
        return FALSE;
    }
    for ( i = 0; i < fRef->getBoundariesList().size(); i++ ) {
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidLoop* lRef = fRef->getBoundariesList().get(i);
        /// BORROW: result of `_PolyhedralBoundedSolidLoop::getBoundaryStartHalfEdge`; valid in this
        /// function; never deleted here.
        _PolyhedralBoundedSolidHalfEdge* startRef;
        /// BORROW: `startRef`, result of `_PolyhedralBoundedSolidHalfEdge::next`; valid in this
        /// function; never deleted here.
        _PolyhedralBoundedSolidHalfEdge* heRef;
        long guard;

        if ( lRef == NULL || lRef->getBoundaryStartHalfEdge() == NULL ) {
            return FALSE;
        }
        startRef = lRef->getBoundaryStartHalfEdge();
        heRef = startRef;
        guard = 0;
        do {
            if ( heRef == NULL ||
                 heRef->getParentEdge() == NULL ||
                 heRef->getParentLoop() == NULL ||
                 heRef->getStartingVertex() == NULL ||
                 heRef->mirrorHalfEdge() == NULL ||
                 heRef->next() == NULL ) {
                return FALSE;
            }
            heRef = heRef->next();
            guard++;
        } while ( heRef != startRef && guard <= lRef->getHalfEdgesList().size() + 1 );
        if ( heRef != startRef ) {
            return FALSE;
        }
    }
    return TRUE;
}

/**
Moves those rings of `f1Ref` that do not lie within its outer loop to
`f2Ref`.
This procedure is used on the splitter and set operator algorithms to
ensure that after a face has been divided by a MEF, all loops will end up
in the correct halves.
This is an answer to problem [MANT1988].13.5. Its use in the context of
the splitter algorithm is briefly described on section [MANT1988].14.7.2.
*/
void _PolyhedralBoundedSolidOperator::laringmv(_PolyhedralBoundedSolidFace* f1Ref,
                                               _PolyhedralBoundedSolidFace* f2Ref)
{
    laringmv(f1Ref, f2Ref, NULL);
}

/**
As `laringmv(f1, f2)` but never moves `keepRef`. `join` passes the remainder
of an inner ring it has just divided: that remainder is the hole the
section polygon leaves in `f1Ref`, while the divided-off part became the
outer loop of `f2Ref` (the disk). Both coincide geometrically, so no
containment test can tell them apart; topology does (Fable5.2Analysis.md
defect B-01).
*/
void _PolyhedralBoundedSolidOperator::laringmv(_PolyhedralBoundedSolidFace* f1Ref,
                                               _PolyhedralBoundedSolidFace* f2Ref,
                                               _PolyhedralBoundedSolidLoop* keepRef)
{
    /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
    _PolyhedralBoundedSolidLoop* lRef;
    long i;

    // [MANT1988].13.5 moves the rings that are not inside the outer loop
    // of `f1`. A ring clearly inside `f1` only (_RingSideTest) stays;
    // every other ring follows the legacy rule and moves to `f2`. A
    // containment test for every ring was tried (mythosPlan Phase 3) and
    // regressed reference flows: mid-connect loops are not simple
    // regions and pending strut rings usually sit on the dividing chord,
    // so only unambiguous geometry overrides the legacy rule.
    _RingSideTest sides(f1Ref, f2Ref);
    for ( i = 1; i < f1Ref->getBoundariesList().size(); i++ ) {
        lRef = f1Ref->getBoundariesList().get(i);
        if ( lRef == keepRef ) {
            continue;
        }
        if ( Boolean::getBoolean(TRACE_PIPELINE_SUMMARY) ) {
            traceRingMoveShadowDecision(f1Ref, f2Ref, lRef,
                String("laringmv MOVE wouldMove=") +
                booleanName(ringBelongsToOtherHalf(f1Ref, f2Ref, lRef)));
        }
        if ( sides.side(lRef) == 1 ) {
            continue;
        }
        if ( PolyhedralBoundedSolidEulerOperators::lringmv(f1Ref->getParentSolid(), lRef, f2Ref, FALSE) ) {
            i--;
        }
    }
}

/**
Decides on which side of a face division a pending ring belongs
([MANT1988].13.5, completed): after a `lmef` divides a face into
`f1Ref` (keeping the old outer loop side) and `f2Ref`, a ring belongs to the
half whose region geometrically contains its representative point.
Containment is evaluated by 2D parity against each half's outer loop on
the dominant projection plane. The three observed regimes (mythosPlan
Phase 3 shadow study):
- Chord division (regions disjoint): exactly one parity test is true
  — the ring follows it. This keeps cusp-region strut rings with
  their junction partners instead of stranding them.
- Interior closed curve (one region nested in the other): both tests
  are true for rings in the nested region; the nested half wins
  (decided by testing one vertex of f2's outer loop against f1's).
- Ring on the dividing boundary (zero clearance: the common
  single-chord pending strut): both tests are unreliable/false —
  the legacy behavior (move to `f2Ref`) is preserved.
@param f1Ref face that kept the original outer loop side
@param f2Ref face created by the division
@param lRef pending ring currently parented by `f1Ref`
@return true when the ring must move to `f2Ref`
*/
BOOLEAN _PolyhedralBoundedSolidOperator::ringBelongsToOtherHalf(
    _PolyhedralBoundedSolidFace* f1Ref,
    _PolyhedralBoundedSolidFace* f2Ref,
    _PolyhedralBoundedSolidLoop* lRef)
{
    if ( f1Ref == NULL || f2Ref == NULL || lRef == NULL ||
         lRef->getBoundaryStartHalfEdge() == NULL ||
         lRef->getBoundaryStartHalfEdge()->getStartingVertex() == NULL ) {
        return TRUE;
    }
    Vector3Dd point = lRef->getBoundaryStartHalfEdge()->getStartingVertex()->getPosition();
    int insideF1 = outerLoopParityContains(f1Ref, point);
    int insideF2 = outerLoopParityContains(f2Ref, point);
    if ( insideF1 < 0 || insideF2 < 0 ) {
        return TRUE;
    }
    if ( insideF1 != insideF2 ) {
        return insideF2 == 1;
    }
    if ( insideF1 == 1 ) {
        // Nested halves: the ring belongs to the inner region. Decide
        // which outer loop is nested by testing a representative vertex
        // of f2's outer loop against f1's outer loop.
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidLoop* f2OuterRef = f2Ref->getBoundariesList().size() > 0
            ? f2Ref->getBoundariesList().get(0) : NULL;
        if ( f2OuterRef == NULL || f2OuterRef->getBoundaryStartHalfEdge() == NULL ||
             f2OuterRef->getBoundaryStartHalfEdge()->getStartingVertex() == NULL ) {
            return TRUE;
        }
        int f2NestedInF1 = outerLoopParityContains(f1Ref,
            f2OuterRef->getBoundaryStartHalfEdge()->getStartingVertex()->getPosition());
        if ( f2NestedInF1 < 0 ) {
            return TRUE;
        }
        return f2NestedInF1 == 1;
    }
    // Outside both (on the dividing boundary or degenerate): legacy.
    return TRUE;
}

/**
The outer loop of a face as `_RingSideTest` needs it: its vertices in
order and the coordinate dropped to project it. Built once per face, so
that testing many rings against the same division walks the loop and
computes the plane once (performance.md P-04). The answers are those of
`outerLoopParityContains`, and the distance from a point to the outer
loop (3D segments).
*/
_OuterLoopShadow::_OuterLoopShadow(_PolyhedralBoundedSolidFace* fRef)
{
    /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
    _PolyhedralBoundedSolidLoop* outerRef = fRef->getBoundariesList().get(0);
    /// BORROW: result of `_PolyhedralBoundedSolidLoop::getBoundaryStartHalfEdge`; valid in this
    /// function; never deleted here.
    _PolyhedralBoundedSolidHalfEdge* startRef = NULL;
    if ( outerRef != NULL ) {
        startRef = outerRef->getBoundaryStartHalfEdge();
    }
    /// BORROW: `startRef`, result of `_PolyhedralBoundedSolidHalfEdge::next`; valid in this
    /// function; never deleted here.
    _PolyhedralBoundedSolidHalfEdge* heRef = startRef;
    BOOLEAN closed = startRef != NULL;
    int guard = 0;

    while ( closed ) {
        if ( heRef->getStartingVertex() == NULL ) {
            closed = FALSE;
            break;
        }
        points.add(heRef->getStartingVertex()->getPosition());
        heRef = heRef->next();
        guard++;
        if ( heRef == NULL ) {
            closed = FALSE;
        }
        else if ( heRef == startRef || guard >= 100000 ) {
            break;
        }
    }
    walkable = closed;
    /// OWN: deleted in this function.
    InfinitePlane* plane = fRef->getContainingPlane();
    planar = plane != NULL;
    int axis = 2;
    if ( planar ) {
        Vector3Dd normal = plane->getNormal();
        double ax = fabs(normal.x());
        double ay = fabs(normal.y());
        double az = fabs(normal.z());
        if ( ax >= ay && ax >= az ) {
            axis = 0;
        }
        else if ( ay >= ax && ay >= az ) {
            axis = 1;
        }
    }
    delete plane;
    dropAxis = axis;
    for ( guard = 0; guard < points.size(); guard++ ) {
        u.add(_PolyhedralBoundedSolidOperator::shadowProjectedU(
            points.get(guard), dropAxis));
        v.add(_PolyhedralBoundedSolidOperator::shadowProjectedV(
            points.get(guard), dropAxis));
    }
}

/**
Distance from `point` to the outer loop (3D segments), on plain numbers: no
vector is allocated per segment.
*/
double _OuterLoopShadow::clearance(const Vector3Dd& point) const
{
    double best = DBL_MAX;
    double px = point.x();
    double py = point.y();
    double pz = point.z();
    long i;

    if ( !walkable ) {
        return 0.0;
    }
    for ( i = 0; i < points.size(); i++ ) {
        const Vector3Dd& a = points.get(i);
        const Vector3Dd& b = points.get((i + 1) % points.size());
        double abx = b.x() - a.x();
        double aby = b.y() - a.y();
        double abz = b.z() - a.z();
        double len2 = abx * abx + aby * aby + abz * abz;
        double t = 0.0;
        if ( len2 > 0.0 ) {
            t = ((px - a.x()) * abx + (py - a.y()) * aby +
                 (pz - a.z()) * abz) / len2;
        }
        t = Math::max(0.0, Math::min(1.0, t));
        double dx = px - (a.x() + abx * t);
        double dy = py - (a.y() + aby * t);
        double dz = pz - (a.z() + abz * t);
        best = Math::min(best, sqrt(dx * dx + dy * dy + dz * dz));
    }
    return best;
}

/**
As `outerLoopParityContains`: 1 / 0 parity result, or -1 when not
computable (Java returns a nullable `Boolean`).
*/
int _OuterLoopShadow::contains(const Vector3Dd& point) const
{
    double pu;
    double pv;
    BOOLEAN inside = FALSE;
    long i;

    if ( !planar || !walkable ) {
        return -1;
    }
    pu = _PolyhedralBoundedSolidOperator::shadowProjectedU(point, dropAxis);
    pv = _PolyhedralBoundedSolidOperator::shadowProjectedV(point, dropAxis);
    for ( i = 0; i < points.size(); i++ ) {
        long next = (i + 1) % points.size();
        if ( (v.get(i) > pv) != (v.get(next) > pv) ) {
            double crossingU = (u.get(next) - u.get(i)) * (pv - v.get(i)) /
                (v.get(next) - v.get(i)) + u.get(i);
            if ( pu < crossingU ) {
                inside = !inside;
            }
        }
    }
    if ( inside ) {
        return 1;
    }
    return 0;
}

/**
Side of a face division on which a ring clearly lies, for many rings of
    the same division: the two outer loops
and the tolerance are prepared once. Moving a ring from one face to the
other does not change their outer loops, so one instance serves a whole
pass over the rings.
*/
_RingSideTest::_RingSideTest(_PolyhedralBoundedSolidFace* f1Ref,
    _PolyhedralBoundedSolidFace* f2Ref)
    : firstFaceRef(f1Ref), secondFaceRef(f2Ref), shadow1(NULL), shadow2(NULL),
      tolerance(0.0)
{
}

_RingSideTest::~_RingSideTest()
{
    delete shadow1;
    delete shadow2;
}

/**
1 when the representative point of `lRef` is inside the outer loop of
the first face only, 2 when inside that of the second face only, both
times farther than the tolerance from either outer loop; 0 otherwise
(ambiguous: the caller keeps its legacy rule). A ring clearly inside one
region cannot belong to the other, whatever the shape of the loops in
the middle of the connect stage.
*/
int _RingSideTest::side(_PolyhedralBoundedSolidLoop* lRef)
{
    if ( lRef == NULL || lRef->getBoundaryStartHalfEdge() == NULL ||
         lRef->getBoundaryStartHalfEdge()->getStartingVertex() == NULL ||
         firstFaceRef->getBoundariesList().size() == 0 ||
         secondFaceRef->getBoundariesList().size() == 0 ||
         firstFaceRef->getBoundariesList().get(0) == lRef ||
         secondFaceRef->getBoundariesList().get(0) == lRef ) {
        return 0;
    }
    if ( shadow1 == NULL ) {
        shadow1 = new _OuterLoopShadow(firstFaceRef);
        shadow2 = new _OuterLoopShadow(secondFaceRef);
        tolerance = PolyhedralBoundedSolidNumericPolicy
            ::forSolid(firstFaceRef->getParentSolid()).bigEpsilon();
    }
    Vector3Dd point = lRef->getBoundaryStartHalfEdge()->getStartingVertex()->getPosition();
    if ( shadow1->clearance(point) <= tolerance ||
         shadow2->clearance(point) <= tolerance ) {
        return 0;
    }
    int in1 = shadow1->contains(point);
    int in2 = shadow2->contains(point);
    if ( in1 < 0 || in2 < 0 || in1 == in2 ) {
        return 0;
    }
    if ( in1 == 1 ) {
        return 1;
    }
    return 2;
}

/**
2D parity (ray crossing) containment of a point against the outer loop
of a face, on the dominant projection plane of the face normal.
@param fRef face whose outer loop is tested
@param point point to classify
@return 1 / 0 parity result, or -1 when not computable (Java returns a
nullable `Boolean`)
*/
int _PolyhedralBoundedSolidOperator::outerLoopParityContains(
    _PolyhedralBoundedSolidFace* fRef,
    const Vector3Dd& point)
{
    if ( fRef == NULL || fRef->getBoundariesList().size() == 0 ||
         fRef->hasContainingPlane() == FALSE ) {
        return -1;
    }
    /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
    _PolyhedralBoundedSolidLoop* outerLoopRef = fRef->getBoundariesList().get(0);
    if ( outerLoopRef == NULL || outerLoopRef->getBoundaryStartHalfEdge() == NULL ) {
        return -1;
    }

    Vector3Dd normal = fRef->containingPlaneNormal();
    double ax = Cpp98Support::abs(normal.x());
    double ay = Cpp98Support::abs(normal.y());
    double az = Cpp98Support::abs(normal.z());
    int dropAxis;
    if ( ax >= ay && ax >= az ) {
        dropAxis = 0;
    }
    else if ( ay >= ax && ay >= az ) {
        dropAxis = 1;
    }
    else {
        dropAxis = 2;
    }

    double pu = shadowProjectedU(point, dropAxis);
    double pv = shadowProjectedV(point, dropAxis);
    BOOLEAN inside = FALSE;
    int guard = 0;
    /// BORROW: result of `_PolyhedralBoundedSolidLoop::getBoundaryStartHalfEdge`; valid in this
    /// function; never deleted here.
    _PolyhedralBoundedSolidHalfEdge* startRef = outerLoopRef->getBoundaryStartHalfEdge();
    /// BORROW: `startRef`, `nextRef`; valid in this function; never deleted here.
    _PolyhedralBoundedSolidHalfEdge* heRef = startRef;
    do {
        /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::next`; valid in this function; never
        /// deleted here.
        _PolyhedralBoundedSolidHalfEdge* nextRef = heRef->next();
        if ( nextRef == NULL || heRef->getStartingVertex() == NULL ||
             nextRef->getStartingVertex() == NULL ) {
            return -1;
        }
        double au = shadowProjectedU(heRef->getStartingVertex()->getPosition(), dropAxis);
        double av = shadowProjectedV(heRef->getStartingVertex()->getPosition(), dropAxis);
        double bu = shadowProjectedU(nextRef->getStartingVertex()->getPosition(), dropAxis);
        double bv = shadowProjectedV(nextRef->getStartingVertex()->getPosition(), dropAxis);
        if ( (av > pv) != (bv > pv) ) {
            double crossingU = (bu - au) * (pv - av) / (bv - av) + au;
            if ( pu < crossingU ) {
                inside = !inside;
            }
        }
        heRef = nextRef;
        guard++;
    } while ( heRef != startRef && guard < 100000 );
    return inside ? 1 : 0;
}

/**
Diagnostic shadow for the ring redistribution decision (mythosPlan
Phase 3): computes — without changing behavior — whether the ring's
representative point lies inside `f1Ref`'s outer loop (2D parity on the
dominant projection plane) and its clearance from the outer-loop edges,
then logs one line when the pipeline trace property is set. The legacy
behavior (move every ring to `f2Ref`) is preserved by the caller; this
trace exists to map where that behavior is load-bearing versus where it
mis-parents pending null-edge strut rings (crescent-cusp faces).
@param f1Ref face whose rings are being redistributed
@param f2Ref destination face of the legacy unconditional move
@param lRef ring about to be moved
*/
void _PolyhedralBoundedSolidOperator::traceRingMoveShadowDecision(
    _PolyhedralBoundedSolidFace* f1Ref,
    _PolyhedralBoundedSolidFace* f2Ref,
    _PolyhedralBoundedSolidLoop* lRef,
    const String& site)
{
    if ( !Boolean::getBoolean(TRACE_PIPELINE_SUMMARY) ) {
        return;
    }
    if ( f1Ref == NULL || f2Ref == NULL || lRef == NULL ||
         f1Ref->getBoundariesList().size() == 0 ||
         lRef->getBoundaryStartHalfEdge() == NULL ||
         lRef->getBoundaryStartHalfEdge()->getStartingVertex() == NULL ||
         f1Ref->hasContainingPlane() == FALSE ) {
#ifdef __TURBOC__
        // TCC 3.0 cannot destroy a String temporary selected by ?: inside a
        // varargs call.  Materialize both alternatives before printf.
        String f1Text = "?";
        String f2Text = "?";
        if ( f1Ref != NULL ) f1Text = Cpp98Support::toString(f1Ref->getId());
        if ( f2Ref != NULL ) f2Text = Cpp98Support::toString(f2Ref->getId());
        printf("[LARINGMV] f1=%s f2=%s ring=untestable site=%s\n",
            f1Text.c_str(), f2Text.c_str(), site.c_str());
#else
        printf("[LARINGMV] f1=%s f2=%s ring=untestable site=%s\n",
            f1Ref == NULL ? "?" : Cpp98Support::toString(f1Ref->getId()).c_str(),
            f2Ref == NULL ? "?" : Cpp98Support::toString(f2Ref->getId()).c_str(),
            site.c_str());
#endif
        return;
    }
    /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
    _PolyhedralBoundedSolidLoop* outerLoopRef = f1Ref->getBoundariesList().get(0);
    if ( outerLoopRef == lRef || outerLoopRef->getBoundaryStartHalfEdge() == NULL ) {
        printf("[LARINGMV] f1=%d f2=%d ring=outer? site=%s\n", f1Ref->getId(), f2Ref->getId(),
            site.c_str());
        return;
    }

    Vector3Dd normal = f1Ref->containingPlaneNormal();
    double ax = Cpp98Support::abs(normal.x());
    double ay = Cpp98Support::abs(normal.y());
    double az = Cpp98Support::abs(normal.z());
    int dropAxis;
    if ( ax >= ay && ax >= az ) {
        dropAxis = 0;
    }
    else if ( ay >= ax && ay >= az ) {
        dropAxis = 1;
    }
    else {
        dropAxis = 2;
    }

    Vector3Dd point = lRef->getBoundaryStartHalfEdge()->getStartingVertex()->getPosition();
    double pu = shadowProjectedU(point, dropAxis);
    double pv = shadowProjectedV(point, dropAxis);

    BOOLEAN inside = FALSE;
    double minClearance = DBL_MAX;
    int outerSize = 0;
    /// BORROW: result of `_PolyhedralBoundedSolidLoop::getBoundaryStartHalfEdge`; valid in this
    /// function; never deleted here.
    _PolyhedralBoundedSolidHalfEdge* startRef = outerLoopRef->getBoundaryStartHalfEdge();
    /// BORROW: `startRef`, `nextRef`; valid in this function; never deleted here.
    _PolyhedralBoundedSolidHalfEdge* heRef = startRef;
    BOOLEAN walkable = TRUE;
    do {
        /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::next`; valid in this function; never
        /// deleted here.
        _PolyhedralBoundedSolidHalfEdge* nextRef = heRef->next();
        if ( nextRef == NULL || heRef->getStartingVertex() == NULL ||
             nextRef->getStartingVertex() == NULL ) {
            walkable = FALSE;
            break;
        }
        double au = shadowProjectedU(heRef->getStartingVertex()->getPosition(), dropAxis);
        double av = shadowProjectedV(heRef->getStartingVertex()->getPosition(), dropAxis);
        double bu = shadowProjectedU(nextRef->getStartingVertex()->getPosition(), dropAxis);
        double bv = shadowProjectedV(nextRef->getStartingVertex()->getPosition(), dropAxis);

        double eu = bu - au;
        double ev = bv - av;
        double lenSq = eu * eu + ev * ev;
        double t = 0.0;
        if ( lenSq > 0.0 ) {
            t = ((pu - au) * eu + (pv - av) * ev) / lenSq;
            if ( t < 0.0 ) {
                t = 0.0;
            }
            else if ( t > 1.0 ) {
                t = 1.0;
            }
        }
        double du = pu - (au + eu * t);
        double dv = pv - (av + ev * t);
        double clearance = sqrt(du * du + dv * dv);
        if ( clearance < minClearance ) {
            minClearance = clearance;
        }

        if ( (av > pv) != (bv > pv) ) {
            double crossingU = (bu - au) * (pv - av) / (bv - av) + au;
            if ( pu < crossingU ) {
                inside = !inside;
            }
        }
        outerSize++;
        heRef = nextRef;
    } while ( heRef != startRef && outerSize < 100000 );

    long ringSize = lRef->getHalfEdgesList().size();
    /// OWN: deleted in this function.
    String* position = point.toString();
    printf("[LARINGMV] f1=%d f2=%d ringV=%d ringSize=%ld outerSize=%d "
        "walkable=%s inside=%s clearance=%.6f p=%s site=%s\n",
        f1Ref->getId(), f2Ref->getId(), lRef->getBoundaryStartHalfEdge()->getStartingVertex()->getId(),
        ringSize, outerSize, booleanName(walkable), booleanName(inside),
        minClearance, position->c_str(), site.c_str());
    delete position;
}

double _PolyhedralBoundedSolidOperator::shadowProjectedU(const Vector3Dd& p,
                                                         int dropAxis)
{
    if ( dropAxis == 0 ) {
        return p.y();
    }
    return p.x();
}

double _PolyhedralBoundedSolidOperator::shadowProjectedV(const Vector3Dd& p,
                                                         int dropAxis)
{
    if ( dropAxis == 1 || dropAxis == 0 ) {
        return p.z();
    }
    return p.y();
}

/**
After `join` divides an inner ring of `oldfRef` with `lmef`, one of the two
coincident copies of the section polygon must stay in `oldfRef` as its hole
and the other must be the outer loop of `newfRef` (the disk). `lmef` puts
the h1 side in `newfRef` whatever its winding, so when the remainder left in
`oldfRef` is wound as a disk and `newfRef`'s outer loop is wound as a hole, the
two loops are exchanged. Returns the loop that is now the hole of `oldfRef`
(and must not be moved by laringmv), or null when the division does not
have that shape (Fable5.2Analysis.md defect B-01).
*/
_PolyhedralBoundedSolidLoop* _PolyhedralBoundedSolidOperator::holeLeftByDividedRing(
    _PolyhedralBoundedSolidFace* oldfRef,
    _PolyhedralBoundedSolidFace* newfRef,
    _PolyhedralBoundedSolidLoop* dividedInnerRingRef)
{
    if ( dividedInnerRingRef == NULL || newfRef == NULL ||
         dividedInnerRingRef->getParentFace() != oldfRef ||
         newfRef->getBoundariesList().size() < 1 ) {
        return NULL;
    }
    /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
    _PolyhedralBoundedSolidLoop* newOuterRef = newfRef->getBoundariesList().get(0);
    if ( Boolean::getBoolean(TRACE_PIPELINE_SUMMARY) ) {
        String dot = Double::toString(windingDot(dividedInnerRingRef, oldfRef));
        String dotVsOldf = Double::toString(windingDot(newOuterRef, oldfRef));
        printf("[RINGDIV] oldf=%d newf=%d remainder=%ld dot=%s newfLoops=%ld "
            "newOuter=%ld dotVsOldf=%s\n", oldfRef->getId(), newfRef->getId(),
            dividedInnerRingRef->getHalfEdgesList().size(), dot.c_str(),
            newfRef->getBoundariesList().size(), newOuterRef->getHalfEdgesList().size(),
            dotVsOldf.c_str());
    }
    if ( isWoundAsHole(dividedInnerRingRef, oldfRef) ) {
        return dividedInnerRingRef;
    }
    // Both copies are measured against oldf's normal: newf's own plane
    // follows whatever winding its outer loop got, so it cannot tell.
    if ( newfRef->getBoundariesList().size() != 1 ||
         !isWoundAsHole(newOuterRef, oldfRef) ||
         !isWoundAsDisk(dividedInnerRingRef, oldfRef) ) {
        return NULL;
    }
    /// BORROW: result of `_PolyhedralBoundedSolidFace::getParentSolid`; valid in this function;
    /// never deleted here.
    PolyhedralBoundedSolid* sRef = oldfRef->getParentSolid();
    // newf keeps one loop only while the exchange happens: first move the
    // disk in as outer loop, then send the hole piece to oldf.
    if ( !PolyhedralBoundedSolidEulerOperators::lringmv(sRef,
             dividedInnerRingRef, newfRef, TRUE) ) {
        return NULL;
    }
    if ( !PolyhedralBoundedSolidEulerOperators::lringmv(sRef, newOuterRef, oldfRef,
             FALSE) ) {
        return NULL;
    }
    return newOuterRef;
}

BOOLEAN _PolyhedralBoundedSolidOperator::isWoundAsDisk(
    _PolyhedralBoundedSolidLoop* loopRef, _PolyhedralBoundedSolidFace* faceRef)
{
    return windingDot(loopRef, faceRef) > VSDK::EPSILON * VSDK::EPSILON;
}

/**
True when `loopRef` is a loop of `faceRef` whose winding (Newell normal) is
opposite to the face normal, i.e. it is wound as a hole. A loop with no
measurable area answers false.
*/
BOOLEAN _PolyhedralBoundedSolidOperator::isWoundAsHole(
    _PolyhedralBoundedSolidLoop* loopRef, _PolyhedralBoundedSolidFace* faceRef)
{
    return windingDot(loopRef, faceRef) < -VSDK::EPSILON * VSDK::EPSILON;
}

/** Newell normal of `loopRef` dotted with `faceRef`'s normal (0 if unknown). */
double _PolyhedralBoundedSolidOperator::windingDot(
    _PolyhedralBoundedSolidLoop* loopRef, _PolyhedralBoundedSolidFace* faceRef)
{
    if ( loopRef == NULL || faceRef == NULL ) {
        return 0.0;
    }
    /// OWN: deleted in this function.
    InfinitePlane* plane = faceRef->getContainingPlane();
    if ( plane == NULL || loopRef->getHalfEdgesList().size() < 3 ) {
        delete plane;
        return 0.0;
    }
    double nx = 0.0;
    double ny = 0.0;
    double nz = 0.0;
    long i;
    long n = loopRef->getHalfEdgesList().size();
    for ( i = 0; i < n; i++ ) {
        Vector3Dd a = loopRef->getHalfEdgesList().get(i)->getStartingVertex()->getPosition();
        Vector3Dd b = loopRef->getHalfEdgesList().get((i + 1) % n)
            ->getStartingVertex()->getPosition();
        nx += (a.y() - b.y()) * (a.z() + b.z());
        ny += (a.z() - b.z()) * (a.x() + b.x());
        nz += (a.x() - b.x()) * (a.y() + b.y());
    }
    // C++ port note: Java computes the face plane again here; the first
    // one is kept, the result is the same
    Vector3Dd normal = plane->getNormal();
    delete plane;
    return nx * normal.x() + ny * normal.y() + nz * normal.z();
}

/**
Following section [MANT1988].14.7.2. and program [MANT1988].14.10.
*/
void _PolyhedralBoundedSolidOperator::join(_PolyhedralBoundedSolidHalfEdge* h1Ref,
                                           _PolyhedralBoundedSolidHalfEdge* h2Ref,
                                           BOOLEAN withDebug)
{
    PolyhedralBoundedSolidStatistics::recordJoinCall();
    /// BORROW: result of `_PolyhedralBoundedSolidLoop::getParentFace`; valid in this function;
    /// never deleted here.
    _PolyhedralBoundedSolidFace* oldfRef;
    /// ARENA: new face of the solid's `polygonsList`; deleted with the solid.
    _PolyhedralBoundedSolidFace* newfRef;
    /// BORROW: result of `_PolyhedralBoundedSolidFace::getParentSolid`; valid in this function;
    /// never deleted here.
    PolyhedralBoundedSolid* sRef;

    if ( withDebug ) {
        printf("       -> JOIN:\n");
        printf("          . H1: %s\n", h1Ref->toString().c_str());
        printf("          . H2: %s\n", h2Ref->toString().c_str());
    }

    oldfRef = h1Ref->getParentLoop()->getParentFace();
    newfRef = NULL;
    sRef = oldfRef->getParentSolid();
    /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::getParentLoop`; valid in this function;
    /// never deleted here.
    _PolyhedralBoundedSolidLoop* dividedInnerRingRef = NULL;
    if ( h1Ref->getParentLoop() == h2Ref->getParentLoop() ) {
        if ( oldfRef->getBoundariesList().size() > 1 &&
             oldfRef->getBoundariesList().get(0) != h1Ref->getParentLoop() ) {
            dividedInnerRingRef = h1Ref->getParentLoop();
        }
        if ( h1Ref->previous()->previous() != h2Ref ) {
            int fid1 = (idNamespaceRef != NULL)
                ? idNamespaceRef->nextFaceId(sRef)
                : sRef->getMaxFaceId() + 1;
            newfRef = PolyhedralBoundedSolidEulerOperators::lmef(sRef, h1Ref, h2Ref->next(), fid1);
        }
    }
    else {
        PolyhedralBoundedSolidEulerOperators::lmekr(sRef, h1Ref, h2Ref->next());
    }

    if ( h1Ref->next()->next() != h2Ref ) {
        int fid2 = (idNamespaceRef != NULL)
            ? idNamespaceRef->nextFaceId(sRef)
            : sRef->getMaxFaceId() + 1;
        // The second division used to leave every ring in the face it
        // splits. That stranded strut rings far from their junction
        // partners, which the connector then had to rescue (pending item
        // 3 of Fable5.2Analysis.md). Moving every ring regressed
        // MOON_BLOCK; moving only rings that clearly lie in the new half
        // (below) removed every rescue of the reference corpus and the
        // box fuzz.
        /// BORROW: result of `_PolyhedralBoundedSolidLoop::getParentFace`; valid in this function;
        /// never deleted here.
        _PolyhedralBoundedSolidFace* splitFace2Ref =
            h2Ref->getParentLoop()->getParentFace();
        /// ARENA: new face of the solid's `polygonsList`; deleted with the solid.
        _PolyhedralBoundedSolidFace* newFace2Ref =
            PolyhedralBoundedSolidEulerOperators::lmef(sRef, h2Ref, h1Ref->next(), fid2);
        if ( Boolean::getBoolean(TRACE_PIPELINE_SUMMARY) &&
             splitFace2Ref != NULL &&
             splitFace2Ref->getBoundariesList().size() >= 2 ) {
            long shadowI;
            for ( shadowI = 1;
                  shadowI < splitFace2Ref->getBoundariesList().size();
                  shadowI++ ) {
                traceRingMoveShadowDecision(splitFace2Ref, newFace2Ref,
                    splitFace2Ref->getBoundariesList().get(shadowI),
                    String("lmef2 KEEP wouldMove=") +
                    booleanName(ringBelongsToOtherHalf(splitFace2Ref, newFace2Ref,
                        splitFace2Ref->getBoundariesList().get(shadowI))));
            }
        }
        // Rings of the face divided by the second lmef that clearly lie
        // in the new half follow it ([MANT1988].13.5).
        if ( splitFace2Ref != NULL && newFace2Ref != NULL ) {
            long k;
            _RingSideTest sides(splitFace2Ref, newFace2Ref);
            for ( k = 1; k < splitFace2Ref->getBoundariesList().size(); k++ ) {
                /// BORROW: result of `CircularArrayList::get`; valid in this function; never
                /// deleted here.
                _PolyhedralBoundedSolidLoop* ringRef =
                    splitFace2Ref->getBoundariesList().get(k);
                if ( sides.side(ringRef) == 2 &&
                     PolyhedralBoundedSolidEulerOperators::lringmv(sRef,
                         ringRef, newFace2Ref, FALSE) ) {
                    k--;
                }
            }
        }
        if ( newfRef != NULL && oldfRef->getBoundariesList().size() >= 2 ) {
            // Rings are redistributed on both solids and for every
            // operation. Connect used to skip this on solid A unless
            // the operation was an intersection; the rings that then
            // stayed in the wrong half were what the ring rescue of
            // connect moved back later, and a hole already cut by
            // another curve was never moved back (plan-stage11 Phase
            // F).
            laringmv(oldfRef, newfRef,
                holeLeftByDividedRing(oldfRef, newfRef, dividedInnerRingRef));
        }
    }
}

String _PolyhedralBoundedSolidOperator::positionText(
    const Vector3Dd& point)
{
    /// OWN: deleted in this function.
    String* text = point.toString();
    String result(*text);

    delete text;
    return result;
}

// Integral constants bound to references (i.e. by `?:`) need a
// definition out of the class in C++98
