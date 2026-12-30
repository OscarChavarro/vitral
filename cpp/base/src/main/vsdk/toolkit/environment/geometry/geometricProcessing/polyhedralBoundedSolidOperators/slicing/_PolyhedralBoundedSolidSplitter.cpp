//= References:                                                             =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =

#include "java/lang/String.h"
#include <cmath>
#include <cstdio>

#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "java/util/HashMap.h"
#include "vsdk/toolkit/mathCore/statistics/PolyhedralBoundedSolidStatistics.h"
#include "vsdk/toolkit/environment/geometry/Geometry.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/_PolyhedralBoundedSolidVertexNeighborhood.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/slicing/_PolyhedralBoundedSolidSplitter.h"
#include "vsdk/toolkit/environment/geometry/surface/InfinitePlane.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidEulerOperators.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidStructuralCopy.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidValidationEngine.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.h"

namespace {

/**
C++ port note: the Java `double[] {x, y, z, shell}` entries of
`hasTouchingShells`.
*/
class _ShellPoint
{
private:
    double x;
    double y;
    double z;
    double shell;

public:
    double getX() const { return x; }
    void setX(double value) { x = value; }
    double getY() const { return y; }
    void setY(double value) { y = value; }
    double getZ() const { return z; }
    void setZ(double value) { z = value; }
    double getShell() const { return shell; }
    void setShell(double value) { shell = value; }
};

}

//= _PolyhedralBoundedSolidSplitterSectorClassification ===================

java::String _PolyhedralBoundedSolidSplitterSectorClassification::toString() const
{
    java::String msg = "{";
    msg += getSector()->toString().c_str();
    switch ( getClassification() ) {
      case ABOVE: msg += " ABOVE"; break;
      case BELOW: msg += " BELOW"; break;
      case ON: msg += " ON"; break;
      default: msg += "<INVALID!>"; break;
    }
    if ( isWide() ) {
        msg += " (W) ";
    }
    //msg = msg + ", pos: " + position;

    switch ( getSituation() ) {
      case COPLANAR_FACE: msg += "<COPLANAR_FACE>"; break;
      case INPLANE_EDGE: msg += "<INPLANE_EDGE>"; break;
      case CROSSING_EDGE: msg += "<CROSSING_EDGE>"; break;
      default: msg += "<UNDEFINED>"; break;
    }

    msg += "}";
    return java::String(msg.c_str());
}

//= _PolyhedralBoundedSolidSplitterNullEdge ===============================

_PolyhedralBoundedSolidSplitterNullEdge::_PolyhedralBoundedSolidSplitterNullEdge(
    _PolyhedralBoundedSolidEdge* eRef,
    const PolyhedralBoundedSolidNumericPolicy::ToleranceContext* numericContextRef)
    : eRef(eRef)
{
    this->numericContext = numericContextRef == nullptr ?
        PolyhedralBoundedSolidNumericPolicy::defaultContext() :
        *numericContextRef;
}

int _PolyhedralBoundedSolidSplitterNullEdge::compareTo(
    const _PolyhedralBoundedSolidSplitterNullEdge& other) const
{
    Vector3Dd a;
    Vector3Dd b;

    a = this->eRef->getRightHalf()->getStartingVertex()->getPosition();
    b = other.eRef->getRightHalf()->getStartingVertex()->getPosition();

    if ( PolyhedralBoundedSolidNumericPolicy
        ::compare(a.x(), b.x(), numericContext.bigEpsilon()) != 0 ) {
        if ( a.x() < b.x() ) {
            return -1;
        }
        return 1;
    }
    else {
        if ( PolyhedralBoundedSolidNumericPolicy
            ::compare(a.y(), b.y(), numericContext.bigEpsilon()) != 0 ) {
            if ( a.y() < b.y() ) {
                return -1;
            }
            return 1;
        }
        else {
            if ( a.z() < b.z() ) {
                return -1;
            }
            return 1;
        }
    }
}

//= _PolyhedralBoundedSolidSplitter =======================================

int _PolyhedralBoundedSolidSplitter::compareToZero(double value)
{
    return PolyhedralBoundedSolidNumericPolicy::compareToZero(value,
        numericContext);
}

/**
Implements function `addsoov` from section [MANT1988].14.4. and program
[MANT1988].14.2.
*/
void _PolyhedralBoundedSolidSplitter::addsoov(_SplitContext& ctx,
    _PolyhedralBoundedSolidVertex* vRef)
{
    int i;

    for ( i = 0; i < ctx.soov.size(); i++ ) {
        if ( ctx.soov.get(i) == vRef ) {
            return;
        }
    }
    ctx.soov.add(vRef);
}

