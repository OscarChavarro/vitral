//= References:                                                             =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =

#include <math.h>

#include "java/lang/String.h"
#include "vsdk/toolkit/common/Cpp98Support.h"
#include "java/util/ArrayList.h"
#include "java/util/Comparator.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/SolidOperationFailedException.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/_SetOperationContext.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/classification/_SetOperationCurveRay.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/topology/_PolyhedralBoundedSolidSetNullEdgesConnector.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidEulerOperators.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.h"

typedef _PolyhedralBoundedSolidSetNullEdgesConnector Connector;

/** The rays grouped by segment. */
class CurveSegmentOrder : public Comparator<_SetOperationCurveRay*> {
public:
    virtual int compare(_SetOperationCurveRay* const& r,
        _SetOperationCurveRay* const& s) const
    {
        return Connector::compareSegments(r, s);
    }
};

int Connector::lastLooseEndCount = 0;

_PolyhedralBoundedSolidSetNullEdgesConnector::
    _PolyhedralBoundedSolidSetNullEdgesConnector()
{
}

int Connector::getLastLooseEndCount()
{
    return lastLooseEndCount;
}

void Connector::connect(_SetOperationContext& ctx)
{
    ArrayList<_SetOperationCurveRay*> rays(ctx.rays);
    ArrayList<_SetOperationCurveRay*> loose;
    ArrayList<_SetOperationCurveRay*> joined;
    int i;

    rays.sort(CurveSegmentOrder());
    ctx.sonfa.clear();
    ctx.sonfb.clear();

    i = 0;
    while ( i < rays.size() ) {
        if ( i + 1 < rays.size() &&
             areEndsOfASegment(rays.get(i), rays.get(i + 1)) ) {
            joined.add(rays.get(i));
            joined.add(rays.get(i + 1));
            i += 2;
        }
        else {
            loose.add(rays.get(i));
            i++;
        }
    }
    lastLooseEndCount = (int)loose.size();
    if ( !loose.isEmpty() ) {
        // [MANT1988] Program 15.14: connect ends with every null edge
        // joined. A loose end means that a crossing was missed, and the
        // null faces would describe only part of the result.
        String message =
            String("Boolean operation could not close the "
                "intersection curve: ") +
            Cpp98Support::toString((int)loose.size()) + " of " +
            Cpp98Support::toString((int)rays.size()) +
            " ends are loose, the first one at " +
            positionText(loose.get(0)->position);
        throw SolidOperationFailedException(message);
    }
    for ( i = 0; i < joined.size(); i += 2 ) {
        joinOn(_SetOperationCurveRay::A, joined.get(i), joined.get(i + 1));
        joinOn(_SetOperationCurveRay::B, joined.get(i), joined.get(i + 1));
    }
    for ( i = 0; i < ctx.sonea.size(); i++ ) {
        cut(ctx.sonea.get(i), ctx.sonfa);
        cut(ctx.soneb.get(i), ctx.sonfb);
        if ( ctx.sonfa.size() != ctx.sonfb.size() ) {
            String message =
                String("Boolean operation: the intersection curve "
                    "closes on one solid only, at ") +
                positionText(ctx.rays.get(2 * i)->position);
            throw SolidOperationFailedException(message);
        }
<<<<<<< Updated upstream
=======
        out += (str((int)i) + ":A=").c_str();
        out += summarizeHalfEdge(endsA.get(i));
        out += ",B=";
        out += summarizeHalfEdge(endsB.get(i));
    }
    out += "]";
    return out;
}

//= Coincidence helpers =============================================

BOOLEAN Connector::isSamePoint(_PolyhedralBoundedSolidHalfEdge* first,
    _PolyhedralBoundedSolidHalfEdge* second)
{
    if ( first == 0 || second == 0 ||
         first->startingVertex == 0 || second->startingVertex == 0 ) {
        return FALSE;
    }
    return PolyhedralBoundedSolidNumericPolicy::pointsCoincident(
        first->startingVertex->position,
        second->startingVertex->position,
        numericContext);
}

BOOLEAN Connector::canCutCoincidentHalfEdge(_PolyhedralBoundedSolidHalfEdge* he)
{
    _PolyhedralBoundedSolidEdge* edge;
    _PolyhedralBoundedSolidLoop* loop;

    if ( he == 0 ) {
        return FALSE;
    }
    edge = he->parentEdge;
    loop = he->parentLoop;
    if ( edge == 0 || loop == 0 ) {
        return FALSE;
    }
    if ( edge->rightHalf == 0 || edge->leftHalf == 0 ) {
        return FALSE;
    }
    if ( edge->rightHalf->parentLoop != edge->leftHalf->parentLoop ) {
        return TRUE;
    }
    return loop->halfEdgesList.size() > 2;
}

BOOLEAN Connector::hasReusableCoincidentCutFace(_PolyhedralBoundedSolidHalfEdge* he)
{
    _PolyhedralBoundedSolidFace* face;

    if ( he == 0 || he->parentLoop == 0 ) {
        return FALSE;
>>>>>>> Stashed changes
    }
}

//= Segments of the curve ==================================================

int Connector::compareSegments(_SetOperationCurveRay* r,
    _SetOperationCurveRay* s)
{
    if ( r->segmentKind != s->segmentKind ) {
        return r->segmentKind < s->segmentKind ? -1 : 1;
    }
    if ( r->segmentId1 != s->segmentId1 ) {
        return r->segmentId1 < s->segmentId1 ? -1 : 1;
    }
    if ( r->segmentId2 != s->segmentId2 ) {
        return r->segmentId2 < s->segmentId2 ? -1 : 1;
    }
    // Same line: along the greater component of its direction
    int axis = greatestComponent(r->direction);
    double order = component(r->position, axis) -
        component(s->position, axis);
    if ( r->position == s->position ) {
        // Two rays of one point: first the one that comes from behind
        order = component(r->direction, axis) -
            component(s->direction, axis);
    }
    return order < 0.0 ? -1 : (order > 0.0 ? 1 : 0);
}

int Connector::greatestComponent(const Vector3Dd& v)
{
    double x = fabs(v.x());
    double y = fabs(v.y());
    double z = fabs(v.z());

    if ( x >= y && x >= z ) {
        return 0;
    }
<<<<<<< Updated upstream
    return y >= z ? 1 : 2;
}

