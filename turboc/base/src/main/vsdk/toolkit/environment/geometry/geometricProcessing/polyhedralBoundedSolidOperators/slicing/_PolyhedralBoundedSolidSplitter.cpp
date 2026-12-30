#include <math.h>
#include <stdio.h>
#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/statistics/PolyhedralBoundedSolidStatistics.h"
#include "vsdk/toolkit/environment/geometry/Geometry.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/slicing/_PolyhedralBoundedSolidSplitter.h"
#include "vsdk/toolkit/environment/geometry/surface/InfinitePlane.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidEulerOperators.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidValidationEngine.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.h"
#include "java/util/Collections.h"
#include "java/util/Comparator.h"
#include "java/util/TreeMap.txx"
#include "java/util/TreeSet.txx"
#include "java/lang/Double.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/_PolyhedralBoundedSolidVertexNeighborhood.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidNumericPolicy.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidStructuralCopy.h"


/** Order of `_PolyhedralBoundedSolidSplitterNullEdge::compareTo` */
class SplitterNullEdgeOrder :
    public Comparator<_PolyhedralBoundedSolidSplitterNullEdge> {
public:
    int compare(const _PolyhedralBoundedSolidSplitterNullEdge& a,
        const _PolyhedralBoundedSolidSplitterNullEdge& b) const
    {
        return a.compareTo(b);
    }
};

/**
A vertex position labelled with its shell, as the `double[]` entries
{x, y, z, shell} of `hasTouchingShells` in Java.
*/
class _SplitterShellPoint {
private:
    double x;
    double y;
    double z;
    double shell;

public:
    // Only used by ArrayList
    _SplitterShellPoint() : x(0.0), y(0.0), z(0.0), shell(0.0) {}
    _SplitterShellPoint(double x, double y, double z, double shell) :
        x(x), y(y), z(z), shell(shell) {}

    double getX() const { return x; }
    double getY() const { return y; }
    double getZ() const { return z; }
    double getShell() const { return shell; }
};

/** As Java `(u, w) -> Double.compare(u[0], w[0])` */
class SplitterShellPointOrder : public Comparator<_SplitterShellPoint> {
public:
    int compare(const _SplitterShellPoint& u,
        const _SplitterShellPoint& w) const
    {
        return Double::compare(u.getX(), w.getX());
    }
};

//= _PolyhedralBoundedSolidSplitterSectorClassification ===================

_PolyhedralBoundedSolidSplitterSectorClassification::
_PolyhedralBoundedSolidSplitterSectorClassification()
    : _PolyhedralBoundedSolidSectorClassification()
{
}

_PolyhedralBoundedSolidSplitterSectorClassification::
_PolyhedralBoundedSolidSplitterSectorClassification(
    const _PolyhedralBoundedSolidSectorClassification& other)
    : _PolyhedralBoundedSolidSectorClassification(other)
{
}

String _PolyhedralBoundedSolidSplitterSectorClassification::toString() const
{
    String msg = "{";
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
    return String(msg.c_str());
}

//= _PolyhedralBoundedSolidSplitterNullEdge ===============================

_PolyhedralBoundedSolidSplitterNullEdge::_PolyhedralBoundedSolidSplitterNullEdge()
    : numericContext(PolyhedralBoundedSolidNumericPolicy::defaultContext()),
      eRef(NULL)
{
}