/**
Implements solid splitting reduction step as indicated on sections
[MANT1988].14.2.1 and [MANT1988].14.4 and program [MANT1988].14.2.

This method is responsible for generating the set of coplanar
vertices of `inSolidRef` (with respect to `inSplittingPlane`) and store
them on `soov` for later usage.

This method subdivides all edges of `inSolidRef` that intersects
`inSplittingPlane` at their intersection points.
*/
void _PolyhedralBoundedSolidSplitter::splitGenerate(_SplitContext& ctx,
    PolyhedralBoundedSolid* inSolidRef, const InfinitePlane& inSplittingPlane)
{
    /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
    _PolyhedralBoundedSolidEdge* eRef;
    /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::next`; valid in this function; never
    /// deleted here.
    _PolyhedralBoundedSolidHalfEdge* heRef;
    /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::getStartingVertex`; valid in this
    /// function; never deleted here.
    _PolyhedralBoundedSolidVertex* v1Ref;
    /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::getStartingVertex`; valid in this
    /// function; never deleted here.
    _PolyhedralBoundedSolidVertex* v2Ref;
    Vector3Dd p;
    double d1;
    double d2;
    double t;
    int s1;
    int s2;
    int i;

    for ( i = 0; i < inSolidRef->getEdgesList().size(); i++ ) {
        eRef = inSolidRef->getEdgesList().get(i);
        v1Ref = eRef->getRightHalf()->getStartingVertex();
        v2Ref = eRef->getLeftHalf()->getStartingVertex();
        d1 = inSplittingPlane.pointDistance(v1Ref->getPosition());
        d2 = inSplittingPlane.pointDistance(v2Ref->getPosition());
        s1 = compareToZero(d1);
        s2 = compareToZero(d2);
        if ( (s1 == -1 && s2 == 1) || (s1 == 1 && s2 == -1) ) {
            t = d1 / (d1 - d2);
            p = v1Ref->getPosition().add((v2Ref->getPosition().subtract(v1Ref->getPosition())).multiply(t));
            heRef = eRef->getLeftHalf()->next();
            PolyhedralBoundedSolidEulerOperators::lmev(inSolidRef, eRef->getRightHalf(), heRef,
                inSolidRef->getMaxVertexId()+1, p);
            addsoov(ctx, heRef->previous()->getStartingVertex());
        }
        else {
            if ( s1 == 0 ) {
                addsoov(ctx, v1Ref);
            }
            if ( s2 == 0 ) {
                addsoov(ctx, v2Ref);
            }
        }
    }

}

/**
Current method is the first step for the initial classification of vertex
neighborhood for `vtxRef`, as indicated on section [MANT1988].14.5.2. and
program [MANT1988].14.4.

Vitral SDK's implementation of this procedure extends the original from
[MANT1988] by adding extra information flags to sector classifications
`.wide`, `.position` and `.situation`, as a debugging aid.

Sector convention. Entries follow the half-edges `he_k` leaving `vtxRef`,
with `he_(k+1) = mirror(he_k).next()`. Entry k classifies the edge `e_k`
of `he_k`. The face of `he_k` lies between `e_(k-1)` and `e_k`, so a
change of class between entries k-1 and k means the plane crosses the
face of `he_k`: the sector of entry k. A reflex face corner gets an extra
(wide) entry at its inward bisector, placed BEFORE the entry of its
half-edge, i.e. between `e_(k-1)` and `e_k` where it geometrically belongs
(problem [MANT1988].14.1). The same convention is used by the set
operator's vertex/face classifier.
*/
java::ArrayList<_PolyhedralBoundedSolidSplitterSectorClassification>
_PolyhedralBoundedSolidSplitter::getNeighborhood(
    _PolyhedralBoundedSolidVertex* vtxRef, const InfinitePlane& inSplittingPlane)
{
    return _PolyhedralBoundedSolidVertexNeighborhood::classify<
        _PolyhedralBoundedSolidSplitterSectorClassification>(vtxRef,
        inSplittingPlane);
}

/**
Current method applies the first reclassification rule presented at
sections [MANT1988].14.5.1 and [MANT1988].14.5.2. A face lying on the
plane spans the entry of its half-edge and the entry before it (see the
sector convention in `getNeighborhood`); both get the class that
leaves the face on the side opposite to its outward normal.
For the given vertex neigborhood, classify each edge according to whether
its final vertex lies above, on or below the `inSplittingPlane`. Tag
the edge with the corresponding label ABOVE, ON or BELOW.
Following program [MANT1988].14.5.
*/
void _PolyhedralBoundedSolidSplitter::reclassifyOnSectors(
    java::ArrayList<SectorClassification>& nbr,
    const InfinitePlane& inSplittingPlane)
{
    /// BORROW: result of `_PolyhedralBoundedSolidLoop::getParentFace`; valid in this function;
    /// never deleted here.
    _PolyhedralBoundedSolidFace* fRef;
    Vector3Dd c;
    double d;
    int i;

    for ( i = 0; i < nbr.size(); i++ ) {
        SectorClassification& l = nbr.get(i);
        fRef = l.getSector()->getParentLoop()->getParentFace();
        /// OWN: deleted in this function.
        InfinitePlane* facePlane = fRef->getContainingPlane();
        c = facePlane->getNormal().crossProduct(inSplittingPlane.getNormal());
        d = c.dotProduct(c);
        if ( compareToZero(d) == 0 ) {
            // Entering this means "faces are coplanar"
            d = facePlane->getNormal().dotProduct(inSplittingPlane.getNormal());
            if ( compareToZero(d) == 1 ) {
                l.setClassification(SectorClassification::BELOW);
                l.setSituation(SectorClassification::COPLANAR_FACE);
                nbr.get((i+nbr.size()-1)%nbr.size()).setClassification(SectorClassification::BELOW);
            }
            else {
                l.setClassification(SectorClassification::ABOVE);
                l.setSituation(SectorClassification::COPLANAR_FACE);
                nbr.get((i+nbr.size()-1)%nbr.size()).setClassification(SectorClassification::ABOVE);
            }
        }
        delete facePlane;
    }
}

/**
Current method applies the second reclassification rule presented at
sections [MANT1988].14.5.1 and [MANT1988].14.5.2:
After applying the first rule on method `reclassifyOnSectors`, ON edges
may appear in only four kinds of consecutive arrangements. For each
of the following arrangements, ON edge is reclassified as ABOVE or BELOW:
  - Sequence ABOVE/ON/ABOVE -> reclassified as BELOW
  - Sequence ABOVE/ON/BELOW -> reclassified as BELOW
  - Sequence BELOW/ON/BELOW -> reclassified as ABOVE
  - Sequence BELOW/ON/ABOVE -> reclassified as BELOW
Those 4 rules are designed so that nonmanifold results will be represented
as disconnected models.
Following program [MANT1988].14.6.

The two rules with equal neighbours are only right for a reflex (concave)
edge, where the solid lies on both sides of the plane and the section is
pinched at the edge. A convex edge with both neighbours on one side merely
touches the plane: reclassifying it to the other side would insert a pair
of null edges around a sector of zero width and produce a two-vertex null
face (found with the split fuzz, Stage E). A convex touching edge
therefore keeps the class of its neighbours.
*/
void _PolyhedralBoundedSolidSplitter::reclassifyOnEdges(
    java::ArrayList<SectorClassification>& nbr)
{
    int prev;
    int next;
    int i;
    int n = nbr.size();

    for ( i = 0; i < n; i++ ) {
        SectorClassification& l = nbr.get(i);
        if ( l.getClassification() != SectorClassification::ON ) {
            continue;
        }
        prev = nbr.get((n+i-1) % n).getClassification();
        next = nbr.get((i+1) % n).getClassification();
        if ( prev == next && !l.isWide() &&
             isConvexEdge(l.getSector()) ) {
            l.setClassification(prev);
        }
        else if ( prev == SectorClassification::BELOW &&
                  next == SectorClassification::BELOW ) {
            l.setClassification(SectorClassification::ABOVE);
        }
        else {
            l.setClassification(SectorClassification::BELOW);
        }
    }
}

/**
True when the edge of `heRef` is convex: with outward face normals `nA`
(face of `heRef`) and `nB` (face of its mirror) and loops running
counterclockwise about them, the edge is convex when
(nA x nB) . t > 0, `t` being the direction of `heRef`. The test is local
to the edge, so it holds for non-convex faces. Flat or undecidable
edges report false, which keeps the [MANT1988] rule.
*/
bool _PolyhedralBoundedSolidSplitter::isConvexEdge(
    _PolyhedralBoundedSolidHalfEdge* heRef)
{
    /// OWN: deleted in this function.
    InfinitePlane* pa;
    /// OWN: deleted in this function.
    InfinitePlane* pb;
    Vector3Dd t;
    double s;

    if ( heRef == nullptr || heRef->getParentEdge() == nullptr ) {
        return false;
    }
    pa = heRef->getParentLoop()->getParentFace()->getContainingPlane();
    pb = heRef->mirrorHalfEdge()->getParentLoop()->getParentFace()->getContainingPlane();
    if ( pa == nullptr || pb == nullptr ) {
        delete pa;
        delete pb;
        return false;
    }
    t = heRef->next()->getStartingVertex()->getPosition().subtract(
        heRef->getStartingVertex()->getPosition());
    if ( t.length() <= numericContext.unitVectorTolerance() ) {
        delete pa;
        delete pb;
        return false;
    }
    s = pa->getNormal().crossProduct(pb->getNormal())
        .dotProduct(t.normalized());
    delete pa;
    delete pb;
    return s > numericContext.unitVectorTolerance();
}

/**
Following section [MANT1988].14,6,2 and program [MANT1988].14.7.
Note, this code is horrible! YUCK! :P

With respect to the original algorithm from [MANT1988], current
implementation adds an extra check to ensure the orientation of the
edges from below to above.

The null edge is inserted in the sectors where the class changes: the
entry AFTER each BELOW/ABOVE and ABOVE/BELOW transition (the face of that
entry's half-edge is the one the plane crosses). Taking the entry before
the transition, as this code used to, puts the null edge in the wrong face
whenever the ON-vertex has more than two edges, so no null edges could be
joined and the whole solid was lost (defect S-01, plane through a vertex).
*/
void _PolyhedralBoundedSolidSplitter::insertNullEdges(
    _SplitContext& ctx,
    java::ArrayList<SectorClassification>& nbr,
    PolyhedralBoundedSolid* inSolidRef, const InfinitePlane& inSplittingPlane)
{
    int start;
    int i;
    /// BORROW: result of `_PolyhedralBoundedSolidSectorClassification::getSector`, result of
    /// `_PolyhedralBoundedSolidHalfEdge::previous`; valid in this function; never deleted here.
    _PolyhedralBoundedSolidHalfEdge* headRef;
    /// BORROW: result of `_PolyhedralBoundedSolidSectorClassification::getSector`, result of
    /// `_PolyhedralBoundedSolidHalfEdge::previous`; valid in this function; never deleted here.
    _PolyhedralBoundedSolidHalfEdge* tailRef;
    int nnbr = nbr.size();

    (void)inSplittingPlane;
    if ( nnbr <= 0 ) return;

    //- Locate the head of an ABOVE-sequence --------------------------
    i = 0;
    while ( !( nbr.get(i).getClassification() == SectorClassification::BELOW &&
               nbr.get((i+1)%nnbr).getClassification() == SectorClassification::ABOVE )  ) {
        i++;
        if ( i >= nnbr ) {
            return;
        }
    }
    start = i;
    headRef = nbr.get((i+1) % nnbr).getSector();

    //-----------------------------------------------------------------
    while ( true ) {
        //- Locate the final sector of the sequence ------------------
        while ( !( nbr.get(i).getClassification() == SectorClassification::ABOVE &&
                   nbr.get((i+1)%nnbr).getClassification() == SectorClassification::BELOW ) ) {
            i = (i+1) % nnbr;
        }
        tailRef = nbr.get((i+1) % nnbr).getSector();

        //- Insert null edge -----------------------------------------
        // Always the same orientation, so that the two null-edge halves
        // lying in a crossed face are a right and a left half and
        // `neighbor` can join them. Choosing it per vertex from the side
        // of head's far end (as this code used to) gave inconsistent
        // orientations at reflex ON-vertices.
        // A face crossed twice at this vertex (reflex corner) is the
        // sector of two runs. After the first null edge split the
        // vertex, the corner left for the second crossing starts at
        // the null half inserted just before the sector half-edge.
        if ( tailRef->getStartingVertex() != headRef->getStartingVertex() ) {
            if ( tailRef->previous()->getStartingVertex() == headRef->getStartingVertex() ) {
                tailRef = tailRef->previous();
            }
            else if ( headRef->previous()->getStartingVertex() ==
                      tailRef->getStartingVertex() ) {
                headRef = headRef->previous();
            }
        }
        PolyhedralBoundedSolidEulerOperators::lmev(inSolidRef, tailRef, headRef,
            inSolidRef->getMaxVertexId()+1, headRef->getStartingVertex()->getPosition());
        if ( headRef == tailRef ) {
            // A run made of one wide (bisector) entry only: the plane
            // enters and leaves the same reflex face corner at the
            // vertex. lmev(he, he) inserts a strut edge with both
            // halves in that face ([MANT1988] Sec. 14.6.2).
            ctx.struts.put(tailRef->previous()->getParentEdge(), true);
        }
        ctx.sone.add(_PolyhedralBoundedSolidSplitterNullEdge(
            tailRef->previous()->getParentEdge(), &numericContext));

        //- Locate the start of the next sequence --------------------
        while ( !( nbr.get(i).getClassification() == SectorClassification::BELOW &&
                   nbr.get((i+1) % nnbr).getClassification() == SectorClassification::ABOVE ) ) {
            i = (i+1) % nnbr;
            if ( i == start ) {
                return;
            }
        }
        // Program 14.7 starts every ABOVE run at its own head. This
        // code used to keep the head of the first run, so a vertex
        // with two runs got its second null edge in the wrong sector.
        headRef = nbr.get((i+1) % nnbr).getSector();
    }
}

/**
Vertex neighborhood classifier, as presented in section [MANT1988].14.5,
and program 14.3.

Earlier versions reversed the neighborhood when it had in-plane edges, to
compensate for taking the null-edge sectors one entry too early. With the
sector convention documented on `getNeighborhood` no reversal is needed.
*/
void _PolyhedralBoundedSolidSplitter::splitClassify(_SplitContext& ctx,
    PolyhedralBoundedSolid* inSolidRef, const InfinitePlane& inSplittingPlane)
{
    int i;

    /// Following variable `nbr` from program [MANT1988].14.3.
    java::ArrayList<SectorClassification> nbr;

    for ( i = 0; i < ctx.soov.size(); i++ ) {
        nbr = getNeighborhood(ctx.soov.get(i), inSplittingPlane);
        reclassifyOnSectors(nbr, inSplittingPlane);
        reclassifyOnEdges(nbr);
        insertNullEdges(ctx, nbr, inSolidRef, inSplittingPlane);
    }
}

/**
Following section [MANT1988].14.7.2. and program [MANT1988].14.9.
*/
_PolyhedralBoundedSolidHalfEdge* _PolyhedralBoundedSolidSplitter::canJoin(
    _SplitContext& ctx, _PolyhedralBoundedSolidHalfEdge* heRef)
{
    /// BORROW: element of `ends`; valid in this function; never deleted here.
    _PolyhedralBoundedSolidHalfEdge* retRef;
    int i;

    for ( i = 0; i < ctx.ends.size(); i++ ) {
        if ( neighbor(heRef, ctx.ends.get(i)) ) {
            retRef = ctx.ends.get(i);
            ctx.ends.remove((long int)i);
            ctx.tieds.add(retRef);
            return retRef;
        }
    }
    ctx.ends.add(heRef);
    return nullptr;
}

/**
Following section [MANT1988].14.7.2. and program [MANT1988].14.10.
*/
void _PolyhedralBoundedSolidSplitter::cut(_SplitContext& ctx,
    _PolyhedralBoundedSolidHalfEdge* heRef)
{
    /// BORROW: result of `_PolyhedralBoundedSolidFace::getParentSolid`; valid in this function;
    /// never deleted here.
    PolyhedralBoundedSolid* sRef;

    sRef = heRef->getParentLoop()->getParentFace()->getParentSolid();

    if ( heRef->getParentEdge()->getRightHalf()->getParentLoop() ==
         heRef->getParentEdge()->getLeftHalf()->getParentLoop() ) {
        ctx.sonf.add(heRef->getParentLoop()->getParentFace());
        PolyhedralBoundedSolidEulerOperators::lkemr(sRef, heRef->getParentEdge()->getRightHalf(), heRef->getParentEdge()->getLeftHalf());
    }
    else {
        PolyhedralBoundedSolidEulerOperators::lkef(sRef, heRef->getParentEdge()->getRightHalf(), heRef->getParentEdge()->getLeftHalf());
    }
}

bool _PolyhedralBoundedSolidSplitter::isLoose(_SplitContext& ctx,
    _PolyhedralBoundedSolidHalfEdge* heRef)
{
    int i;

    for ( i = 0; i < ctx.tieds.size(); i++ ) {
        if ( heRef == ctx.tieds.get(i) ) return false;
    }

    return true;
}

/**
Following section [MANT1988].14.7.2. and program [MANT1988].14.9.
*/
void _PolyhedralBoundedSolidSplitter::splitConnect(_SplitContext& ctx)
{
    int i;
    /// BORROW: result of `_PolyhedralBoundedSolidSplitterNullEdge::getE`; valid in this function;
    /// never deleted here.
    _PolyhedralBoundedSolidEdge* nextedgeRef;
    /// BORROW: result of `_PolyhedralBoundedSolidSplitter::canJoin`; valid in this function; never
    /// deleted here.
    _PolyhedralBoundedSolidHalfEdge* h1Ref;
    /// BORROW: result of `_PolyhedralBoundedSolidSplitter::canJoin`; valid in this function; never
    /// deleted here.
    _PolyhedralBoundedSolidHalfEdge* h2Ref;

    // As Java `Collections.sort`: stable, with the order of `compareTo`
    ctx.sone.sort([](const _PolyhedralBoundedSolidSplitterNullEdge& a,
           const _PolyhedralBoundedSolidSplitterNullEdge& b) {
            return a.compareTo(b);
        });

    for ( i = 0; i < ctx.sone.size(); i++ ) {
        nextedgeRef = ctx.sone.get(i).getE();
        if ( ctx.struts.containsKey(nextedgeRef) ) {
            orientStrut(ctx, nextedgeRef);
        }
        h1Ref = canJoin(ctx, nextedgeRef->getRightHalf());
        if ( h1Ref != nullptr ) {
            join(h1Ref, nextedgeRef->getRightHalf(), false);
            ctx.tieds.add(nextedgeRef->getRightHalf());
            if ( !isLoose(ctx, h1Ref->mirrorHalfEdge()) ) {
                cut(ctx, h1Ref);
            }
        }
        h2Ref = canJoin(ctx, nextedgeRef->getLeftHalf());
        if ( h2Ref != nullptr ) {
            join(h2Ref, nextedgeRef->getLeftHalf(), false);
            ctx.tieds.add(nextedgeRef->getLeftHalf());
            if ( !isLoose(ctx, h2Ref->mirrorHalfEdge()) ) {
                cut(ctx, h2Ref);
            }
        }
        if ( h1Ref != nullptr && h2Ref != nullptr ) {
            cut(ctx, nextedgeRef->getRightHalf());
        }
    }
}

/**
A strut (null edge from lmev(he, he)) sits at a reflex corner of a face
that the section line crosses straight through the vertex. Its halves
are `s1` (from the original vertex to the new one) followed by `s2`
in the face loop, and `s2.next()` leaves the vertex along the face
boundary in direction `a`. Joining the earlier loose end `E` of that
face to `s1` leaves `s2` in the part of the face that holds the
boundary after the vertex; joining it to `s2` leaves `s1` in the part
before. The far end of the section line must end up with the half
that stays loose, so `s1` is joined when `E` lies on the second ray
counterclockwise from `a`, and `s2` otherwise. `canJoin` pairs a right
half with a left one, so the edge's right/left roles are swapped when
needed for the chosen half to be complementary to `E`.
*/
void _PolyhedralBoundedSolidSplitter::orientStrut(_SplitContext& ctx,
    _PolyhedralBoundedSolidEdge* strutRef)
{
    /// BORROW: result of `_PolyhedralBoundedSolidEdge::getRightHalf`, result of
    /// `_PolyhedralBoundedSolidEdge::getLeftHalf`; valid in this function; never deleted here.
    _PolyhedralBoundedSolidHalfEdge* s1Ref;
    /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::next`; valid in this function; never
    /// deleted here.
    _PolyhedralBoundedSolidHalfEdge* s2Ref;
    /// BORROW: element of `ends`; valid in this function; never deleted here.
    _PolyhedralBoundedSolidHalfEdge* eRef = nullptr;
    /// BORROW: `s1Ref`, `s2Ref`; valid in this function; never deleted here.
    _PolyhedralBoundedSolidHalfEdge* wantedRef;
    /// BORROW: result of `_PolyhedralBoundedSolidLoop::getParentFace`; valid in this function;
    /// never deleted here.
    _PolyhedralBoundedSolidFace* faceRef;
    Vector3Dd v;
    Vector3Dd a;
    Vector3Dd d;
    Vector3Dd n;
    int i;

    s1Ref = strutRef->getRightHalf()->next() == strutRef->getLeftHalf() ?
        strutRef->getRightHalf() : strutRef->getLeftHalf();
    s2Ref = s1Ref->next();
    faceRef = s1Ref->getParentLoop()->getParentFace();
    for ( i = 0; i < ctx.ends.size(); i++ ) {
        if ( ctx.ends.get(i)->getParentLoop()->getParentFace() == faceRef ) {
            eRef = ctx.ends.get(i);
            break;
        }
    }
    /// OWN: deleted in this function.
    InfinitePlane* facePlane = faceRef->getContainingPlane();
    if ( eRef == nullptr || facePlane == nullptr ) {
        delete facePlane;
        return;
    }
    v = s1Ref->getStartingVertex()->getPosition();
    a = s2Ref->next()->next()->getStartingVertex()->getPosition().subtract(v);
    d = eRef->getStartingVertex()->getPosition().subtract(v);
    n = facePlane->getNormal();
    delete facePlane;
    if ( d.length() <= numericContext.unitVectorTolerance() ) {
        return;
    }
    wantedRef = ccwAngle(a, d, n) > ccwAngle(a, d.multiply(-1.0), n) ?
        s1Ref : s2Ref;
    bool eIsRight = eRef == eRef->getParentEdge()->getRightHalf();
    bool wantedIsRight = wantedRef == strutRef->getRightHalf();
    if ( eIsRight == wantedIsRight ) {
        /// BORROW: result of `_PolyhedralBoundedSolidEdge::getRightHalf`; valid in this function;
        /// never deleted here.
        _PolyhedralBoundedSolidHalfEdge* tmpRef = strutRef->getRightHalf();
        strutRef->setRightHalf(strutRef->getLeftHalf());
        strutRef->setLeftHalf(tmpRef);
    }
}