double Connector::component(const Vector3Dd& v, int axis)
=======

    pairCount = Math::min(targetEnds.size(), referenceEnds.size());
    for ( i = 0; i < pairCount; i++ ) {
        _PolyhedralBoundedSolidHalfEdge* looseTargetFirst;
        _PolyhedralBoundedSolidHalfEdge* looseReferenceFirst;

        looseTargetFirst = targetEnds.get(i);
        looseReferenceFirst = referenceEnds.get(i);
        if ( !isLiveHalfEdge(looseTargetFirst) ||
             !isLiveHalfEdge(looseReferenceFirst) ||
             !isOppositeHalfEdgeSide(currentTargetFirst, looseTargetFirst) ||
             !neighbor(currentReferenceFirst, looseReferenceFirst) ) {
            continue;
        }

        for ( j = 0; j < pairCount; j++ ) {
            _PolyhedralBoundedSolidHalfEdge* looseTargetSecond;
            _PolyhedralBoundedSolidHalfEdge* looseReferenceSecond;
            _PolyhedralBoundedSolidFace* looseFace;

            if ( i == j ) {
                continue;
            }

            looseTargetSecond = targetEnds.get(j);
            looseReferenceSecond = referenceEnds.get(j);
            if ( !isLiveHalfEdge(looseTargetSecond) ||
                 !isLiveHalfEdge(looseReferenceSecond) ||
                 !isOppositeHalfEdgeSide(currentTargetSecond, looseTargetSecond) ||
                 !neighbor(currentReferenceSecond, looseReferenceSecond) ) {
                continue;
            }

            looseFace = looseTargetFirst->parentLoop->parentFace;
            if ( looseFace != looseTargetSecond->parentLoop->parentFace ||
                 looseFace == currentTargetFirst->parentLoop->parentFace ) {
                continue;
            }

            if ( candidateFace == 0 ) {
                candidateFace = looseFace;
            }
            else if ( candidateFace != looseFace ) {
                return 0;
            }
        }
    }
    return candidateFace;
}

BOOLEAN Connector::isStrictRebindTargetFace(_PolyhedralBoundedSolidFace* targetFace,
    _PolyhedralBoundedSolidHalfEdge* currentTarget)
{
    if ( targetFace == 0 ||
         !isLiveHalfEdge(currentTarget) ||
         currentTarget->startingVertex == 0 ) {
        return FALSE;
    }
    InfinitePlane* plane = targetFace->getContainingPlane();
    if ( plane == 0 ) {
        return FALSE;
    }

    PolyhedralBoundedSolidNumericPolicy::ToleranceContext faceContext =
        PolyhedralBoundedSolidNumericPolicy::forFace(targetFace);
    Vector3Dd point = currentTarget->startingVertex->position;
    double distance = fabs(plane->pointDistance(point));
    delete plane;
    if ( distance > faceContext.bigEpsilon() ) {
        return FALSE;
    }

    return _PolyhedralBoundedSolidSetGeometricPredicateProcessor
        ::pointInFace(targetFace, point) == Geometry::INSIDE;
}

void Connector::rebindClassicCurrentNullEdgeIfNeeded(
    _PolyhedralBoundedSolidHalfEdge* currentTargetFirst,
    _PolyhedralBoundedSolidHalfEdge* currentTargetSecond,
    _PolyhedralBoundedSolidHalfEdge* currentReferenceFirst,
    _PolyhedralBoundedSolidHalfEdge* currentReferenceSecond,
    const HalfEdgeList& targetEnds,
    const HalfEdgeList& referenceEnds,
    const char* label)
{
    _PolyhedralBoundedSolidFace* targetFace;
    _PolyhedralBoundedSolidFace* sourceFace;
    _PolyhedralBoundedSolidLoop* sourceLoop;
    PolyhedralBoundedSolid* solid;

    if ( operation != SUBTRACT ||
         !isLiveHalfEdge(currentTargetFirst) ||
         !isLiveHalfEdge(currentTargetSecond) ||
         currentTargetFirst->parentLoop != currentTargetSecond->parentLoop ) {
        return;
    }

    sourceLoop = currentTargetFirst->parentLoop;
    sourceFace = sourceLoop->parentFace;
    if ( sourceLoop->halfEdgesList.size() != 2 ) {
        return;
    }

    targetFace = findUniqueClassicRebindTargetFace(
        currentTargetFirst, currentTargetSecond,
        currentReferenceFirst, currentReferenceSecond,
        targetEnds, referenceEnds);
    if ( targetFace == 0 ||
         targetFace == sourceFace ||
         !isStrictRebindTargetFace(targetFace, currentTargetFirst) ) {
        return;
    }

    solid = currentTargetFirst->parentLoop->parentFace->parentSolid;
    if ( !PolyhedralBoundedSolidEulerOperators::lringmv(
             solid, sourceLoop, targetFace, FALSE) ) {
        tracePipelineSummary(String(("connect rebind" + String(label) +
            " failed sourceFace=" + str(sourceFace->id) + " targetFace=" +
            str(targetFace->id) + " edge=").c_str()) +
            summarizeHalfEdge(currentTargetFirst));
        return;
    }
    tracePipelineSummary(String(("connect rebind" + String(label) +
        " sourceFace=" + str(sourceFace->id) + " targetFace=" +
        str(targetFace->id) + " edge=").c_str()) +
        summarizeHalfEdge(currentTargetFirst));
}

void Connector::rebindClassicCurrentNullEdgesIfNeeded(
    _PolyhedralBoundedSolidHalfEdge* currentARight,
    _PolyhedralBoundedSolidHalfEdge* currentALeft,
    _PolyhedralBoundedSolidHalfEdge* currentBLeft,
    _PolyhedralBoundedSolidHalfEdge* currentBRight)
{
    rebindClassicCurrentNullEdgeIfNeeded(
        currentARight, currentALeft,
        currentBLeft, currentBRight,
        endsa, endsb, "A");
    rebindClassicCurrentNullEdgeIfNeeded(
        currentBLeft, currentBRight,
        currentARight, currentALeft,
        endsb, endsa, "B");
}