_PolyhedralBoundedSolidSplitterNullEdge::_PolyhedralBoundedSolidSplitterNullEdge(
    _PolyhedralBoundedSolidEdge* eRef,
    const PolyhedralBoundedSolidNumericPolicy::ToleranceContext* contextRef)
    : numericContext(PolyhedralBoundedSolidNumericPolicy::defaultContext()),
      eRef(eRef)
{
    if ( contextRef != NULL ) {
        numericContext = *contextRef;
    }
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

// C++ port note: a top level class, named in _PolyhedralBoundedSolidSplitter by a typedef. Turbo C++ 3.0
// rejects a nested class defined outside its enclosing class.
class _PBSSplitContext {
private:
    /**
    Variable `soov` ("set of ON-vertices") from program [MANT1988].14.1.
    */
    /// ARENA: vertices of the working copy of `split`; deleted with that solid.
    ArrayList<_PolyhedralBoundedSolidVertex*> soov;

    /**
    Variable `sone` ("set of null edges") from program [MANT1988].14.1.
    */
    ArrayList<_PolyhedralBoundedSolidSplitterNullEdge> sone;

    /**
    Variable `sonf` ("set of null faces") from program [MANT1988].14.1.
    */
    /// ARENA: faces of the working copy of `split`; deleted with that solid.
    ArrayList<_PolyhedralBoundedSolidFace*> sonf;

    /// ARENA: faces of the working copy of `split`; deleted with that solid.
    ArrayList<_PolyhedralBoundedSolidFace*> facesToFixAbove;
    /// ARENA: faces of the working copy of `split`; deleted with that solid.
    ArrayList<_PolyhedralBoundedSolidFace*> facesToFixBelow;

    /**
    Variable `ends` from program [MANT1988].14.9.
    */
    /// ARENA: half-edges of the working copy of `split`; deleted with that solid.
    ArrayList<_PolyhedralBoundedSolidHalfEdge*> ends;
    /// ARENA: half-edges of the working copy of `split`; deleted with that solid.
    ArrayList<_PolyhedralBoundedSolidHalfEdge*> tieds;

    /**
    Null edges created by lmev(he, he) (struts): both halves lie in the
    same face. Their halves are paired by geometry in `splitConnect`.
    C++ port note: Java uses an identity set.
    */
    /// ARENA: edges of the working copy of the solid being split; deleted with that solid.
    TreeSet<_PolyhedralBoundedSolidEdge*> struts;

    /**
    C++ port note: the two pieces and the solids of their shells while
    `splitFinish` builds them. A piece can be the only element of its
    shells. When a phase throws, `releaseAfterFailure` deletes them.
    */
    /// OWN: null once `splitFinish` gives it to the output list or releases it.
    PolyhedralBoundedSolid* above;
    /// OWN: null once `splitFinish` gives it to the output list or releases it.
    PolyhedralBoundedSolid* below;
    /// OWN: elements passed to the output list of `splitFinish`, which empties this one.
    ArrayList<PolyhedralBoundedSolid*> shellsAbove;
    /// OWN: elements passed to the output list of `splitFinish`, which empties this one.
    ArrayList<PolyhedralBoundedSolid*> shellsBelow;

public:
    _PBSSplitContext() : above(NULL), below(NULL) {}

    ArrayList<_PolyhedralBoundedSolidVertex*>& getSoov() { return soov; }
    ArrayList<_PolyhedralBoundedSolidSplitterNullEdge>& getSone() { return sone; }
    ArrayList<_PolyhedralBoundedSolidFace*>& getSonf() { return sonf; }
    ArrayList<_PolyhedralBoundedSolidFace*>& getFacesToFixAbove() { return facesToFixAbove; }
    ArrayList<_PolyhedralBoundedSolidFace*>& getFacesToFixBelow() { return facesToFixBelow; }
    ArrayList<_PolyhedralBoundedSolidHalfEdge*>& getEnds() { return ends; }
    ArrayList<_PolyhedralBoundedSolidHalfEdge*>& getTieds() { return tieds; }
    TreeSet<_PolyhedralBoundedSolidEdge*>& getStruts() { return struts; }
    /// BORROW (return): attribute `above`; the phases of the split pass it on or release it.
    PolyhedralBoundedSolid* getAbove() const { return above; }
    /// OWN: `value`: kept in attribute `above`; the previous one must be passed on or released.
    void setAbove(PolyhedralBoundedSolid* value) { above = value; }
    /// BORROW (return): attribute `below`; the phases of the split pass it on or release it.
    PolyhedralBoundedSolid* getBelow() const { return below; }
    /// OWN: `value`: kept in attribute `below`; the previous one must be passed on or released.
    void setBelow(PolyhedralBoundedSolid* value) { below = value; }
    ArrayList<PolyhedralBoundedSolid*>& getShellsAbove() { return shellsAbove; }
    ArrayList<PolyhedralBoundedSolid*>& getShellsBelow() { return shellsBelow; }
private:
    // Not copyable: declared and not defined
    _PBSSplitContext(const _PBSSplitContext&);
    _PBSSplitContext& operator=(const _PBSSplitContext&);
};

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
    long i;

    for ( i = 0; i < ctx.getSoov().size(); i++ ) {
        if ( ctx.getSoov().get(i) == vRef ) {
            return;
        }
    }
    ctx.getSoov().add(vRef);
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
    long i;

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
`.isWide`, `.position` and `.situation`, as a debugging aid.

Sector convention. Entries follow the half-edges `he_k` leaving
`vtxRef`, with `he_(k+1) = mirror(he_k).next()`. Entry k classifies the
edge `e_k` of `he_k`. The face of `he_k` lies between `e_(k-1)` and
`e_k`, so a change of class between entries k-1 and k means the plane
crosses the face of `he_k`: the sector of entry k. A reflex face
corner gets an extra (wide) entry at its inward bisector, placed
BEFORE the entry of its half-edge, i.e. between `e_(k-1)` and `e_k`
where it geometrically belongs (problem [MANT1988].14.1). The same
convention is used by the set operator's vertex/face classifier.
*/
ArrayList<_PolyhedralBoundedSolidSplitterSectorClassification>
_PolyhedralBoundedSolidSplitter::getNeighborhood(
    _PolyhedralBoundedSolidVertex* vtxRef, const InfinitePlane& inSplittingPlane)
{
    ArrayList<_PolyhedralBoundedSolidSectorClassification> entries;
    ArrayList<SectorClassification> neighborSectorsInfo;
    long i;

    _PolyhedralBoundedSolidVertexNeighborhood::classify(vtxRef,
        inSplittingPlane, entries);
    for ( i = 0; i < entries.size(); i++ ) {
        neighborSectorsInfo.add(SectorClassification(entries.get(i)));
    }
    return neighborSectorsInfo;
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
    ArrayList<SectorClassification>& nbr,
    const InfinitePlane& inSplittingPlane)
{
    /// BORROW: result of `_PolyhedralBoundedSolidLoop::getParentFace`; valid in this function;
    /// never deleted here.
    _PolyhedralBoundedSolidFace* fRef;
    Vector3Dd c;
    double d;
    long i;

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

The two rules with equal neighbours are only right for a reflex
(concave) edge, where the solid lies on both sides of the plane and the
section is pinched at the edge. A convex edge with both neighbours on
one side merely touches the plane: reclassifying it to the other side
would insert a pair of null edges around a sector of zero width and
produce a two-vertex null face (found with the split fuzz, Stage E). A
convex touching edge therefore keeps the class of its neighbours.
*/
void _PolyhedralBoundedSolidSplitter::reclassifyOnEdges(
    ArrayList<SectorClassification>& nbr)
{
    int prev;
    int next;
    long i;
    long n = nbr.size();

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
BOOLEAN _PolyhedralBoundedSolidSplitter::isConvexEdge(
    _PolyhedralBoundedSolidHalfEdge* heRef)
{
    /// OWN: deleted in this function.
    InfinitePlane* pa;
    /// OWN: deleted in this function.
    InfinitePlane* pb;
    Vector3Dd t;
    double s;

    if ( heRef == NULL || heRef->getParentEdge() == NULL ) {
        return FALSE;
    }
    pa = heRef->getParentLoop()->getParentFace()->getContainingPlane();
    pb = heRef->mirrorHalfEdge()->getParentLoop()->getParentFace()->getContainingPlane();
    if ( pa == NULL || pb == NULL ) {
        delete pa;
        delete pb;
        return FALSE;
    }
    t = heRef->next()->getStartingVertex()->getPosition().subtract(
        heRef->getStartingVertex()->getPosition());
    if ( t.length() <= numericContext.unitVectorTolerance() ) {
        delete pa;
        delete pb;
        return FALSE;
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

The null edge is inserted in the sectors where the class changes:
the entry AFTER each BELOW/ABOVE and ABOVE/BELOW transition (the face
of that entry's half-edge is the one the plane crosses). Taking the
entry before the transition, as this code used to, puts the null edge
in the wrong face whenever the ON-vertex has more than two edges, so
no null edges could be joined and the whole solid was lost (defect
S-01, plane through a vertex).
*/
void _PolyhedralBoundedSolidSplitter::insertNullEdges(
    _SplitContext& ctx,
    ArrayList<SectorClassification>& nbr,
    PolyhedralBoundedSolid* inSolidRef, const InfinitePlane& /*inSplittingPlane*/)
{
    long start;
    long i;
    /// BORROW: result of `_PolyhedralBoundedSolidSectorClassification::getSector`, result of
    /// `_PolyhedralBoundedSolidHalfEdge::previous`; valid in this function; never deleted here.
    _PolyhedralBoundedSolidHalfEdge* headRef;
    /// BORROW: result of `_PolyhedralBoundedSolidSectorClassification::getSector`, result of
    /// `_PolyhedralBoundedSolidHalfEdge::previous`; valid in this function; never deleted here.
    _PolyhedralBoundedSolidHalfEdge* tailRef;
    long nnbr = nbr.size();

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
    while ( TRUE ) {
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
            ctx.getStruts().add(tailRef->previous()->getParentEdge());
        }
        ctx.getSone().add(_PolyhedralBoundedSolidSplitterNullEdge(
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

Earlier versions reversed the neighborhood when it had in-plane
edges, to compensate for taking the null-edge sectors one entry too
early. With the sector convention documented on `getNeighborhood` no
reversal is needed.
*/
void _PolyhedralBoundedSolidSplitter::splitClassify(_SplitContext& ctx,
    PolyhedralBoundedSolid* inSolidRef, const InfinitePlane& inSplittingPlane)
{
    long i;

    /// Following variable `nbr` from program [MANT1988].14.3.
    ArrayList<SectorClassification> nbr;

    for ( i = 0; i < ctx.getSoov().size(); i++ ) {
        nbr = getNeighborhood(ctx.getSoov().get(i), inSplittingPlane);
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
    long i;

    for ( i = 0; i < ctx.getEnds().size(); i++ ) {
        if ( neighbor(heRef, ctx.getEnds().get(i)) ) {
            retRef = ctx.getEnds().get(i);
            ctx.getEnds().remove((long)i);
            ctx.getTieds().add(retRef);
            return retRef;
        }
    }
    ctx.getEnds().add(heRef);
    return NULL;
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
        ctx.getSonf().add(heRef->getParentLoop()->getParentFace());
        PolyhedralBoundedSolidEulerOperators::lkemr(sRef, heRef->getParentEdge()->getRightHalf(),
            heRef->getParentEdge()->getLeftHalf());
    }
    else {
        PolyhedralBoundedSolidEulerOperators::lkef(sRef, heRef->getParentEdge()->getRightHalf(),
            heRef->getParentEdge()->getLeftHalf());
    }
}

BOOLEAN _PolyhedralBoundedSolidSplitter::isLoose(_SplitContext& ctx,
    _PolyhedralBoundedSolidHalfEdge* heRef)
{
    long i;

    for ( i = 0; i < ctx.getTieds().size(); i++ ) {
        if ( heRef == ctx.getTieds().get(i) ) return FALSE;
    }

    return TRUE;
}

/**
Following section [MANT1988].14.7.2. and program [MANT1988].14.9.
*/
void _PolyhedralBoundedSolidSplitter::splitConnect(_SplitContext& ctx)
{
    long i;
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
    ctx.getSone().sort(SplitterNullEdgeOrder());

    for ( i = 0; i < ctx.getSone().size(); i++ ) {
        nextedgeRef = ctx.getSone().get(i).getE();
        if ( ctx.getStruts().contains(nextedgeRef) ) {
            orientStrut(ctx, nextedgeRef);
        }
        h1Ref = canJoin(ctx, nextedgeRef->getRightHalf());
        if ( h1Ref != NULL ) {
            join(h1Ref, nextedgeRef->getRightHalf(), FALSE);
            ctx.getTieds().add(nextedgeRef->getRightHalf());
            if ( !isLoose(ctx, h1Ref->mirrorHalfEdge()) ) {
                cut(ctx, h1Ref);
            }
        }
        h2Ref = canJoin(ctx, nextedgeRef->getLeftHalf());
        if ( h2Ref != NULL ) {
            join(h2Ref, nextedgeRef->getLeftHalf(), FALSE);
            ctx.getTieds().add(nextedgeRef->getLeftHalf());
            if ( !isLoose(ctx, h2Ref->mirrorHalfEdge()) ) {
                cut(ctx, h2Ref);
            }
        }
        if ( h1Ref != NULL && h2Ref != NULL ) {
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
    _PolyhedralBoundedSolidHalfEdge* eRef = NULL;
    /// BORROW: `s1Ref`, `s2Ref`; valid in this function; never deleted here.
    _PolyhedralBoundedSolidHalfEdge* wantedRef;
    /// BORROW: result of `_PolyhedralBoundedSolidLoop::getParentFace`; valid in this function;
    /// never deleted here.
    _PolyhedralBoundedSolidFace* faceRef;
    /// OWN: deleted in this function.
    InfinitePlane* plane;
    Vector3Dd v;
    Vector3Dd a;
    Vector3Dd d;
    Vector3Dd n;
    long i;

    if ( strutRef->getRightHalf()->next() == strutRef->getLeftHalf() ) {
        s1Ref = strutRef->getRightHalf();
    }
    else {
        s1Ref = strutRef->getLeftHalf();
    }
    s2Ref = s1Ref->next();
    faceRef = s1Ref->getParentLoop()->getParentFace();
    for ( i = 0; i < ctx.getEnds().size(); i++ ) {
        if ( ctx.getEnds().get(i)->getParentLoop()->getParentFace() == faceRef ) {
            eRef = ctx.getEnds().get(i);
            break;
        }
    }
    if ( eRef == NULL ) {
        return;
    }
    plane = faceRef->getContainingPlane();
    if ( plane == NULL ) {
        return;
    }
    v = s1Ref->getStartingVertex()->getPosition();
    a = s2Ref->next()->next()->getStartingVertex()->getPosition().subtract(v);
    d = eRef->getStartingVertex()->getPosition().subtract(v);
    n = plane->getNormal();
    delete plane;
    if ( d.length() <= numericContext.unitVectorTolerance() ) {
        return;
    }
    if ( ccwAngle(a, d, n) > ccwAngle(a, d.multiply(-1.0), n) ) {
        wantedRef = s1Ref;
    }
    else {
        wantedRef = s2Ref;
    }
    BOOLEAN eIsRight = eRef == eRef->getParentEdge()->getRightHalf();
    BOOLEAN wantedIsRight = wantedRef == strutRef->getRightHalf();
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
    double angle = atan2(n.dotProduct(a.crossProduct(b)),
        a.dotProduct(b));
    if ( angle < 0.0 ) {
        return angle + 2.0 * M_PI;
    }
    return angle;
}

/**
Following section [MANT1988].14.8. and program [MANT1988].14.12.
*/
void _PolyhedralBoundedSolidSplitter::classify(_SplitContext& ctx,
                                               PolyhedralBoundedSolid* aboveRef,
                                               PolyhedralBoundedSolid* belowRef)
{
    long i;
    long half = ctx.getSonf().size()/2;

    for ( i = 0; i < half; i++ ) {
        movefac(ctx.getSonf().get(i), aboveRef);
        ctx.getFacesToFixAbove().add(ctx.getSonf().get(i));
        movefac(ctx.getSonf().get(i+half), belowRef);
        ctx.getFacesToFixBelow().add(ctx.getSonf().get(i+half));
    }
}

/**
A face `aRef` is "inside" other `bRef` (and should be an internal loop) if
all vertices from `bRef` are inside the polygon of `aRef`.

PRE: given faces are coplanar.
*/
BOOLEAN _PolyhedralBoundedSolidSplitter::faceInsideFace(
    _PolyhedralBoundedSolidFace* aRef, _PolyhedralBoundedSolidFace* bRef)
{
    long i;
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
                return FALSE;
            }
            heRef = heRef->next();
        } while ( heRef != heStartRef );
    }
    return TRUE;
}

void _PolyhedralBoundedSolidSplitter::fixNullFaces(
    ArrayList<_PolyhedralBoundedSolidFace*>& l)
{
    if ( l.size() == 1 ) {
        l.remove(0L);
        return;
    }

    long i;
    long j;

    for ( i = 0; i < l.size(); i++ ) {
        for ( j = 0; j < l.size(); j++ ) {
            if ( i == j ) continue;
            if ( faceInsideFace(l.get(j), l.get(i)) ) {
                PolyhedralBoundedSolidEulerOperators::lkfmrh(
                    l.get(i)->getParentSolid(), l.get(i), l.get(j));
                l.remove((long)j);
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
construction, so each piece is put in the list of the side its
vertices lie on (it used to be the opposite one for every plane).
*/
void _PolyhedralBoundedSolidSplitter::splitFinish(_SplitContext& ctx,
    PolyhedralBoundedSolid* inSolidRef,
    const InfinitePlane& inSplittingPlane,
    ArrayList<PolyhedralBoundedSolid*>& outSolidsAbove,
    ArrayList<PolyhedralBoundedSolid*>& outSolidsBelow)
{
    long i;
    long firstHalfSize;
    /// ARENA: new face of the solid's `polygonsList`; deleted with the solid.
    _PolyhedralBoundedSolidFace* newfaceRef;

    firstHalfSize = ctx.getSonf().size();
    for ( i = 0; i < firstHalfSize; i++ ) {
        newfaceRef = PolyhedralBoundedSolidEulerOperators::lmfkrh(inSolidRef,
            ctx.getSonf().get(i)->getBoundariesList().get(1),
            inSolidRef->getMaxFaceId()+1);
        ctx.getSonf().add(newfaceRef);
    }
    ctx.setAbove(new PolyhedralBoundedSolid());
    ctx.setBelow(new PolyhedralBoundedSolid());
    classify(ctx, ctx.getAbove(), ctx.getBelow());
    forgetMovedNodes(inSolidRef);
    fixNullFaces(ctx.getFacesToFixAbove());
    fixNullFaces(ctx.getFacesToFixBelow());
    cleanup(ctx.getAbove());
    resolvePinchedLoops(ctx.getAbove());
    PolyhedralBoundedSolidValidationEngine::validateIntermediate(ctx.getAbove(), FALSE);
    cleanup(ctx.getBelow());
    resolvePinchedLoops(ctx.getBelow());
    PolyhedralBoundedSolidValidationEngine::validateIntermediate(ctx.getBelow(), FALSE);
    if ( sideOf(ctx.getAbove(), inSplittingPlane) < 0 ||
         sideOf(ctx.getBelow(), inSplittingPlane) > 0 ) {
        /// OWN: moved to `ctx.below`.
        PolyhedralBoundedSolid* swap = ctx.getAbove();
        ctx.setAbove(ctx.getBelow());
        ctx.setBelow(swap);
    }
    separateShells(ctx.getAbove(), ctx.getShellsAbove());
    separateShells(ctx.getBelow(), ctx.getShellsBelow());

    // Nothing throws from here on: the shells pass to the caller
    if ( !ctx.getShellsAbove().contains(ctx.getAbove()) ) {
        releaseIntermediate(ctx.getAbove(), ctx.getShellsAbove());
    }
    ctx.setAbove(NULL);
    if ( !ctx.getShellsBelow().contains(ctx.getBelow()) ) {
        releaseIntermediate(ctx.getBelow(), ctx.getShellsBelow());
    }
    ctx.setBelow(NULL);
    outSolidsAbove.addAll(ctx.getShellsAbove());
    ctx.getShellsAbove().clear();
    outSolidsBelow.addAll(ctx.getShellsBelow());
    ctx.getShellsBelow().clear();
}

/**
A plane through a reflex vertex can cut a section made of two regions
that touch at that vertex. Connect then closes both regions in one
loop that passes twice through the contact point, and the section face
is self-touching. Two forms appear, and each is resolved with Euler
operators so that every face loop is simple:

  - The loop passes twice through the same vertex: the piece
    is two regions joined only at that vertex. `lmev` splits the
    vertex between the two half-edges (the new edge, of zero length, is a
    bridge of the loop), `lkemr` removes the bridge leaving two
    rings, and `lmfkrh` makes the second ring a face of its own. The
    two regions become shells that touch at a vertex position, which
    `separateShells` returns as separate solids ([MANT1988] Sec.
    14.5.1).
  - The loop passes through two distinct vertices at the same
    position: the piece is one manifold solid whose section has two faces
    sharing that point. `lmef` splits the face with a zero-length
    edge between them and `lkev` merges the two vertices.
*/
void _PolyhedralBoundedSolidSplitter::resolvePinchedLoops(
    PolyhedralBoundedSolid* pieceRef)
{
    BOOLEAN changed = TRUE;
    long f;
    long l;

    while ( changed ) {
        changed = FALSE;
        for ( f = 0; f < pieceRef->getPolygonsList().size() && !changed;
              f++ ) {
            /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted
            /// here.
            _PolyhedralBoundedSolidFace* faceRef =
                pieceRef->getPolygonsList().get(f);
            for ( l = 0; l < faceRef->getBoundariesList().size() && !changed;
                  l++ ) {
                changed = resolveOnePinch(pieceRef,
                    faceRef->getBoundariesList().get(l));
            }
        }
    }
}

BOOLEAN _PolyhedralBoundedSolidSplitter::resolveOnePinch(
    PolyhedralBoundedSolid* pieceRef, _PolyhedralBoundedSolidLoop* loopRef)
{
    long n = loopRef->getHalfEdgesList().size();
    long a;
    long b;

    if ( n < 4 ) {
        return FALSE;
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
                return TRUE;
            }
            if ( PolyhedralBoundedSolidNumericPolicy::pointsCoincident(
                     vaRef->getPosition(), vbRef->getPosition(), numericContext) ) {
                if ( PolyhedralBoundedSolidEulerOperators::lmef(pieceRef, haRef,
                         hbRef, pieceRef->getMaxFaceId() + 1) == NULL ) {
                    continue;
                }
                // lmef put the half-edge from vb before ha and the one
                // from va before hb; lkev keeps va.
                PolyhedralBoundedSolidEulerOperators::lkev(pieceRef,
                    haRef->previous(), hbRef->previous());
                return TRUE;
            }
        }
    }
    return FALSE;
}

/**
True when turning around the vertex of `fromRef` (mirror, then next,
as lmev does) reaches `toRef`.
*/
BOOLEAN _PolyhedralBoundedSolidSplitter::rotatesInto(
    _PolyhedralBoundedSolidHalfEdge* fromRef,
    _PolyhedralBoundedSolidHalfEdge* toRef)
{
    /// BORROW: parameter `fromRef`, result of `_PolyhedralBoundedSolidHalfEdge::next`; valid in
    /// this function; never deleted here.
    _PolyhedralBoundedSolidHalfEdge* heRef = fromRef;
    int steps;

    for ( steps = 0; steps < 1000; steps++ ) {
        if ( heRef == toRef ) {
            return TRUE;
        }
        /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::mirrorHalfEdge`; valid in this
        /// function; never deleted here.
        _PolyhedralBoundedSolidHalfEdge* mirrorRef = heRef->mirrorHalfEdge();
        if ( mirrorRef == NULL ) {
            return FALSE;
        }
        heRef = mirrorRef->next();
        if ( heRef == fromRef ) {
            return FALSE;
        }
    }
    return FALSE;
}

/**
The pieces on one side of the plane can be several shells. Disjoint
shells stay together in one solid, as program [MANT1988].14.12 leaves
them. Shells that touch at a vertex or along an edge (the non-manifold
situations [MANT1988] Sec. 14.5.1 resolves as disconnected models) are
returned as separate solids, so that every solid in the output lists is
a valid manifold B-Rep.

C++ port note: the shells are appended to `outShells` (Java returns a new
list); the caller releases the piece when it is not one of them.
*/
void _PolyhedralBoundedSolidSplitter::separateShells(PolyhedralBoundedSolid* pieceRef,
    ArrayList<PolyhedralBoundedSolid*>& outShells)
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
        PolyhedralBoundedSolidValidationEngine::validateIntermediate(shell, FALSE);
    }
}

/**
Labels the shells (connected components of the face/edge adjacency
graph) and reports whether two different shells have a vertex at the
same position. A split creates a vertex at every contact point, so
shells that touch always share a vertex position.
*/
BOOLEAN _PolyhedralBoundedSolidSplitter::hasTouchingShells(
    PolyhedralBoundedSolid* solidRef)
{
    TreeMap<_PolyhedralBoundedSolidFace*, int> shellOf;
    ArrayList<_PolyhedralBoundedSolidFace*> stack;
    ArrayList<_SplitterShellPoint> points;
    int shells = 0;
    long i;
    long j;
    long k;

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
            stack.remove((long)(stack.size() - 1));
            for ( j = 0; j < fRef->getBoundariesList().size(); j++ ) {
                /// BORROW: result of `CircularArrayList::get`; valid in this function; never
                /// deleted here.
                _PolyhedralBoundedSolidLoop* lRef = fRef->getBoundariesList().get(j);
                for ( k = 0; k < lRef->getHalfEdgesList().size(); k++ ) {
                    /// BORROW: result of `CircularArrayList::get`; valid in this function; never
                    /// deleted here.
                    _PolyhedralBoundedSolidHalfEdge* heRef =
                        lRef->getHalfEdgesList().get(k);
                    Vector3Dd p = heRef->getStartingVertex()->getPosition();
                    points.add(_SplitterShellPoint(p.x(), p.y(), p.z(),
                        (double)shells));
                    /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::mirrorHalfEdge`; valid
                    /// in this function; never deleted here.
                    _PolyhedralBoundedSolidHalfEdge* mRef = heRef->mirrorHalfEdge();
                    if ( mRef != NULL && mRef->getParentLoop() != NULL &&
                         mRef->getParentLoop()->getParentFace() != NULL &&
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
        return FALSE;
    }

    double tolerance = numericContext.bigEpsilon();
    points.sort(SplitterShellPointOrder());
    for ( i = 0; i < points.size(); i++ ) {
        const _SplitterShellPoint& u = points.get(i);
        for ( j = i + 1; j < points.size() &&
                  points.get(j).getX() - u.getX() <= tolerance; j++ ) {
            const _SplitterShellPoint& w = points.get(j);
            if ( u.getShell() != w.getShell() &&
                 fabs(u.getY() - w.getY()) <= tolerance &&
                 fabs(u.getZ() - w.getZ()) <= tolerance ) {
                return TRUE;
            }
        }
    }
    return FALSE;
}

void _PolyhedralBoundedSolidSplitter::updateMaximumIds(
    PolyhedralBoundedSolid* solidRef)
{
    int maxVertex = -1;
    int maxFace = -1;
    long i;

    for ( i = 0; i < solidRef->getVerticesList().size(); i++ ) {
        maxVertex = Math::max(maxVertex,
            solidRef->getVerticesList().get(i)->getId());
    }
    for ( i = 0; i < solidRef->getPolygonsList().size(); i++ ) {
        maxFace = Math::max(maxFace, solidRef->getPolygonsList().get(i)->getId());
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
BOOLEAN _PolyhedralBoundedSolidSplitter::straddles(
    PolyhedralBoundedSolid* solidRef, const InfinitePlane& plane)
{
    BOOLEAN above = FALSE;
    BOOLEAN below = FALSE;
    long i;

    for ( i = 0; i < solidRef->getVerticesList().size(); i++ ) {
        int side = compareToZero(plane.pointDistance(
            solidRef->getVerticesList().get(i)->getPosition()));
        if ( side > 0 ) {
            above = TRUE;
        }
        if ( side < 0 ) {
            below = TRUE;
        }
        if ( above && below ) {
            return TRUE;
        }
    }
    return FALSE;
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
    long i;

    for ( i = 0; i < pieceRef->getVerticesList().size(); i++ ) {
        double d = plane.pointDistance(
            pieceRef->getVerticesList().get(i)->getPosition());
        if ( fabs(d) > fabs(best) ) {
            best = d;
        }
    }
    return compareToZero(best);
}

/**
Removes from the lists of `s` the nodes another list holds now. `cleanup`
lists the edges and vertices of the moved faces in the two pieces without
unlisting them from the working copy; `resolvePinchedLoops` then deletes
some of them (lkev, lkemr), and `releaseIntermediate` of the working copy
would read them after that.
C++ port note: a macro and not a function template, for the legacy compilers.
*/
#define VSDK_KEEP_OWNED_ONLY(E) \
static void keepOwnedOnly(CircularArrayList<E*>& list) \
{ \
    ArrayList<E*> owned; \
    long i; \
    for ( i = 0; i < list.size(); i++ ) { \
        if ( list.get(i)->getListOwner() == &list ) { \
            owned.add(list.get(i)); \
        } \
    } \
    if ( owned.size() == list.size() ) { \
        return; \
    } \
    list.clear(); \
    for ( i = 0; i < owned.size(); i++ ) { \
        list.add(owned.get(i)); \
    } \
}

VSDK_KEEP_OWNED_ONLY(_PolyhedralBoundedSolidFace)
VSDK_KEEP_OWNED_ONLY(_PolyhedralBoundedSolidEdge)
VSDK_KEEP_OWNED_ONLY(_PolyhedralBoundedSolidVertex)

void _PolyhedralBoundedSolidSplitter::forgetMovedNodes(
    PolyhedralBoundedSolid* sRef)
{
    keepOwnedOnly(sRef->getPolygonsList());
    keepOwnedOnly(sRef->getEdgesList());
    keepOwnedOnly(sRef->getVerticesList());
}

void _PolyhedralBoundedSolidSplitter::releaseIntermediate(
    PolyhedralBoundedSolid* s,
    const ArrayList<PolyhedralBoundedSolid*>& results)
{
    // The lists are cleared before any node is deleted: `clear` reads the
    // list owner of every element it detaches.
    ArrayList<_PolyhedralBoundedSolidFace*> faces;
    ArrayList<_PolyhedralBoundedSolidEdge*> edges;
    ArrayList<_PolyhedralBoundedSolidVertex*> vertices;
    long i;
    long k;

    // A node that a result lists (live or retired by an Euler operator) is
    // not released with `s`
    for ( k = 0; k < results.size(); k++ ) {
        s->unlistNodesOwnedBy(results.get(k));
    }
    for ( i = 0; i < s->getPolygonsList().size(); i++ ) {
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidFace* fRef = s->getPolygonsList().get(i);
        BOOLEAN kept = FALSE;
        for ( k = 0; k < results.size(); k++ ) {
            if ( fRef->getListOwner() == &results.get(k)->getPolygonsList() ) {
                kept = TRUE;
            }
        }
        if ( !kept ) {
            faces.add(fRef);
        }
    }
    for ( i = 0; i < s->getEdgesList().size(); i++ ) {
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidEdge* eRef = s->getEdgesList().get(i);
        BOOLEAN kept = FALSE;
        for ( k = 0; k < results.size(); k++ ) {
            if ( eRef->getListOwner() == &results.get(k)->getEdgesList() ) {
                kept = TRUE;
            }
        }
        if ( !kept ) {
            edges.add(eRef);
        }
    }
    for ( i = 0; i < s->getVerticesList().size(); i++ ) {
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidVertex* vRef = s->getVerticesList().get(i);
        BOOLEAN kept = FALSE;
        for ( k = 0; k < results.size(); k++ ) {
            if ( vRef->getListOwner() == &results.get(k)->getVerticesList() ) {
                kept = TRUE;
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
    ArrayList<PolyhedralBoundedSolid*> results;
    BOOLEAN aboveIsShell = ctx.getShellsAbove().contains(ctx.getAbove());
    BOOLEAN belowIsShell = ctx.getShellsBelow().contains(ctx.getBelow());
    long i;

    results.addAll(ctx.getShellsAbove());
    results.addAll(ctx.getShellsBelow());
    if ( ctx.getAbove() != NULL && !aboveIsShell ) {
        results.add(ctx.getAbove());
    }
    if ( ctx.getBelow() != NULL && !belowIsShell ) {
        results.add(ctx.getBelow());
    }
    releaseIntermediate(work, results);
    if ( ctx.getAbove() != NULL && ctx.getBelow() != NULL ) {
        // A cut that did not end can leave a node listed in both pieces
        ctx.getBelow()->unlistNodesOwnedBy(ctx.getAbove());
    }
    if ( ctx.getAbove() != NULL && !aboveIsShell ) {
        releaseIntermediate(ctx.getAbove(), ctx.getShellsAbove());
    }
    if ( ctx.getBelow() != NULL && !belowIsShell ) {
        releaseIntermediate(ctx.getBelow(), ctx.getShellsBelow());
    }
    ctx.setAbove(NULL);
    ctx.setBelow(NULL);
    for ( i = 0; i < ctx.getShellsAbove().size(); i++ ) {
        delete ctx.getShellsAbove().get(i);
    }
    ctx.getShellsAbove().clear();
    for ( i = 0; i < ctx.getShellsBelow().size(); i++ ) {
        delete ctx.getShellsBelow().get(i);
    }
    ctx.getShellsBelow().clear();
}

void _PolyhedralBoundedSolidSplitter::split(
    PolyhedralBoundedSolid* inSolidRef,
    const InfinitePlane& inSplittingPlane,
    ArrayList<PolyhedralBoundedSolid*>& outSolidsAbove,
    ArrayList<PolyhedralBoundedSolid*>& outSolidsBelow)
{
    PolyhedralBoundedSolidStatistics::recordSplitCall();
    int aboveBefore = (int)outSolidsAbove.size();
    int belowBefore = (int)outSolidsBelow.size();
    _SplitContext ctx;
    /// OWN: working copy of the solid; deleted here through `releaseIntermediate` or
    /// `releaseAfterFailure`.
    PolyhedralBoundedSolid* work;

    //-----------------------------------------------------------------
    PolyhedralBoundedSolidNumericPolicy::ToleranceContext context =
        PolyhedralBoundedSolidNumericPolicy::forSolid(inSolidRef);
    setNumericContext(&context);

    PolyhedralBoundedSolidValidationEngine::validateIntermediate(inSolidRef, FALSE);
    work = NULL;
    if ( straddles(inSolidRef, inSplittingPlane) ) {
        work = PolyhedralBoundedSolidStructuralCopy::copy(inSolidRef);
#ifndef VSDK_WITHOUT_EXCEPTIONS
        try {
#endif
            splitGenerate(ctx, work, inSplittingPlane);
            splitClassify(ctx, work, inSplittingPlane);
#ifndef VSDK_WITHOUT_EXCEPTIONS
        }
        catch ( ... ) {
            releaseAfterFailure(ctx, work);
            throw;
        }
#endif
    }

    if ( ctx.getSone().size() <= 0 ) {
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
#ifndef VSDK_WITHOUT_EXCEPTIONS
        try {
#endif
            splitConnect(ctx);
            splitFinish(ctx, work, inSplittingPlane, outSolidsAbove,
                outSolidsBelow);
#ifndef VSDK_WITHOUT_EXCEPTIONS
        }
        catch ( ... ) {
            releaseAfterFailure(ctx, work);
            throw;
        }
#endif
    }
    PolyhedralBoundedSolidStatistics::recordSplitProducedSolids(
        (int)outSolidsAbove.size() - aboveBefore,
        (int)outSolidsBelow.size() - belowBefore);
    if ( work != NULL ) {
        ArrayList<PolyhedralBoundedSolid*> results;
        long i;
        for ( i = aboveBefore; i < outSolidsAbove.size(); i++ ) {
            results.add(outSolidsAbove.get(i));
        }
        for ( i = belowBefore; i < outSolidsBelow.size(); i++ ) {
            results.add(outSolidsBelow.get(i));
        }
        releaseIntermediate(work, results);
    }
}