/** Counterclockwise angle about `n` from `a` to `b`, in [0, 2 pi). */
double _PolyhedralBoundedSolidSplitter::ccwAngle(const Vector3Dd& a,
    const Vector3Dd& b, const Vector3Dd& n)
{
    double angle = std::atan2(n.dotProduct(a.crossProduct(b)),
        a.dotProduct(b));
    return angle < 0.0 ? angle + 2.0 * java::Math::PI : angle;
}

/**
Following section [MANT1988].14.8. and program [MANT1988].14.12.
*/
void _PolyhedralBoundedSolidSplitter::classify(_SplitContext& ctx,
                                               PolyhedralBoundedSolid* aboveRef,
                                               PolyhedralBoundedSolid* belowRef)
{
    int i;
    int half = ctx.sonf.size()/2;

    for ( i = 0; i < half; i++ ) {
        movefac(ctx.sonf.get(i), aboveRef);
        ctx.facesToFixAbove.add(ctx.sonf.get(i));
        movefac(ctx.sonf.get(i+half), belowRef);
        ctx.facesToFixBelow.add(ctx.sonf.get(i+half));
    }
}

/**
A face `aRef` is "inside" other `bRef` (and should be an internal loop) if
all vertices from `bRef` are inside the polygon of `aRef`.

PRE: given faces are coplanar.
*/
bool _PolyhedralBoundedSolidSplitter::faceInsideFace(
    _PolyhedralBoundedSolidFace* aRef, _PolyhedralBoundedSolidFace* bRef)
{
    int i;
    /// BORROW: `heStartRef`, result of `_PolyhedralBoundedSolidHalfEdge::next`; valid in this
    /// function; never deleted here.
    _PolyhedralBoundedSolidHalfEdge* heRef;
    /// BORROW: result of `_PolyhedralBoundedSolidLoop::getBoundaryStartHalfEdge`; valid in this
    /// function; never deleted here.
    _PolyhedralBoundedSolidHalfEdge* heStartRef;

    for ( i = 0; i < bRef->getBoundariesList().size(); i++ ) {
        heStartRef = bRef->getBoundariesList().get(i)->getBoundaryStartHalfEdge();
        heRef = heStartRef;
        do {
            if ( aRef->testPointInside(heRef->getStartingVertex()->getPosition(),
                    numericContext.bigEpsilon()) == Geometry::OUTSIDE ) {
                return false;
            }
            heRef = heRef->next();
        } while ( heRef != heStartRef );
    }
    return true;
}