//= Entry point =====================================================

Connector::ConnectResult Connector::connect(int op, int flags,
    NullEdgeList& inSonea, NullEdgeList& inSoneb)
{
    operation = op;
    debugFlags = flags;
    sonea = &inSonea;
    soneb = &inSoneb;
    LAST = Diagnostics();
    LAST.pairCount = (int)Math::min(sonea->size(), soneb->size());
    nextSyntheticPairIndex = LAST.pairCount;
    // [MANT1988] section 15.7 Program 15.14: single Connect implementation.
    // The "flexibleEndpointChains" alternative path was removed in section
    // 6.1 of plan-csg-boolean-fix-stage2 because it duplicated setOpConnect
    // with extra heuristics that the book does not require.
    setOpConnect();
    return ConnectResult(sonfa, sonfb, sonfaPairIndexByFaceId,
        sonfbPairIndexByFaceId, hasPairIndexMaps);
}

//= Null edges ordering =============================================

void Connector::sortNullEdges()
{
    curveOrientationApplied = FALSE;
    curveNeighborPositions.clear();

    // Always group null-edges by topological ring before any further
    // processing. Without this, the connect loop pairs null-edges from
    // different intersection curves (e.g., the outer and inner boundary
    // circles of a spherical shell), producing non-coplanar faces.
    // Ring grouping is safe for the single-ring case (it is a no-op).
    groupNullEdgesByRing();

    if ( isKeepInsertionOrderEnabled() ) {
        tracePipelineSummary("connect sort skipped; using insertion order");
        return;
    }

    // Geometric sort within each ring, enabled only when keepInsertionOrder
    // is explicitly disabled via the system property.
    sonea->sort(_NaturalOrderComparator<_PolyhedralBoundedSolidSetOperatorNullEdge>());
    soneb->sort(_NaturalOrderComparator<_PolyhedralBoundedSolidSetOperatorNullEdge>());
}

void Connector::dbgDumpNullEdges(const char* label, const NullEdgeList& sone)
{
    long k;
    for ( k = 0; k < sone.size(); k++ ) {
        const _PolyhedralBoundedSolidSetOperatorNullEdge& ne = sone.get(k);
        _PolyhedralBoundedSolidHalfEdge* rh = ne.e->rightHalf;
        _PolyhedralBoundedSolidHalfEdge* lh = ne.e->leftHalf;
        printf("[DBG-ne] %s[%d] R{v=%d f=%d p=(%.4f,%.4f,%.4f)} "
            "L{v=%d f=%d p=(%.4f,%.4f,%.4f)}\n",
            label, (int)k,
            rh->startingVertex->id, rh->parentLoop->parentFace->id,
            rh->startingVertex->position.x(),
            rh->startingVertex->position.y(),
            rh->startingVertex->position.z(),
            lh->startingVertex->id, lh->parentLoop->parentFace->id,
            lh->startingVertex->position.x(),
            lh->startingVertex->position.y(),
            lh->startingVertex->position.z());
    }
}

/**
Reorders sonea/soneb in lockstep by the given permutation
(`position -> originalIndex`).
@param order permutation covering every index exactly once
*/
void Connector::applyOrderPermutation(const ArrayList<int>& order)
{
    NullEdgeList orderedA;
    NullEdgeList orderedB;
    long i;

    for ( i = 0; i < order.size(); i++ ) {
        orderedA.add((*sonea).get(order.get(i)));
        orderedB.add((*soneb).get(order.get(i)));
    }
    *sonea = orderedA;
    *soneb = orderedB;
}

int Connector::curveComponentFind(ArrayList<int>& parent, int x)
{
    while ( parent.get(x) != x ) {
        parent.get(x) = parent.get(parent.get(x));
        x = parent.get(x);
    }
    return x;
}


static void nullEdgeFaceIds(const _PolyhedralBoundedSolidSetOperatorNullEdge& ne,
    long long ids[2])
>>>>>>> Stashed changes
{
    return axis == 0 ? v.x() : (axis == 1 ? v.y() : v.z());
}

BOOLEAN Connector::areEndsOfASegment(_SetOperationCurveRay* r,
    _SetOperationCurveRay* s)
{
    return r->segmentKind == s->segmentKind &&
        r->segmentId1 == s->segmentId1 && r->segmentId2 == s->segmentId2 &&
        r->direction.dotProduct(s->direction) < 0.0 &&
        s->position.subtract(r->position).dotProduct(r->direction) > 0.0;
}

//= Null edges =============================================================