void _PolyhedralBoundedSolidSplitter::fixNullFaces(
    java::ArrayList<_PolyhedralBoundedSolidFace*>& l)
{
    if ( l.size() == 1 ) {
        l.remove(0L);
        return;
    }

    int i;
    int j;

    for ( i = 0; i < l.size(); i++ ) {
        for ( j = 0; j < l.size(); j++ ) {
            if ( i == j ) continue;
            if ( faceInsideFace(l.get(j), l.get(i)) ) {
                PolyhedralBoundedSolidEulerOperators::lkfmrh(
                    l.get(i)->getParentSolid(), l.get(i), l.get(j));
                l.remove((long int)j);
                // Repeat he process with remaining list
                fixNullFaces(l);
                return;
            }
        }
    }
}

/**
Following section [MANT1988].14.8. and program [MANT1988].14.11.

The two halves of `sonf` are not tied to a side of the plane by the
construction, so each piece is put in the list of the side its vertices
lie on (it used to be the opposite one for every plane).
*/
void _PolyhedralBoundedSolidSplitter::splitFinish(_SplitContext& ctx,
    PolyhedralBoundedSolid* inSolidRef,
    const InfinitePlane& inSplittingPlane,
    java::ArrayList<PolyhedralBoundedSolid*>& outSolidsAbove,
    java::ArrayList<PolyhedralBoundedSolid*>& outSolidsBelow)
{
    int i;
    int firstHalfSize;
    /// ARENA: new face of the solid's `polygonsList`; deleted with the solid.
    _PolyhedralBoundedSolidFace* newfaceRef;

    firstHalfSize = ctx.sonf.size();
    for ( i = 0; i < firstHalfSize; i++ ) {
        newfaceRef = PolyhedralBoundedSolidEulerOperators::lmfkrh(inSolidRef,
            ctx.sonf.get(i)->getBoundariesList().get(1),
            inSolidRef->getMaxFaceId()+1);
        ctx.sonf.add(newfaceRef);
    }
    ctx.above = new PolyhedralBoundedSolid();
    ctx.below = new PolyhedralBoundedSolid();
    classify(ctx, ctx.above, ctx.below);
    forgetMovedNodes(inSolidRef);
    fixNullFaces(ctx.facesToFixAbove);
    fixNullFaces(ctx.facesToFixBelow);
    cleanup(ctx.above);
    resolvePinchedLoops(ctx.above);
    PolyhedralBoundedSolidValidationEngine::validateIntermediate(ctx.above, false);
    cleanup(ctx.below);
    resolvePinchedLoops(ctx.below);
    PolyhedralBoundedSolidValidationEngine::validateIntermediate(ctx.below, false);
    if ( sideOf(ctx.above, inSplittingPlane) < 0 ||
         sideOf(ctx.below, inSplittingPlane) > 0 ) {
        /// OWN: moved to `ctx.below`.
        PolyhedralBoundedSolid* swap = ctx.above;
        ctx.above = ctx.below;
        ctx.below = swap;
    }
    separateShells(ctx.above, ctx.shellsAbove);
    separateShells(ctx.below, ctx.shellsBelow);

    // Nothing throws from here on: the shells pass to the caller
    if ( !ctx.shellsAbove.contains(ctx.above) ) {
        releaseIntermediate(ctx.above, ctx.shellsAbove);
    }
    ctx.above = nullptr;
    if ( !ctx.shellsBelow.contains(ctx.below) ) {
        releaseIntermediate(ctx.below, ctx.shellsBelow);
    }
    ctx.below = nullptr;
    outSolidsAbove.addAll(ctx.shellsAbove);
    ctx.shellsAbove.clear();
    outSolidsBelow.addAll(ctx.shellsBelow);
    ctx.shellsBelow.clear();
}

/**
A plane through a reflex vertex can cut a section made of two regions
that touch at that vertex. Connect then closes both regions in one
loop that passes twice through the contact point, and the section face
is self-touching. Two forms appear, and each is resolved with Euler
operators so that every face loop is simple:

- The loop passes twice through the same vertex: the piece is two regions
  joined only at that vertex. `lmev` splits the vertex between the two
  half-edges (the new edge, of zero length, is a bridge of the loop),
  `lkemr` removes the bridge leaving two rings, and `lmfkrh` makes the
  second ring a face of its own. The two regions become shells that touch
  at a vertex position, which `separateShells` returns as separate solids
  ([MANT1988] Sec. 14.5.1).
- The loop passes through two distinct vertices at the same position: the
  piece is one manifold solid whose section has two faces sharing that
  point. `lmef` splits the face with a zero-length edge between them and
  `lkev` merges the two vertices.
*/
void _PolyhedralBoundedSolidSplitter::resolvePinchedLoops(
    PolyhedralBoundedSolid* pieceRef)
{
    bool changed = true;

    while ( changed ) {
        changed = false;
        int f;
        for ( f = 0; f < pieceRef->getPolygonsList().size() && !changed;
              f++ ) {
            /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted
            /// here.
            _PolyhedralBoundedSolidFace* faceRef =
                pieceRef->getPolygonsList().get(f);
            int l;
            for ( l = 0; l < faceRef->getBoundariesList().size() && !changed;
                  l++ ) {
                changed = resolveOnePinch(pieceRef,
                    faceRef->getBoundariesList().get(l));
            }
        }
    }
}