void Connector::joinOn(int solid, _SetOperationCurveRay* r,
    _SetOperationCurveRay* s)
{
    _PolyhedralBoundedSolidHalfEdge* first = r->end[solid];
    _PolyhedralBoundedSolidHalfEdge* second = s->end[solid];

    if ( first->parentLoop->parentFace != second->parentLoop->parentFace ) {
        String message =
            String("Boolean operation: the ends ") +
            positionText(r->position) + " and " + positionText(s->position) +
            " of a segment of the intersection curve are in different "
            "faces of solid " +
            (solid == _SetOperationCurveRay::A ? "A" : "B");
        throw SolidOperationFailedException(message);
    }
<<<<<<< Updated upstream
    join(first, second, FALSE);
=======

    int n = (int)Math::min(sonea->size(), soneb->size());
    if ( n != (int)sonea->size() || n != (int)soneb->size() || n < 2 ) {
        return;
    }

    // When every null-edge pair lies on a cleanly closed intersection
    // curve, reorder pairs along each curve AND orient every strut
    // consistently with the traversal. On any anomaly fall through to the
    // legacy ordering below.
    if ( curveReport.isCleanlyClosed() ) {
        ArrayList<int> curveOrder;
        ArrayList<ArrayList<int> > neighbors;
        if ( _PolyhedralBoundedSolidSetIntersectionCurveBuilder
                 ::orderAndOrientAlongCurves(curveReport.cycles, n,
                     *sonea, *soneb, curveOrder, neighbors) ) {
            applyOrderPermutation(curveOrder);
            curveOrientationApplied = TRUE;
            curveNeighborPositions = neighbors;
            tracePipelineSummary(("connect curve-order applied: cycles=" +
                str((int)curveReport.cycles.size())).c_str());
            return;
        }
    }

    // When all null-edge rings are singletons (every pair is a zero-length
    // strut), there is no ring structure to separate, and a spatial
    // signature sort only scrambles the classifier's already-valid emission
    // order. Preserve insertion order in that case.
    ArrayList<long long> faceIdsA(Collections<long long>::nCopies(n * 2, 0));
    ArrayList<long long> faceIdsB(Collections<long long>::nCopies(n * 2, 0));
    int k;
    for ( k = 0; k < n; k++ ) {
        nullEdgeFaceIds((*sonea).get(k), &faceIdsA.get(2*k));
        nullEdgeFaceIds((*soneb).get(k), &faceIdsB.get(2*k));
    }

    ArrayList<int> parent(Collections<int>::nCopies(n, 0));
    for ( k = 0; k < n; k++ ) {
        parent.get(k) = k;
    }
    int i;
    int j;
    for ( i = 0; i < n; i++ ) {
        for ( j = i + 1; j < n; j++ ) {
            if ( nullEdgesShareFace(&faceIdsA.get(2*i), &faceIdsA.get(2*j)) ||
                 nullEdgesShareFace(&faceIdsB.get(2*i), &faceIdsB.get(2*j)) ) {
                parent.get(curveComponentFind(parent, i)) =
                    curveComponentFind(parent, j);
            }
        }
    }

    // Count distinct curve components.
    TreeSet<int> roots;
    for ( k = 0; k < n; k++ ) {
        roots.add(curveComponentFind(parent, k));
    }
    int componentCount = (int)roots.size();

    // Decide whether to reorder: only when at least one shared vertex id
    // exists, which signals a multi-curve intersection where distinct
    // curves must be kept contiguous. Vertex ids (not positions) are used
    // because after weldCoincidentVertices the coincident pairs are already
    // merged.
    TreeSet<int> vidsA;
    BOOLEAN hasSharedA = FALSE;
    int ki;
    for ( ki = 0; ki < n && !hasSharedA; ki++ ) {
        int v1 = (*sonea).get(ki).e->rightHalf->startingVertex->id;
        int v2 = (*sonea).get(ki).e->leftHalf->startingVertex->id;
        if ( !vidsA.add(v1) || (v1 != v2 && !vidsA.add(v2)) ) {
            hasSharedA = TRUE;
        }
    }
    BOOLEAN hasSharedB = FALSE;
    if ( !hasSharedA ) {
        TreeSet<int> vidsB;
        for ( ki = 0; ki < n && !hasSharedB; ki++ ) {
            int v1 = (*soneb).get(ki).e->rightHalf->startingVertex->id;
            int v2 = (*soneb).get(ki).e->leftHalf->startingVertex->id;
            if ( !vidsB.add(v1) || (v1 != v2 && !vidsB.add(v2)) ) {
                hasSharedB = TRUE;
            }
        }
    }
    if ( !hasSharedA && !hasSharedB ) {
        tracePipelineSummary("connect ring-group: all singletons; "
            "preserving insertion order");
        return;
    }

    // Multiple pairs share face-adjacency: reconstruct curve order, with
    // components in order of first appearance (as Java `LinkedHashMap`).
    ArrayList<int> componentRoots;
    ArrayList<ArrayList<int> > components;
    for ( k = 0; k < n; k++ ) {
        int root = curveComponentFind(parent, k);
        long c;
        for ( c = 0; c < componentRoots.size(); c++ ) {
            if ( componentRoots.get(c) == root ) {
                break;
            }
        }
        if ( c == componentRoots.size() ) {
            componentRoots.add(root);
            components.add(ArrayList<int>());
        }
        components.get(c).add(k);
    }

    NullEdgeList orderedA;
    NullEdgeList orderedB;
    for ( long c = 0; c < components.size(); c++ ) {
        for ( long m = 0; m < components.get(c).size(); m++ ) {
            int idx = components.get(c).get(m);
            orderedA.add((*sonea).get(idx));
            orderedB.add((*soneb).get(idx));
        }
    }
    *sonea = orderedA;
    *soneb = orderedB;

    tracePipelineSummary(("connect curve-components: count=" +
        str(componentCount)).c_str());
}

/**
Implements sgetnextnulledge per [MANT1988] section 15.7, Program 15.14:
advances the internal cursor over `sonea`/`soneb` and fills `out` with the
next (nea, neb) pair.
*/
BOOLEAN Connector::sgetnextnulledge(NullEdgePair& out)
{
    if ( nextNullEdgeIndex >= (int)sonea->size() ||
         nextNullEdgeIndex >= (int)soneb->size() ) {
        return FALSE;
    }
    out.nea = &(*sonea).get(nextNullEdgeIndex);
    out.neb = &(*soneb).get(nextNullEdgeIndex);
    out.pairIndex = nextNullEdgeIndex;
    nextNullEdgeIndex++;
    return TRUE;
}