bool _PolyhedralBoundedSolidSplitter::resolveOnePinch(
    PolyhedralBoundedSolid* pieceRef, _PolyhedralBoundedSolidLoop* loopRef)
{
    int n = loopRef->getHalfEdgesList().size();
    int a;
    int b;

    if ( n < 4 ) {
        return false;
    }
    for ( a = 0; a < n; a++ ) {
        for ( b = a + 2; b < n; b++ ) {
            if ( a == 0 && b == n - 1 ) {
                continue;
            }
            /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted
            /// here.
            _PolyhedralBoundedSolidHalfEdge* haRef = loopRef->getHalfEdgesList().get(a);
            /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted
            /// here.
            _PolyhedralBoundedSolidHalfEdge* hbRef = loopRef->getHalfEdgesList().get(b);
            /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::getStartingVertex`; valid in
            /// this function; never deleted here.
            _PolyhedralBoundedSolidVertex* vaRef = haRef->getStartingVertex();
            /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::getStartingVertex`; valid in
            /// this function; never deleted here.
            _PolyhedralBoundedSolidVertex* vbRef = hbRef->getStartingVertex();

            if ( vaRef == vbRef ) {
                if ( !rotatesInto(haRef, hbRef) ) {
                    continue;
                }
                PolyhedralBoundedSolidEulerOperators::lmev(pieceRef, haRef, hbRef,
                    pieceRef->getMaxVertexId() + 1,
                    Vector3Dd(vaRef->getPosition()));
                // lmev put the new edge before ha and before hb, both
                // in this loop: it is a bridge.
                /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::previous`; valid in this
                /// function; never deleted here.
                _PolyhedralBoundedSolidHalfEdge* bridgeARef = haRef->previous();
                /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::previous`; valid in this
                /// function; never deleted here.
                _PolyhedralBoundedSolidHalfEdge* bridgeBRef = hbRef->previous();
                PolyhedralBoundedSolidEulerOperators::lkemr(pieceRef,
                    bridgeARef, bridgeBRef);
                /// BORROW: result of `_PolyhedralBoundedSolidLoop::getParentFace`; valid in this
                /// function; never deleted here.
                _PolyhedralBoundedSolidFace* faceRef = loopRef->getParentFace();
                PolyhedralBoundedSolidEulerOperators::lmfkrh(pieceRef,
                    faceRef->getBoundariesList().get(
                        faceRef->getBoundariesList().size() - 1),
                    pieceRef->getMaxFaceId() + 1);
                return true;
            }
            if ( PolyhedralBoundedSolidNumericPolicy::pointsCoincident(
                     vaRef->getPosition(), vbRef->getPosition(), numericContext) ) {
                if ( PolyhedralBoundedSolidEulerOperators::lmef(pieceRef, haRef,
                         hbRef, pieceRef->getMaxFaceId() + 1) == nullptr ) {
                    continue;
                }
                // lmef put the half-edge from vb before ha and the one
                // from va before hb; lkev keeps va.
                PolyhedralBoundedSolidEulerOperators::lkev(pieceRef,
                    haRef->previous(), hbRef->previous());
                return true;
            }
        }
    }
    return false;
}