/**
Implements scanjoin per [MANT1988] section 15.7, Program 15.13: finds the
loose pair `i` such that `hea` is a neighbor of `endsa[i]` AND `heb` is a
neighbor of `endsb[i]`, removes and returns it. Otherwise `hea` and `heb`
are appended to the loose lists and false (Java null) is returned.
*/
BOOLEAN Connector::scanjoin(_PolyhedralBoundedSolidHalfEdge* hea,
    _PolyhedralBoundedSolidHalfEdge* heb,
    _PolyhedralBoundedSolidHalfEdge** outA,
    _PolyhedralBoundedSolidHalfEdge** outB)
{
    long i;
    BOOLEAN condition1;
    BOOLEAN condition2;

    for ( i = 0; i < endsa.size(); i++ ) {
        // A face that is not convex can be crossed several times by
        // the same face of the other solid: the crossings lie on one
        // line and all of them pass the face and role test of
        // `neighbor`. Only the loose end left by a neighbour along the
        // intersection curve is the other end of this chord; joining
        // any other one draws a chord through the notch of the face
        // (plan-stage11 Phase F). Program 15.13 of [MANT1988] gets the
        // same effect from the order of its sorted null edges.
        if ( !isCurveNeighborOfCurrentPair((int)i) ) {
            continue;
        }
        condition1 = neighbor(hea, endsa.get(i));
        condition2 = neighbor(heb, endsb.get(i));

        if ( (debugFlags & DEBUG_05_CONNECT) != 0x00 ) {
            printf("    . Testing for neighborhood A[%d/%d] vs. A[%d/%d]: %s "
                "ParentFaces: %d / %d\n",
                hea->startingVertex->id, hea->next()->startingVertex->id,
                endsa.get(i)->startingVertex->id,
                endsa.get(i)->next()->startingVertex->id,
                condition1 ? "true" : "false",
                hea->parentLoop->parentFace->id,
                endsa.get(i)->parentLoop->parentFace->id);
            printf("    . Testing for neighborhood B[%d/%d] vs. B[%d/%d]: %s "
                "ParentFaces: %d / %d\n",
                heb->startingVertex->id, heb->next()->startingVertex->id,
                endsb.get(i)->startingVertex->id,
                endsb.get(i)->next()->startingVertex->id,
                condition2 ? "true" : "false",
                heb->parentLoop->parentFace->id,
                endsb.get(i)->parentLoop->parentFace->id);
        }

        if ( condition1 && condition2 ) {
            *outA = endsa.get(i);
            *outB = endsb.get(i);
            endsa.remove((long)i);
            endsb.remove((long)i);
            if ( i < endsPairIndex.size() ) {
                endsPairIndex.remove((long)i);
            }
            return TRUE;
        }
    }

    endsa.add(hea);
    endsb.add(heb);
    endsPairIndex.add(currentConnectPairIndex);
    return FALSE;
>>>>>>> Stashed changes
}

/**
Program [MANT1988].14.11: removes a null edge joined at both ends. The last
one of a closed curve leaves the null face between its two copies.
*/
<<<<<<< Updated upstream
void Connector::cut(_PolyhedralBoundedSolidEdge* e,
    ArrayList<_PolyhedralBoundedSolidFace*>& nullFaces)
=======
BOOLEAN Connector::isCurveNeighborOfCurrentPair(int i)
{
    if ( !curveOrientationApplied || curveNeighborPositions.isEmpty() ||
         currentConnectPairIndex < 0 ||
         currentConnectPairIndex >= (int)curveNeighborPositions.size() ||
         curveNeighborPositions.get(currentConnectPairIndex).isEmpty() ||
         i >= (int)endsPairIndex.size() ) {
        return TRUE;
    }
    int pusherPosition = endsPairIndex.get(i);

    return pusherPosition ==
            curveNeighborPositions.get(currentConnectPairIndex).get(0) ||
        pusherPosition ==
            curveNeighborPositions.get(currentConnectPairIndex).get(1);
}

BOOLEAN Connector::isLooseA(_PolyhedralBoundedSolidHalfEdge* he)
{
    return endsa.contains(he);
}

BOOLEAN Connector::isLooseB(_PolyhedralBoundedSolidHalfEdge* he)
{
    return endsb.contains(he);
}

//= Cuts ============================================================

_PolyhedralBoundedSolidFace* Connector::cutA(_PolyhedralBoundedSolidHalfEdge* he)
{
    PolyhedralBoundedSolid* s;
    _PolyhedralBoundedSolidFace* addedFace = 0;
    BOOLEAN withDebug = ((debugFlags & DEBUG_99_SHOWOPERATIONS) != 0x0) &&
                     ((debugFlags & DEBUG_05_CONNECT) != 0x00);

    if ( withDebug ) {
        printf("       -> CUTA:\n");
        printf("          . He: %s\n", he->toString().c_str());
    }

    s = he->parentLoop->parentFace->parentSolid;
    if ( he->parentEdge->rightHalf->parentLoop ==
         he->parentEdge->leftHalf->parentLoop ) {
        addedFace = he->parentLoop->parentFace;
        PolyhedralBoundedSolidEulerOperators::lkemr(s,
            he->parentEdge->rightHalf, he->parentEdge->leftHalf);
        if ( addedFace->boundariesList.size() >= 2 ) {
            sonfa.add(addedFace);
            if ( hasPairIndexMaps ) {
                sonfaPairIndexByFaceId.put(addedFace->id, currentConnectPairIndex);
            }
        }
        else {
            addedFace = 0;
        }
    }
    else {
        PolyhedralBoundedSolidEulerOperators::lkef(s,
            he->parentEdge->rightHalf, he->parentEdge->leftHalf);
    }
    return addedFace;
}

_PolyhedralBoundedSolidFace* Connector::cutB(_PolyhedralBoundedSolidHalfEdge* he)
>>>>>>> Stashed changes
{
    _PolyhedralBoundedSolidFace* face = e->rightHalf->parentLoop->parentFace;
    PolyhedralBoundedSolid* solid = face->parentSolid;

    if ( e->rightHalf->parentLoop == e->leftHalf->parentLoop ) {
        nullFaces.add(face);
        PolyhedralBoundedSolidEulerOperators::lkemr(solid, e->rightHalf,
            e->leftHalf);
    }
    else {
        PolyhedralBoundedSolidEulerOperators::lkef(solid, e->rightHalf,
            e->leftHalf);
    }
}
<<<<<<< Updated upstream
=======

void Connector::removeLastCutFaceIfSame(FaceList& faces,
    _PolyhedralBoundedSolidFace* face)
{
    if ( face == 0 || faces.isEmpty() ) {
        return;
    }
    if ( faces.get(faces.size() - 1) == face ) {
        faces.remove(faces.size() - 1);
    }
}

//= Connect loop ====================================================