/**
True when turning around the vertex of `fromRef` (mirror, then next, as lmev
does) reaches `toRef`.
*/
bool _PolyhedralBoundedSolidSplitter::rotatesInto(
    _PolyhedralBoundedSolidHalfEdge* fromRef, _PolyhedralBoundedSolidHalfEdge* toRef)
{
    /// BORROW: parameter `fromRef`, result of `_PolyhedralBoundedSolidHalfEdge::next`; valid in
    /// this function; never deleted here.
    _PolyhedralBoundedSolidHalfEdge* heRef = fromRef;
    int steps;

    for ( steps = 0; steps < 1000; steps++ ) {
        if ( heRef == toRef ) {
            return true;
        }
        /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::mirrorHalfEdge`; valid in this
        /// function; never deleted here.
        _PolyhedralBoundedSolidHalfEdge* mirrorRef = heRef->mirrorHalfEdge();
        if ( mirrorRef == nullptr ) {
            return false;
        }
        heRef = mirrorRef->next();
        if ( heRef == fromRef ) {
            return false;
        }
    }
    return false;
}

/**
The pieces on one side of the plane can be several shells. Disjoint
shells stay together in one solid, as program [MANT1988].14.12 leaves
them. Shells that touch at a vertex or along an edge (the non-manifold
situations [MANT1988] Sec. 14.5.1 resolves as disconnected models) are
returned as separate solids, so that every solid in the output lists is
a valid manifold B-Rep.
*/
void _PolyhedralBoundedSolidSplitter::separateShells(PolyhedralBoundedSolid* pieceRef,
    java::ArrayList<PolyhedralBoundedSolid*>& outShells)
{
    if ( !hasTouchingShells(pieceRef) ) {
        outShells.add(pieceRef);
        return;
    }
    while ( pieceRef->getPolygonsList().size() > 0 ) {
        /// OWN: handed to list `outShells`.
        PolyhedralBoundedSolid* shell = new PolyhedralBoundedSolid();
        outShells.add(shell);
        movefac(pieceRef->getPolygonsList().get(0), shell);
        cleanup(shell);
        updateMaximumIds(shell);
        PolyhedralBoundedSolidValidationEngine::validateIntermediate(shell, false);
    }
}

/**
Labels the shells (connected components of the face/edge adjacency
graph) and reports whether two different shells have a vertex at the
same position. A split creates a vertex at every contact point, so
shells that touch always share a vertex position.
*/
bool _PolyhedralBoundedSolidSplitter::hasTouchingShells(
    PolyhedralBoundedSolid* solidRef)
{
    java::HashMap<_PolyhedralBoundedSolidFace*, int> shellOf;
    java::ArrayList<_PolyhedralBoundedSolidFace*> stack;
    java::ArrayList<_ShellPoint> points;
    int shells = 0;
    int i;

    for ( i = 0; i < solidRef->getPolygonsList().size(); i++ ) {
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidFace* startRef = solidRef->getPolygonsList().get(i);
        if ( shellOf.containsKey(startRef) ) {
            continue;
        }
        shellOf.put(startRef, shells);
        stack.add(startRef);
        while ( !stack.isEmpty() ) {
            /// BORROW: element of `stack`; valid in this function; never deleted here.
            _PolyhedralBoundedSolidFace* fRef = stack.get(stack.size() - 1);
            stack.remove(stack.size() - 1);
            int j;
            for ( j = 0; j < fRef->getBoundariesList().size(); j++ ) {
                /// BORROW: result of `CircularArrayList::get`; valid in this function; never
                /// deleted here.
                _PolyhedralBoundedSolidLoop* lRef = fRef->getBoundariesList().get(j);
                int k;
                for ( k = 0; k < lRef->getHalfEdgesList().size(); k++ ) {
                    /// BORROW: result of `CircularArrayList::get`; valid in this function; never
                    /// deleted here.
                    _PolyhedralBoundedSolidHalfEdge* heRef =
                        lRef->getHalfEdgesList().get(k);
                    Vector3Dd p = heRef->getStartingVertex()->getPosition();
                    _ShellPoint entry;
                    entry.setX(p.x());
                    entry.setY(p.y());
                    entry.setZ(p.z());
                    entry.setShell(shells);
                    points.add(entry);
                    /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::mirrorHalfEdge`; valid
                    /// in this function; never deleted here.
                    _PolyhedralBoundedSolidHalfEdge* mRef = heRef->mirrorHalfEdge();
                    if ( mRef != nullptr && mRef->getParentLoop() != nullptr &&
                         mRef->getParentLoop()->getParentFace() != nullptr &&
                         !shellOf.containsKey(mRef->getParentLoop()->getParentFace()) ) {
                        shellOf.put(mRef->getParentLoop()->getParentFace(), shells);
                        stack.add(mRef->getParentLoop()->getParentFace());
                    }
                }
            }
        }
        shells++;
    }
    if ( shells <= 1 ) {
        return false;
    }

    double tolerance = numericContext.bigEpsilon();
    points.sort([](const _ShellPoint& u, const _ShellPoint& w) {
            return java::Double::compare(u.getX(), w.getX());
        });
    for ( i = 0; i < points.size(); i++ ) {
        _ShellPoint u = points.get(i);
        int j;
        for ( j = i + 1; j < points.size() &&
                  points.get(j).getX() - u.getX() <= tolerance; j++ ) {
            _ShellPoint w = points.get(j);
            if ( u.getShell() != w.getShell() &&
                 java::Math::abs(u.getY() - w.getY()) <= tolerance &&
                 java::Math::abs(u.getZ() - w.getZ()) <= tolerance ) {
                return true;
            }
        }
    }
    return false;
}

void _PolyhedralBoundedSolidSplitter::updateMaximumIds(
    PolyhedralBoundedSolid* solidRef)
{
    int maxVertex = -1;
    int maxFace = -1;
    int i;

    for ( i = 0; i < solidRef->getVerticesList().size(); i++ ) {
        maxVertex = java::Math::max(maxVertex,
            solidRef->getVerticesList().get(i)->getId());
    }
    for ( i = 0; i < solidRef->getPolygonsList().size(); i++ ) {
        maxFace = java::Math::max(maxFace, solidRef->getPolygonsList().get(i)->getId());
    }
    solidRef->setMaxVertexId(maxVertex);
    solidRef->setMaxFaceId(maxFace);
}

/**
True when some vertex lies strictly above the plane and some strictly
below. Otherwise the plane misses the solid or only touches it (at a
vertex, along an edge or on a face), there is nothing to cut, and
running the algorithm would only insert null edges along the contact
and return a degenerate piece.
*/
bool _PolyhedralBoundedSolidSplitter::straddles(PolyhedralBoundedSolid* solidRef,
    const InfinitePlane& plane)
{
    bool above = false;
    bool below = false;
    int i;

    for ( i = 0; i < solidRef->getVerticesList().size(); i++ ) {
        int side = compareToZero(plane.pointDistance(
            solidRef->getVerticesList().get(i)->getPosition()));
        above |= side > 0;
        below |= side < 0;
        if ( above && below ) {
            return true;
        }
    }
    return false;
}

/**
Side of the plane a piece lies on: the sign of the signed distance of
its farthest vertex (0 when every vertex is on the plane or the piece
is empty).
*/
int _PolyhedralBoundedSolidSplitter::sideOf(PolyhedralBoundedSolid* pieceRef,
    const InfinitePlane& plane)
{
    double best = 0.0;
    int i;

    for ( i = 0; i < pieceRef->getVerticesList().size(); i++ ) {
        double d = plane.pointDistance(
            pieceRef->getVerticesList().get(i)->getPosition());
        if ( java::Math::abs(d) > java::Math::abs(best) ) {
            best = d;
        }
    }
    return compareToZero(best);
}

/**
Removes from the lists of `s` the nodes another list holds now. `cleanup`
lists the edges and vertices of the moved faces in `first` and `second`
without unlisting them from the working copy; `resolvePinchedLoops` then
deletes some of them (lkev, lkemr), and `releaseIntermediate` of the
working copy would read them after that.
*/
template <class E>
static void keepOwnedOnly(CircularArrayList<E*>& list)
{
    java::ArrayList<E*> owned;
    int i;

    for ( i = 0; i < list.size(); i++ ) {
        if ( list.get(i)->getListOwner() == &list ) {
            owned.add(list.get(i));
        }
    }
    if ( owned.size() == list.size() ) {
        return;
    }
    list.clear();
    for ( i = 0; i < owned.size(); i++ ) {
        list.add(owned.get(i));
    }
}

void _PolyhedralBoundedSolidSplitter::forgetMovedNodes(
    PolyhedralBoundedSolid* sRef)
{
    keepOwnedOnly(sRef->getPolygonsList());
    keepOwnedOnly(sRef->getEdgesList());
    keepOwnedOnly(sRef->getVerticesList());
}

void _PolyhedralBoundedSolidSplitter::releaseIntermediate(
    PolyhedralBoundedSolid* s,
    const java::ArrayList<PolyhedralBoundedSolid*>& results)
{
    // The lists are cleared before any node is deleted: `clear` reads the
    // list owner of every element it detaches.
    java::ArrayList<_PolyhedralBoundedSolidFace*> faces;
    java::ArrayList<_PolyhedralBoundedSolidEdge*> edges;
    java::ArrayList<_PolyhedralBoundedSolidVertex*> vertices;
    int i;
    int k;

    // A node that a result lists (live or retired by an Euler operator) is
    // not released with `s`
    for ( k = 0; k < results.size(); k++ ) {
        s->unlistNodesOwnedBy(results.get(k));
    }
    for ( i = 0; i < s->getPolygonsList().size(); i++ ) {
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidFace* fRef = s->getPolygonsList().get(i);
        bool kept = false;
        for ( k = 0; k < results.size(); k++ ) {
            if ( fRef->getListOwner() == &results.get(k)->getPolygonsList() ) {
                kept = true;
            }
        }
        if ( !kept ) {
            faces.add(fRef);
        }
    }
    for ( i = 0; i < s->getEdgesList().size(); i++ ) {
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidEdge* eRef = s->getEdgesList().get(i);
        bool kept = false;
        for ( k = 0; k < results.size(); k++ ) {
            if ( eRef->getListOwner() == &results.get(k)->getEdgesList() ) {
                kept = true;
            }
        }
        if ( !kept ) {
            edges.add(eRef);
        }
    }
    for ( i = 0; i < s->getVerticesList().size(); i++ ) {
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidVertex* vRef = s->getVerticesList().get(i);
        bool kept = false;
        for ( k = 0; k < results.size(); k++ ) {
            if ( vRef->getListOwner() == &results.get(k)->getVerticesList() ) {
                kept = true;
            }
        }
        if ( !kept ) {
            vertices.add(vRef);
        }
    }
    s->getPolygonsList().clear();
    s->getEdgesList().clear();
    s->getVerticesList().clear();
    for ( i = 0; i < faces.size(); i++ ) {
        delete faces.get(i);
    }
    for ( i = 0; i < edges.size(); i++ ) {
        delete edges.get(i);
    }
    for ( i = 0; i < vertices.size(); i++ ) {
        delete vertices.get(i);
    }
    delete s;
}

void _PolyhedralBoundedSolidSplitter::releaseAfterFailure(_SplitContext& ctx,
    PolyhedralBoundedSolid* work)
{
    // The solids that can hold nodes of the working copy, each one once
    java::ArrayList<PolyhedralBoundedSolid*> results;
    bool aboveIsShell = ctx.shellsAbove.contains(ctx.above);
    bool belowIsShell = ctx.shellsBelow.contains(ctx.below);
    int i;

    results.addAll(ctx.shellsAbove);
    results.addAll(ctx.shellsBelow);
    if ( ctx.above != nullptr && !aboveIsShell ) {
        results.add(ctx.above);
    }
    if ( ctx.below != nullptr && !belowIsShell ) {
        results.add(ctx.below);
    }
    releaseIntermediate(work, results);
    if ( ctx.above != nullptr && ctx.below != nullptr ) {
        // A cut that did not end can leave a node listed in both pieces
        ctx.below->unlistNodesOwnedBy(ctx.above);
    }
    if ( ctx.above != nullptr && !aboveIsShell ) {
        releaseIntermediate(ctx.above, ctx.shellsAbove);
    }
    if ( ctx.below != nullptr && !belowIsShell ) {
        releaseIntermediate(ctx.below, ctx.shellsBelow);
    }
    ctx.above = nullptr;
    ctx.below = nullptr;
    for ( i = 0; i < ctx.shellsAbove.size(); i++ ) {
        delete ctx.shellsAbove.get(i);
    }
    ctx.shellsAbove.clear();
    for ( i = 0; i < ctx.shellsBelow.size(); i++ ) {
        delete ctx.shellsBelow.get(i);
    }
    ctx.shellsBelow.clear();
}

void _PolyhedralBoundedSolidSplitter::split(
    PolyhedralBoundedSolid* inSolidRef,
    const InfinitePlane& inSplittingPlane,
    java::ArrayList<PolyhedralBoundedSolid*>& outSolidsAbove,
    java::ArrayList<PolyhedralBoundedSolid*>& outSolidsBelow)
{
    PolyhedralBoundedSolidStatistics::recordSplitCall();
    int aboveBefore = outSolidsAbove.size();
    int belowBefore = outSolidsBelow.size();
    _SplitContext ctx;
    /// OWN: working copy of the solid; deleted here through `releaseIntermediate` or
    /// `releaseAfterFailure`.
    PolyhedralBoundedSolid* work;

    //-----------------------------------------------------------------
    PolyhedralBoundedSolidNumericPolicy::ToleranceContext context =
        PolyhedralBoundedSolidNumericPolicy::forSolid(inSolidRef);
    setNumericContext(&context);

    PolyhedralBoundedSolidValidationEngine::validateIntermediate(inSolidRef, false);
    work = nullptr;
    if ( straddles(inSolidRef, inSplittingPlane) ) {
        work = PolyhedralBoundedSolidStructuralCopy::copy(inSolidRef);
        try {
            splitGenerate(ctx, work, inSplittingPlane);
            splitClassify(ctx, work, inSplittingPlane);
        }
        catch ( ... ) {
            releaseAfterFailure(ctx, work);
            throw;
        }
    }

    if ( ctx.sone.size() <= 0 ) {
        PolyhedralBoundedSolidStatistics::recordSplitNoNullEdgesCase();
        if ( sideOf(inSolidRef, inSplittingPlane) < 0 ) {
            outSolidsAbove.add(new PolyhedralBoundedSolid());
            outSolidsBelow.add(
                PolyhedralBoundedSolidStructuralCopy::copy(inSolidRef));
        }
        else {
            outSolidsAbove.add(
                PolyhedralBoundedSolidStructuralCopy::copy(inSolidRef));
            outSolidsBelow.add(new PolyhedralBoundedSolid());
        }
    }
    else {
        try {
            splitConnect(ctx);
            splitFinish(ctx, work, inSplittingPlane, outSolidsAbove,
                outSolidsBelow);
        }
        catch ( ... ) {
            releaseAfterFailure(ctx, work);
            throw;
        }
    }
    PolyhedralBoundedSolidStatistics::recordSplitProducedSolids(
        outSolidsAbove.size() - aboveBefore,
        outSolidsBelow.size() - belowBefore);
    if ( work != nullptr ) {
        java::ArrayList<PolyhedralBoundedSolid*> results;
        int i;
        for ( i = aboveBefore; i < outSolidsAbove.size(); i++ ) {
            results.add(outSolidsAbove.get(i));
        }
        for ( i = belowBefore; i < outSolidsBelow.size(); i++ ) {
            results.add(outSolidsBelow.get(i));
        }
        releaseIntermediate(work, results);
    }
}