/**
Neighbor null edges connector for the set operations algorithm
(big phase 3). Following section [MANT1988].15.7. and program
[MANT1988].15.14.
*/
void Connector::setOpConnect()
{
    if ( (debugFlags & DEBUG_01_STRUCTURE) != 0x00 ) {
        printf("- 3. ------------------------------------------------------------------------------------------------------------------------------------------------------\n");
    }

    sortNullEdges();

    int i;

    if ( (debugFlags & DEBUG_05_CONNECT) != 0x00 ) {
        printf("SORTED SET OF %d NULL EDGES PAIRS TO BE CONNECTED\n",
            (int)sonea->size());
    }
    tracePipelineSummary(("connect start pairsA=" + str((int)sonea->size()) +
        " pairsB=" + str((int)soneb->size())).c_str());
    if ( isPipelineSummaryTraceEnabled() ) {
        int sameLoopA = 0;
        int diffLoopA = 0;
        long k;
        for ( k = 0; k < sonea->size(); k++ ) {
            _PolyhedralBoundedSolidEdge* e = (*sonea).get(k).e;
            if ( e->rightHalf != 0 && e->leftHalf != 0 &&
                 e->rightHalf->parentLoop == e->leftHalf->parentLoop ) {
                sameLoopA++;
            }
            else {
                diffLoopA++;
            }
        }
        int sameLoopB = 0;
        int diffLoopB = 0;
        for ( k = 0; k < soneb->size(); k++ ) {
            _PolyhedralBoundedSolidEdge* e = (*soneb).get(k).e;
            if ( e->rightHalf != 0 && e->leftHalf != 0 &&
                 e->rightHalf->parentLoop == e->leftHalf->parentLoop ) {
                sameLoopB++;
            }
            else {
                diffLoopB++;
            }
        }
        tracePipelineSummary(("connect null-edge-loops A:sameLoop=" +
            str(sameLoopA) + " diffLoop=" + str(diffLoopA) +
            " B:sameLoop=" + str(sameLoopB) +
            " diffLoop=" + str(diffLoopB)).c_str());
    }

    _PolyhedralBoundedSolidEdge* nextedgea;
    _PolyhedralBoundedSolidEdge* nextedgeb;
    _PolyhedralBoundedSolidHalfEdge* h1a = 0;
    _PolyhedralBoundedSolidHalfEdge* h2a = 0;
    _PolyhedralBoundedSolidHalfEdge* h1b = 0;
    _PolyhedralBoundedSolidHalfEdge* h2b = 0;
    _PolyhedralBoundedSolidHalfEdge* r0;
    _PolyhedralBoundedSolidHalfEdge* r1;
    BOOLEAN withDebug = ((debugFlags & DEBUG_99_SHOWOPERATIONS) != 0x0) &&
                     ((debugFlags & DEBUG_05_CONNECT) != 0x00);

    endsa.clear();
    endsb.clear();
    endsPairIndex.clear();

    sonfa.clear();
    sonfb.clear();
    sonfaPairIndexByFaceId.clear();
    sonfbPairIndexByFaceId.clear();
    hasPairIndexMaps = TRUE;
    setCurrentConnectContext(-1);
    long j;

    if ( sonea->size() != soneb->size() ) {
        PolyhedralBoundedSolidStatistics::recordOperationFailureCase();
        printf("**** Not paired null edges!\n");
    }

    // [MANT1988] Program 15.14:
    //   while (sgetnextnulledge(&nea, &neb)) { ... }
    // The cursor is set to 0 here so each call to setOpConnect()
    // restarts iteration from the first pair of the sorted set.
    nextNullEdgeIndex = 0;
    NullEdgePair pair;
    while ( sgetnextnulledge(pair) ) {
        _PolyhedralBoundedSolidSetOperatorNullEdge* nea = pair.nea;
        _PolyhedralBoundedSolidSetOperatorNullEdge* neb = pair.neb;
        i = pair.pairIndex;
        _PolyhedralBoundedSolidHalfEdge* ha;
        _PolyhedralBoundedSolidHalfEdge* ham;
        _PolyhedralBoundedSolidHalfEdge* hb;
        _PolyhedralBoundedSolidHalfEdge* hbm;
        _PolyhedralBoundedSolidHalfEdge* tmp;

        ha = nea->e->rightHalf;
        ham = nea->e->leftHalf;
        hb = neb->e->rightHalf;
        hbm = neb->e->leftHalf;
        if ( isPipelineSummaryTraceEnabled() ) {
            tracePipelineSummary(String(("connect pair[" + str(i) +
                "] A{").c_str()) + summarizeNullEdge(*nea) + "} B{" +
                summarizeNullEdge(*neb) + "}");
        }

        if ( (debugFlags & DEBUG_05_CONNECT) != 0x00 ) {
            printf("  - %d = %d+%d loose ends before processing pair [%d]:\n",
                (int)(endsa.size() + endsb.size()), (int)endsa.size(),
                (int)endsb.size(), i);

            for ( j = 0; j < endsa.size(); j++ ) {
                _PolyhedralBoundedSolidHalfEdge* hat = endsa.get(j);
                _PolyhedralBoundedSolidHalfEdge* hbt = endsb.get(j);
                printf("    . [%d]: He(A): %d/%d | He(B): %d/%d\n", (int)j,
                    hat->startingVertex->id, hat->next()->startingVertex->id,
                    hbt->startingVertex->id, hbt->next()->startingVertex->id);
            }

            if ( ha->startingVertex->id > ham->startingVertex->id ) {
                printf("********* FORCING ORDER!\n");
            }

            printf("  - Processing pair [%d]: He(A1): %d/%d He(A2): %d/%d "
                "He(B1): %d/%d He(B2): %d/%d\n", i,
                ha->startingVertex->id, ha->next()->startingVertex->id,
                ham->startingVertex->id, ham->next()->startingVertex->id,
                hb->startingVertex->id, hb->next()->startingVertex->id,
                hbm->startingVertex->id, hbm->next()->startingVertex->id);
        }

        nextedgea = nea->e;
        nextedgeb = neb->e;
        h1a = 0;
        h2a = 0;
        h1b = 0;
        h2b = 0;
        // Legacy strut orientation: vertex-id order encodes classifier
        // emission order. When sortNullEdges already oriented the struts
        // along the intersection curves, that orientation must be respected.
        if ( !curveOrientationApplied ) {
            if ( ha->startingVertex->id > ham->startingVertex->id ) {
                tmp = nextedgea->rightHalf;
                nextedgea->rightHalf = nextedgea->leftHalf;
                nextedgea->leftHalf = tmp;
            }
            if ( hb->startingVertex->id > hbm->startingVertex->id ) {
                tmp = nextedgeb->rightHalf;
                nextedgeb->rightHalf = nextedgeb->leftHalf;
                nextedgeb->leftHalf = tmp;
            }
        }

        rebindClassicCurrentNullEdgesIfNeeded(
            nextedgea->rightHalf,
            nextedgea->leftHalf,
            nextedgeb->leftHalf,
            nextedgeb->rightHalf);

        setCurrentConnectContext(i);
        if ( scanjoin(nextedgea->rightHalf, nextedgeb->leftHalf, &r0, &r1) ) {
            h1a = r0;
            h2b = r1;
            join(h1a, nextedgea->rightHalf, withDebug);
            if ( !isLooseA(h1a->mirrorHalfEdge()) ) {
                cutA(h1a);
            }
            join(h2b, nextedgeb->leftHalf, withDebug);
            if ( !isLooseB(h2b->mirrorHalfEdge()) ) {
                cutB(h2b);
            }
        }

        setCurrentConnectContext(i);
        if ( scanjoin(nextedgea->leftHalf, nextedgeb->rightHalf, &r0, &r1) ) {
            h2a = r0;
            h1b = r1;
            join(h2a, nextedgea->leftHalf, withDebug);
            if ( !isLooseA(h2a->mirrorHalfEdge()) ) {
                cutA(h2a);
            }
            join(h1b, nextedgeb->rightHalf, withDebug);
            if ( !isLooseB(h1b->mirrorHalfEdge()) ) {
                cutB(h1b);
            }
        }

        if ( h1a != 0 && h1b != 0 && h2a != 0 && h2b != 0 ) {
            cutA(nextedgea->rightHalf);
            cutB(nextedgeb->rightHalf);
            if ( isPipelineSummaryTraceEnabled() ) {
                tracePipelineSummary(String(("connect pair[" + str(i) +
                    "] produced cuts h1a=").c_str()) + summarizeHalfEdge(h1a) +
                    " h2a=" + summarizeHalfEdge(h2a) +
                    " h1b=" + summarizeHalfEdge(h1b) +
                    " h2b=" + summarizeHalfEdge(h2b));
            }
        }
        else {
            PolyhedralBoundedSolidStatistics::recordJoinIncompleteCase();
            PolyhedralBoundedSolidStatistics::recordOperationFailureCase();
            if ( isPipelineSummaryTraceEnabled() ) {
                tracePipelineSummary(String(("connect pair[" + str(i) +
                    "] incomplete h1a=").c_str()) + summarizeHalfEdge(h1a) +
                    " h2a=" + summarizeHalfEdge(h2a) +
                    " h1b=" + summarizeHalfEdge(h1b) +
                    " h2b=" + summarizeHalfEdge(h2b) +
                    (" looseA=" + str((int)endsa.size()) +
                     " looseB=" + str((int)endsb.size())).c_str());
            }
        }
    }

    if ( (debugFlags & DEBUG_05_CONNECT) != 0x00 ) {
        printf("  . Pending null edges to connect:\n");
        for ( j = 0; j < endsa.size(); j++ ) {
            printf("    . A[%d]: %s\n", (int)(j+1), endsa.get(j)->toString().c_str());
        }
        for ( j = 0; j < endsb.size(); j++ ) {
            printf("    . B[%d]: %s\n", (int)(j+1), endsb.get(j)->toString().c_str());
        }
    }
    tracePipelineSummary(("connect end sonfa=" + str((int)sonfa.size()) +
        " sonfb=" + str((int)sonfb.size()) +
        " looseA=" + str((int)endsa.size()) +
        " looseB=" + str((int)endsb.size())).c_str());
    // Per [MANT1988] Program 15.14 the main loop must leave
    // looseA == looseB == 0. The only survivors left are isolated
    // struts: both halves of one null edge still loose on A and on B.
    // The vertex/vertex classifier emits them at a coplanar contact
    // along a boundary ray (sectoroverlap is closed, see its comment)
    // where the curve does not pass, e.g. MANT1988_15_1 intersection and
    // difference. Such a strut bounds no null face; killing it restores
    // the vertex it split. It never joins anything, so it cannot fuse
    // shells (the retired pairLatentLooseEnds closure did, on
    // HOLLOW_BRICK).
    dropIsolatedStruts();
    tracePipelineSummary(("connect post-pass sonfa=" + str((int)sonfa.size()) +
        " sonfb=" + str((int)sonfb.size()) +
        " looseA=" + str((int)endsa.size()) +
        " looseB=" + str((int)endsb.size())).c_str());
    updateLastSnapshot();

    if ( isPipelineSummaryTraceEnabled() ) {
        for ( j = 0; j < endsa.size() && j < endsb.size(); j++ ) {
            tracePipelineSummary(String(("connect loose[" + str((int)j) +
                "] A=").c_str()) + summarizeHalfEdge(endsa.get(j)) + " B=" +
                summarizeHalfEdge(endsb.get(j)));
        }
    }
}

/**
A node without neighbours on the intersection curve is a point where
the two boundaries touch without crossing: nothing is to be cut there.
When such nodes are the only thing that keeps the curves from being
closed cycles, their null edges are removed before connect (each with
lkev, which merges its two coincident vertices back into one), so that
the rest is connected in curve order. Groups of nodes on a pair of
coplanar faces do not prevent it: on coplanar faces those groups are
made of the isolated nodes themselves (vertices of one solid lying in
a face of the other) and are gone once they are removed. They used to stay, and a single
one of them sent the whole operation to the order of emission, where a
face crossed twice along one line is joined across its hole
(plan-stage11, coplanar non-convex faces).
@return true when some null edge was removed
*/
BOOLEAN Connector::dropIsolatedNodes()
{
    ArrayList<int> dropped;
    int covered = 0;
    long i;
    long j;

    if ( !curveReport.pinchNodes.isEmpty() ||
         curveReport.oddFacePairGroupCount > 0 ||
         sonea->size() != soneb->size() ) {
        return FALSE;
    }
    for ( i = 0; i < curveReport.openChains.size(); i++ ) {
        const ArrayList<int>& chain = curveReport.openChains.get(i);
        for ( j = 0; j < chain.size(); j++ ) {
            if ( !liesInCoplanarFaces(chain.get(j)) ) {
                return FALSE;
            }
            dropped.add(chain.get(j));
        }
        covered += (int)chain.size();
    }
    dropped.addAll(curveReport.isolatedNodes);
    if ( dropped.isEmpty() ) {
        return FALSE;
    }
    for ( i = 0; i < curveReport.cycles.size(); i++ ) {
        covered += (int)curveReport.cycles.get(i).size();
    }
    if ( covered + (int)curveReport.isolatedNodes.size() !=
         curveReport.nodeCount ) {
        return FALSE;
    }
    dropped.sort(_NaturalOrderComparator<int>());
    for ( i = dropped.size() - 1; i >= 0; i-- ) {
        int index = dropped.get(i);
        _PolyhedralBoundedSolidEdge* a = (*sonea).get(index).e;
        _PolyhedralBoundedSolidEdge* b = (*soneb).get(index).e;
        tracePipelineSummary(String(("connect drop contact node " +
            str(index) + " A=").c_str()) + summarizeHalfEdge(a->rightHalf) +
            " B=" + summarizeHalfEdge(b->rightHalf));
        PolyhedralBoundedSolidEulerOperators::lkev(
            a->rightHalf->parentLoop->parentFace->parentSolid, a->rightHalf,
            a->leftHalf);
        PolyhedralBoundedSolidEulerOperators::lkev(
            b->rightHalf->parentLoop->parentFace->parentSolid, b->rightHalf,
            b->leftHalf);
        sonea->remove((long)index);
        soneb->remove((long)index);
    }
    return TRUE;
}

/**
True when node `index` is a vertex of one solid lying inside a face of
the other, with a face of its own on the plane of that face: on that
solid the null edge is a strut inside the face, and some face around
the vertex of the first solid is coplanar with it. A chain of such
nodes is an edge lying in a coplanar face; it crosses nothing.
*/
BOOLEAN Connector::liesInCoplanarFaces(int index)
{
    _PolyhedralBoundedSolidEdge* a = (*sonea).get(index).e;
    _PolyhedralBoundedSolidEdge* b = (*soneb).get(index).e;

    if ( a == 0 || b == 0 || a->rightHalf == 0 ||
         a->leftHalf == 0 || b->rightHalf == 0 ||
         b->leftHalf == 0 ) {
        return FALSE;
    }
    return isVertexInCoplanarFace(a, b) || isVertexInCoplanarFace(b, a);
}

/**
True when `strut` lies inside one face and some face around the ends
of `vertexEdge` is on the plane of that face.
*/
BOOLEAN Connector::isVertexInCoplanarFace(
    _PolyhedralBoundedSolidEdge* vertexEdge,
    _PolyhedralBoundedSolidEdge* strut)
{
    _PolyhedralBoundedSolidFace* face =
        strut->rightHalf->parentLoop->parentFace;
    InfinitePlane* plane = face->getContainingPlane();
    BOOLEAN result;

    if ( face != strut->leftHalf->parentLoop->parentFace || plane == 0 ) {
        // C++ port note: the plane is owned here
        delete plane;
        return FALSE;
    }
    PolyhedralBoundedSolidNumericPolicy::ToleranceContext context =
        PolyhedralBoundedSolidNumericPolicy::forSolids(face->parentSolid,
            vertexEdge->rightHalf->parentLoop->parentFace->parentSolid);
    result = hasFaceOnPlane(vertexEdge->rightHalf, *plane, context) ||
        hasFaceOnPlane(vertexEdge->leftHalf, *plane, context);
    delete plane;
    return result;
}

/** Walks the faces around the starting vertex of `start`. */
BOOLEAN Connector::hasFaceOnPlane(
    _PolyhedralBoundedSolidHalfEdge* start, const InfinitePlane& plane,
    const PolyhedralBoundedSolidNumericPolicy::ToleranceContext& context)
{
    _PolyhedralBoundedSolidHalfEdge* he = start;
    Vector3Dd normal = plane.getNormal();
    int guard = 0;

    do {
        InfinitePlane* own = he->parentLoop->parentFace->getContainingPlane();
        if ( own != 0 ) {
            Vector3Dd ownNormal = own->getNormal();
            delete own;
            if ( normal.crossProduct(ownNormal).length() <=
                     context.unitVectorTolerance() * normal.length() *
                         ownNormal.length() &&
                 Math::abs(plane.pointDistance(
                     he->startingVertex->position)) <=
                     context.bigEpsilon() ) {
                return TRUE;
            }
        }
        _PolyhedralBoundedSolidHalfEdge* mate = he->mirrorHalfEdge();
        if ( mate == 0 ) {
            return FALSE;
        }
        he = mate->next();
        guard++;
    } while ( he != 0 && he != start && guard < 1000 );
    return FALSE;
}

/**
Removes the null edges whose two halves are both loose, on A and on B
at the same loose positions (see the call site). Each is killed with
lkev, which merges its two coincident vertices back into one.
*/
void Connector::dropIsolatedStruts()
{
    long i;
    long j;

    for ( i = 0; i < endsa.size(); i++ ) {
        _PolyhedralBoundedSolidHalfEdge* a = endsa.get(i);
        _PolyhedralBoundedSolidHalfEdge* b = endsb.get(i);
        for ( j = i + 1; j < endsa.size(); j++ ) {
            if ( endsa.get(j) != a->mirrorHalfEdge() ||
                 endsb.get(j) != b->mirrorHalfEdge() ) {
                continue;
            }
            tracePipelineSummary(String("connect drop isolated strut A=")
                + summarizeHalfEdge(a) + " B=" + summarizeHalfEdge(b));
            PolyhedralBoundedSolidEulerOperators::lkev(
                a->parentLoop->parentFace->parentSolid, a,
                a->mirrorHalfEdge());
            PolyhedralBoundedSolidEulerOperators::lkev(
                b->parentLoop->parentFace->parentSolid, b,
                b->mirrorHalfEdge());
            removeLoosePair((int)j);
            removeLoosePair((int)i);
            if ( j < endsPairIndex.size() ) {
                endsPairIndex.remove(j);
            }
            if ( i < endsPairIndex.size() ) {
                endsPairIndex.remove(i);
            }
            i--;
            break;
        }
    }
}

// Integral constants bound to references (i.e. by `?:`) need a
// definition out of the class in C++98
>>>>>>> Stashed changes
