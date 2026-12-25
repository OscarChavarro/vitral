//= References:                                                             =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =

package vsdk.toolkit.environment.geometry.geometricProcessing.polyhedralBoundedSolidOperators;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidEulerOperators;

// Java classes
import java.util.ArrayList;
import java.util.Collections;

// VitralSDK classes
import java.util.List;
import vsdk.toolkit.common.statistics.PolyhedralBoundedSolidStatistics;
import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.Geometry;
import vsdk.toolkit.environment.geometry.surface.InfinitePlane;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolid;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidNumericPolicy;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidStructuralCopy;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidValidationEngine;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidFace;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidLoop;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidEdge;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidHalfEdge;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidVertex;

/**
This class is used to store vertex / halfedge neigborhood information, as presented
in section [MANT1988].14.5, and program [MANT1988].14.3.
*/
class _PolyhedralBoundedSolidSplitterSectorClassification
    extends _PolyhedralBoundedSolidSectorClassification
{

    @Override
    public String toString()
    {
        String msg = "{";
        msg = msg + getSector();
        switch ( getClassification() ) {
          case ABOVE: msg = msg + " ABOVE"; break;
          case BELOW: msg = msg + " BELOW"; break;
          case ON: msg = msg + " ON"; break;
          default: msg = msg + "<INVALID!>"; break;
        }
        if ( isWide() ) {
            msg = msg + " (W) ";
        }
        //msg = msg + ", pos: " + position;

        switch ( getSituation() ) {
          case COPLANAR_FACE: msg = msg + "<COPLANAR_FACE>"; break;
          case INPLANE_EDGE: msg = msg + "<INPLANE_EDGE>"; break;
          case CROSSING_EDGE: msg = msg + "<CROSSING_EDGE>"; break;
          default: msg = msg + "<UNDEFINED>"; break;
        }

        msg = msg + "}";
        return msg;
    }
}

/**
Class `_PolyhedralBoundedSolidSplitterNullEdge` plays a role of a decorator
design patern for class `_PolyhedralBoundedSolidEdge`, and adds sort-ability.
*/
class _PolyhedralBoundedSolidSplitterNullEdge extends _PolyhedralBoundedSolidOperator implements Comparable <_PolyhedralBoundedSolidSplitterNullEdge>
{
    private final PolyhedralBoundedSolidNumericPolicy.ToleranceContext
        numericContext;

    private _PolyhedralBoundedSolidEdge e;

    public _PolyhedralBoundedSolidSplitterNullEdge(_PolyhedralBoundedSolidEdge e,
        PolyhedralBoundedSolidNumericPolicy.ToleranceContext numericContext)
    {
        this.e = e;
        this.numericContext = numericContext == null ?
            PolyhedralBoundedSolidNumericPolicy.defaultContext() :
            numericContext;
    }

    @Override
    public int compareTo(_PolyhedralBoundedSolidSplitterNullEdge other)
    {
        Vector3Dd a;
        Vector3Dd b;

        a = this.e.getRightHalf().getStartingVertex().getPosition();
        b = other.e.getRightHalf().getStartingVertex().getPosition();

        if ( PolyhedralBoundedSolidNumericPolicy
            .compare(a.x(), b.x(), numericContext.bigEpsilon()) != 0 ) {
            if ( a.x() < b.x() ) {
                return -1;
            }
            return 1;
        }
        else {
            if ( PolyhedralBoundedSolidNumericPolicy
                .compare(a.y(), b.y(), numericContext.bigEpsilon()) != 0 ) {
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

    public _PolyhedralBoundedSolidEdge getE()
    {
        return e;
    }
}

/**
This is a utility class containing operations for implementing the boundary
representation split methods over winged-edge data structures, as presented
at chapter [MANT1988].14.

This class offers just one public method, which is supposed to be called
from GeometricModeler class.
*/
public class _PolyhedralBoundedSolidSplitter extends _PolyhedralBoundedSolidOperator
{
    private static int compareToZero(double value)
    {
        return PolyhedralBoundedSolidNumericPolicy.compareToZero(value,
            numericContext);
    }

    /**
    Working state of one split call. The global variables of program
    [MANT1988].14.1 live here instead of in static fields, so that split is
    reentrant and leaves nothing behind (Fable5.2Analysis.md Stage E).
    */
    private static final class _SplitContext
    {
        /**
        Variable `soov` ("set of ON-vertices") from program [MANT1988].14.1.
        */
        final ArrayList<_PolyhedralBoundedSolidVertex> soov =
            new ArrayList<>();

        /**
        Variable `sone` ("set of null edges") from program [MANT1988].14.1.
        */
        final ArrayList<_PolyhedralBoundedSolidSplitterNullEdge> sone =
            new ArrayList<>();

        /**
        Variable `sonf` ("set of null faces") from program [MANT1988].14.1.
        */
        final ArrayList<_PolyhedralBoundedSolidFace> sonf = new ArrayList<>();

        final ArrayList<_PolyhedralBoundedSolidFace> facesToFixAbove =
            new ArrayList<>();
        final ArrayList<_PolyhedralBoundedSolidFace> facesToFixBelow =
            new ArrayList<>();

        /**
        Variable `ends` from program [MANT1988].14.9.
        */
        final ArrayList<_PolyhedralBoundedSolidHalfEdge> ends =
            new ArrayList<>();
        final ArrayList<_PolyhedralBoundedSolidHalfEdge> tieds =
            new ArrayList<>();

        /**
        Null edges created by lmev(he, he) (struts): both halves lie in the
        same face. Their halves are paired by geometry in `splitConnect`.
        */
        final java.util.Set<_PolyhedralBoundedSolidEdge> struts =
            java.util.Collections.newSetFromMap(
                new java.util.IdentityHashMap<>());
    }

    /**
    Implements function `addsoov` from section [MANT1988].14.4. and program
    [MANT1988].14.2.
    */
    private static void addsoov(_SplitContext ctx,
        _PolyhedralBoundedSolidVertex v)
    {
        int i;

        for ( i = 0; i < ctx.soov.size(); i++ ) {
            if ( ctx.soov.get(i) == v ) {
                return;
            }
        }
        ctx.soov.add(v);
    }

    /**
    Implements solid splitting reduction step as indicated on sections
    [MANT1988].14.2.1 and [MANT1988].14.4 and program [MANT1988].14.2.

    This method is responsible for generating the set of coplanar
    vertices of `inSolid` (with respect to `inSplittingPlane`) and store
    them on `soov` for later usage.

    This method subdivides all edges of `inSolid` that intersects
    `inSplittingPlane` at their intersection points.
    */
    private static void splitGenerate(_SplitContext ctx,
                                      PolyhedralBoundedSolid inSolid,
                                      InfinitePlane inSplittingPlane)
    {
        _PolyhedralBoundedSolidEdge e;
        _PolyhedralBoundedSolidHalfEdge he;
        _PolyhedralBoundedSolidVertex v1;
        _PolyhedralBoundedSolidVertex v2;
        Vector3Dd p;
        double d1;
        double d2;
        double t;
        int s1;
        int s2;
        int i;

        for ( i = 0; i < inSolid.getEdgesList().size(); i++ ) {
            e = inSolid.getEdgesList().get(i);
            v1 = e.getRightHalf().getStartingVertex();
            v2 = e.getLeftHalf().getStartingVertex();
            d1 = inSplittingPlane.pointDistance(v1.getPosition());
            d2 = inSplittingPlane.pointDistance(v2.getPosition());
            s1 = compareToZero(d1);
            s2 = compareToZero(d2);
            if ( (s1 == -1 && s2 == 1) || (s1 == 1 && s2 == -1) ) {
                t = d1 / (d1 - d2);
                p = v1.getPosition().add((v2.getPosition().subtract(v1.getPosition())).multiply(t));
                he = e.getLeftHalf().next();
                PolyhedralBoundedSolidEulerOperators.lmev(inSolid, e.getRightHalf(), he, inSolid.getMaxVertexId()+1, p);
                addsoov(ctx, he.previous().getStartingVertex());
            }
            else {
                if ( s1 == 0 ) {
                    addsoov(ctx, v1);
                }
                if ( s2 == 0 ) {
                    addsoov(ctx, v2);
                }
            }
        }

    }

    /**
    Current method is the first step for the initial classification of vertex
    neighborhood for `vtx`, as indicated on section [MANT1988].14.5.2. and
    program [MANT1988].14.4.

    Vitral SDK's implementation of this procedure extends the original from
    [MANT1988] by adding extra information flags to sector classifications
    `.wide`, `.position` and `.situation`, as a debugging aid.

    <p>Sector convention. Entries follow the half-edges `he_k` leaving
    `vtx`, with `he_(k+1) = mirror(he_k).next()`. Entry k classifies the
    edge `e_k` of `he_k`. The face of `he_k` lies between `e_(k-1)` and
    `e_k`, so a change of class between entries k-1 and k means the plane
    crosses the face of `he_k`: the sector of entry k. A reflex face
    corner gets an extra (wide) entry at its inward bisector, placed
    BEFORE the entry of its half-edge, i.e. between `e_(k-1)` and `e_k`
    where it geometrically belongs (problem [MANT1988].14.1). The same
    convention is used by the set operator's vertex/face classifier.</p>
    */
    private static ArrayList<_PolyhedralBoundedSolidSplitterSectorClassification> getNeighborhood(_PolyhedralBoundedSolidVertex vtx, InfinitePlane inSplittingPlane)
    {
        return _PolyhedralBoundedSolidVertexNeighborhood.classify(vtx,
            inSplittingPlane,
            _PolyhedralBoundedSolidSplitterSectorClassification::new);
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
    private static void reclassifyOnSectors(
        ArrayList<_PolyhedralBoundedSolidSplitterSectorClassification> nbr,
        InfinitePlane inSplittingPlane)
    {
        _PolyhedralBoundedSolidFace f;
        Vector3Dd c;
        double d;
        int i;
        _PolyhedralBoundedSolidSplitterSectorClassification l;

        for ( i = 0; i < nbr.size(); i++ ) {
            l = nbr.get(i);
            f = l.getSector().getParentLoop().getParentFace();
            c = f.getContainingPlane().getNormal().crossProduct(inSplittingPlane.getNormal());
            d = c.dotProduct(c);
            if ( compareToZero(d) == 0 ) {
                // Entering this means "faces are coplanar"
                d = f.getContainingPlane().getNormal().dotProduct(inSplittingPlane.getNormal());
                if ( compareToZero(d) == 1 ) {
                    l.setClassification(_PolyhedralBoundedSolidSplitterSectorClassification.BELOW);
                    l.setSituation(_PolyhedralBoundedSolidSplitterSectorClassification.COPLANAR_FACE);
                    nbr.get((i+nbr.size()-1)%nbr.size()).setClassification(_PolyhedralBoundedSolidSplitterSectorClassification.BELOW);
                }
                else {
                    l.setClassification(_PolyhedralBoundedSolidSplitterSectorClassification.ABOVE);
                    l.setSituation(_PolyhedralBoundedSolidSplitterSectorClassification.COPLANAR_FACE);
                    nbr.get((i+nbr.size()-1)%nbr.size()).setClassification(_PolyhedralBoundedSolidSplitterSectorClassification.ABOVE);
                }
            }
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

    <p>The two rules with equal neighbours are only right for a reflex
    (concave) edge, where the solid lies on both sides of the plane and the
    section is pinched at the edge. A convex edge with both neighbours on
    one side merely touches the plane: reclassifying it to the other side
    would insert a pair of null edges around a sector of zero width and
    produce a two-vertex null face (found with the split fuzz, Stage E). A
    convex touching edge therefore keeps the class of its neighbours.</p>
    */
    private static void reclassifyOnEdges(ArrayList<_PolyhedralBoundedSolidSplitterSectorClassification> nbr)
    {
        _PolyhedralBoundedSolidSplitterSectorClassification l;
        int prev;
        int next;
        int i;
        int n = nbr.size();

        for ( i = 0; i < n; i++ ) {
            l = nbr.get(i);
            if ( l.getClassification() != _PolyhedralBoundedSolidSplitterSectorClassification.ON ) {
                continue;
            }
            prev = nbr.get((n+i-1) % n).getClassification();
            next = nbr.get((i+1) % n).getClassification();
            if ( prev == next && !l.isWide() &&
                 isConvexEdge(l.getSector()) ) {
                l.setClassification(prev);
            }
            else if ( prev == _PolyhedralBoundedSolidSplitterSectorClassification.BELOW &&
                      next == _PolyhedralBoundedSolidSplitterSectorClassification.BELOW ) {
                l.setClassification(_PolyhedralBoundedSolidSplitterSectorClassification.ABOVE);
            }
            else {
                l.setClassification(_PolyhedralBoundedSolidSplitterSectorClassification.BELOW);
            }
        }
    }

    /**
    True when the edge of `he` is convex: with outward face normals `nA`
    (face of `he`) and `nB` (face of its mirror) and loops running
    counterclockwise about them, the edge is convex when
    (nA x nB) . t > 0, `t` being the direction of `he`. The test is local
    to the edge, so it holds for non-convex faces. Flat or undecidable
    edges report false, which keeps the [MANT1988] rule.
    */
    private static boolean isConvexEdge(_PolyhedralBoundedSolidHalfEdge he)
    {
        InfinitePlane pa;
        InfinitePlane pb;
        Vector3Dd t;
        double s;

        if ( he == null || he.getParentEdge() == null ) {
            return false;
        }
        pa = he.getParentLoop().getParentFace().getContainingPlane();
        pb = he.mirrorHalfEdge().getParentLoop().getParentFace().getContainingPlane();
        if ( pa == null || pb == null ) {
            return false;
        }
        t = he.next().getStartingVertex().getPosition().subtract(
            he.getStartingVertex().getPosition());
        if ( t.length() <= numericContext.unitVectorTolerance() ) {
            return false;
        }
        s = pa.getNormal().crossProduct(pb.getNormal())
            .dotProduct(t.normalized());
        return s > numericContext.unitVectorTolerance();
    }

    /**
    Following section [MANT1988].14,6,2 and program [MANT1988].14.7.
    Note, this code is horrible! YUCK! :P

    With respect to the original algorithm from [MANT1988], current
    implementation adds an extra check to ensure the orientation of the
    edges from below to above.

    <p>The null edge is inserted in the sectors where the class changes:
    the entry AFTER each BELOW/ABOVE and ABOVE/BELOW transition (the face
    of that entry's half-edge is the one the plane crosses). Taking the
    entry before the transition, as this code used to, puts the null edge
    in the wrong face whenever the ON-vertex has more than two edges, so
    no null edges could be joined and the whole solid was lost (defect
    S-01, plane through a vertex).</p>
    */
    private static void insertNullEdges(
        _SplitContext ctx,
        ArrayList<_PolyhedralBoundedSolidSplitterSectorClassification> nbr,
        PolyhedralBoundedSolid inSolid, InfinitePlane inSplittingPlane)
    {
        int start;
        int i;
        _PolyhedralBoundedSolidHalfEdge head;
        _PolyhedralBoundedSolidHalfEdge tail;
        _PolyhedralBoundedSolidSplitterSectorClassification n;
        int nnbr = nbr.size();

        if ( nnbr <= 0 ) return;
        n = nbr.get(0);

        //- Locate the head of an ABOVE-sequence --------------------------
        i = 0;
        while ( !( nbr.get(i).getClassification() == _PolyhedralBoundedSolidSplitterSectorClassification.BELOW &&
                   nbr.get( (i+1)%nnbr ).getClassification() == _PolyhedralBoundedSolidSplitterSectorClassification.ABOVE )  ) {
            i++;
            if ( i >= nnbr ) {
                return;
            }
        }
        start = i;
        head = nbr.get((i+1) % nnbr).getSector();

        //-----------------------------------------------------------------
        while ( true ) {
            //- Locate the final sector of the sequence ------------------
            while ( !( nbr.get(i).getClassification() == _PolyhedralBoundedSolidSplitterSectorClassification.ABOVE &&
                       nbr.get( (i+1)%nnbr ).getClassification() == _PolyhedralBoundedSolidSplitterSectorClassification.BELOW ) ) {
                i = (i+1) % nnbr;
            }
            tail = nbr.get((i+1) % nnbr).getSector();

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
            if ( tail.getStartingVertex() != head.getStartingVertex() ) {
                if ( tail.previous().getStartingVertex() == head.getStartingVertex() ) {
                    tail = tail.previous();
                }
                else if ( head.previous().getStartingVertex() ==
                          tail.getStartingVertex() ) {
                    head = head.previous();
                }
            }
            PolyhedralBoundedSolidEulerOperators.lmev(inSolid, tail, head,
                inSolid.getMaxVertexId()+1, head.getStartingVertex().getPosition());
            if ( head == tail ) {
                // A run made of one wide (bisector) entry only: the plane
                // enters and leaves the same reflex face corner at the
                // vertex. lmev(he, he) inserts a strut edge with both
                // halves in that face ([MANT1988] Sec. 14.6.2).
                ctx.struts.add(tail.previous().getParentEdge());
            }
            ctx.sone.add(new _PolyhedralBoundedSolidSplitterNullEdge(
                tail.previous().getParentEdge(), numericContext));

            //- Locate the start of the next sequence --------------------
            while ( !( nbr.get(i).getClassification() == _PolyhedralBoundedSolidSplitterSectorClassification.BELOW &&
                       nbr.get( (i+1) % nnbr ).getClassification() == _PolyhedralBoundedSolidSplitterSectorClassification.ABOVE ) ) {
                i = (i+1) % nnbr;
                if ( i == start ) {
                    return;
                }
            }
            // Program 14.7 starts every ABOVE run at its own head. This
            // code used to keep the head of the first run, so a vertex
            // with two runs got its second null edge in the wrong sector.
            head = nbr.get((i+1) % nnbr).getSector();
        }
    }

    /**
    Vertex neighborhood classifier, as presented in section [MANT1988].14.5,
    and program 14.3.

    <p>Earlier versions reversed the neighborhood when it had in-plane
    edges, to compensate for taking the null-edge sectors one entry too
    early. With the sector convention documented on `getNeighborhood` no
    reversal is needed.</p>
    */
    private static void splitClassify(_SplitContext ctx,
        PolyhedralBoundedSolid inSolid, InfinitePlane inSplittingPlane)
    {
        int i;

        /// Following variable `nbr` from program [MANT1988].14.3.
        ArrayList<_PolyhedralBoundedSolidSplitterSectorClassification> nbr;

        for ( i = 0; i < ctx.soov.size(); i++ ) {
            nbr = getNeighborhood(ctx.soov.get(i), inSplittingPlane);
            reclassifyOnSectors(nbr, inSplittingPlane);
            reclassifyOnEdges(nbr);
            insertNullEdges(ctx, nbr, inSolid, inSplittingPlane);
        }
    }

    /**
    Following section [MANT1988].14.7.2. and program [MANT1988].14.9.
    */
    private static _PolyhedralBoundedSolidHalfEdge
    canJoin(_SplitContext ctx, _PolyhedralBoundedSolidHalfEdge he)
    {
        _PolyhedralBoundedSolidHalfEdge ret;
        int i;

        for ( i = 0; i < ctx.ends.size(); i++ ) {
            if ( neighbor(he, ctx.ends.get(i)) ) {
                ret = ctx.ends.get(i);
                ctx.ends.remove(i);
                ctx.tieds.add(ret);
                return ret;
            }
        }
        ctx.ends.add(he);
        return null;
    }

    /**
    Following section [MANT1988].14.7.2. and program [MANT1988].14.10.
    */
    private static void cut(_SplitContext ctx,
        _PolyhedralBoundedSolidHalfEdge he)
    {
        PolyhedralBoundedSolid s;

        s = he.getParentLoop().getParentFace().getParentSolid();

        if ( he.getParentEdge().getRightHalf().getParentLoop() ==
             he.getParentEdge().getLeftHalf().getParentLoop() ) {
            ctx.sonf.add(he.getParentLoop().getParentFace());
            PolyhedralBoundedSolidEulerOperators.lkemr(s, he.getParentEdge().getRightHalf(), he.getParentEdge().getLeftHalf());
        }
        else {
            PolyhedralBoundedSolidEulerOperators.lkef(s, he.getParentEdge().getRightHalf(), he.getParentEdge().getLeftHalf());
        }
    }

    private static boolean isLoose(_SplitContext ctx,
        _PolyhedralBoundedSolidHalfEdge he)
    {
        int i;

        for ( i = 0; i < ctx.tieds.size(); i++ ) {
            if ( he == ctx.tieds.get(i) ) return false;
        }

        return true;
    }

    /**
    Following section [MANT1988].14.7.2. and program [MANT1988].14.9.
    */
    private static void splitConnect(_SplitContext ctx)
    {
        int i;
        _PolyhedralBoundedSolidEdge nextedge;
        _PolyhedralBoundedSolidHalfEdge h1;
        _PolyhedralBoundedSolidHalfEdge h2;

        Collections.sort(ctx.sone);

        for ( i = 0; i < ctx.sone.size(); i++ ) {
            nextedge = ctx.sone.get(i).getE();
            if ( ctx.struts.contains(nextedge) ) {
                orientStrut(ctx, nextedge);
            }
            h1 = canJoin(ctx, nextedge.getRightHalf());
            if ( h1 != null ) {
                join(h1, nextedge.getRightHalf(), false);
                ctx.tieds.add(nextedge.getRightHalf());
                if ( !isLoose(ctx, h1.mirrorHalfEdge()) ) {
                    cut(ctx, h1);
                }
            }
            h2 = canJoin(ctx, nextedge.getLeftHalf());
            if ( h2 != null ) {
                join(h2, nextedge.getLeftHalf(), false);
                ctx.tieds.add(nextedge.getLeftHalf());
                if ( !isLoose(ctx, h2.mirrorHalfEdge()) ) {
                    cut(ctx, h2);
                }
            }
            if ( h1 != null && h2 != null ) {
                cut(ctx, nextedge.getRightHalf());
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
    private static void orientStrut(_SplitContext ctx,
        _PolyhedralBoundedSolidEdge strut)
    {
        _PolyhedralBoundedSolidHalfEdge s1;
        _PolyhedralBoundedSolidHalfEdge s2;
        _PolyhedralBoundedSolidHalfEdge e = null;
        _PolyhedralBoundedSolidHalfEdge wanted;
        _PolyhedralBoundedSolidFace face;
        Vector3Dd v;
        Vector3Dd a;
        Vector3Dd d;
        Vector3Dd n;
        int i;

        s1 = strut.getRightHalf().next() == strut.getLeftHalf() ?
            strut.getRightHalf() : strut.getLeftHalf();
        s2 = s1.next();
        face = s1.getParentLoop().getParentFace();
        for ( i = 0; i < ctx.ends.size(); i++ ) {
            if ( ctx.ends.get(i).getParentLoop().getParentFace() == face ) {
                e = ctx.ends.get(i);
                break;
            }
        }
        if ( e == null || face.getContainingPlane() == null ) {
            return;
        }
        v = s1.getStartingVertex().getPosition();
        a = s2.next().next().getStartingVertex().getPosition().subtract(v);
        d = e.getStartingVertex().getPosition().subtract(v);
        n = face.getContainingPlane().getNormal();
        if ( d.length() <= numericContext.unitVectorTolerance() ) {
            return;
        }
        wanted = ccwAngle(a, d, n) > ccwAngle(a, d.multiply(-1.0), n) ?
            s1 : s2;
        boolean eIsRight = e == e.getParentEdge().getRightHalf();
        boolean wantedIsRight = wanted == strut.getRightHalf();
        if ( eIsRight == wantedIsRight ) {
            _PolyhedralBoundedSolidHalfEdge tmp = strut.getRightHalf();
            strut.setRightHalf(strut.getLeftHalf());
            strut.setLeftHalf(tmp);
        }
    }

    /** Counterclockwise angle about `n` from `a` to `b`, in [0, 2 pi). */
    private static double ccwAngle(Vector3Dd a, Vector3Dd b, Vector3Dd n)
    {
        double angle = Math.atan2(n.dotProduct(a.crossProduct(b)),
            a.dotProduct(b));
        return angle < 0.0 ? angle + 2.0 * Math.PI : angle;
    }

    /**
    Following section [MANT1988].14.8. and program [MANT1988].14.12.
    */
    private static void classify(_SplitContext ctx,
                                 PolyhedralBoundedSolid Above,
                                 PolyhedralBoundedSolid Below)
    {
        int i;
        int half = ctx.sonf.size()/2;

        for ( i = 0; i < half; i++ ) {
            movefac(ctx.sonf.get(i), Above);
            ctx.facesToFixAbove.add(ctx.sonf.get(i));
            movefac(ctx.sonf.get(i+half), Below);
            ctx.facesToFixBelow.add(ctx.sonf.get(i+half));
        }
    }

    /**
    A face `a` is "inside" other `b` (and should be an internal loop) if
    all vertices from `b` are inside the polygon of `a`.

    PRE: given faces are coplanar.
    */
    private static boolean faceInsideFace(
        _PolyhedralBoundedSolidFace a, _PolyhedralBoundedSolidFace b)
    {
        int i;
        _PolyhedralBoundedSolidLoop l;
        _PolyhedralBoundedSolidHalfEdge he;
        _PolyhedralBoundedSolidHalfEdge heStart;

        for ( i = 0; i < b.getBoundariesList().size(); i++ ) {
            heStart = b.getBoundariesList().get(i).getBoundaryStartHalfEdge();
            he = heStart;
            do {
                if ( a.testPointInside(he.getStartingVertex().getPosition(),
                        numericContext.bigEpsilon()) == Geometry.OUTSIDE ) {
                    return false;
                }
                he = he.next();
            } while ( he != heStart );
        }
        return true;
    }

    private static void fixNullFaces(ArrayList<_PolyhedralBoundedSolidFace> l)
    {
        if ( l.size() == 1 ) {
            l.remove(0);
            return;
        }

        int i;
        int j;

        for ( i = 0; i < l.size(); i++ ) {
            for ( j = 0; j < l.size(); j++ ) {
                if ( i == j ) continue;
                if ( faceInsideFace(l.get(j), l.get(i) ) ) {
                    PolyhedralBoundedSolidEulerOperators.lkfmrh(
                        l.get(i).getParentSolid(), l.get(i), l.get(j));
                    l.remove(j);
                    // Repeat he process with remaining list
                    fixNullFaces(l);
                    return;
                }
            }
        }
    }

    /**
    Following section [MANT1988].14.8. and program [MANT1988].14.11.

    <p>The two halves of `sonf` are not tied to a side of the plane by the
    construction, so each piece is put in the list of the side its
    vertices lie on (it used to be the opposite one for every plane).</p>
    */
    private static void splitFinish(_SplitContext ctx,
                             PolyhedralBoundedSolid inSolid,
                             InfinitePlane inSplittingPlane,
                             List<PolyhedralBoundedSolid> outSolidsAbove,
                             List<PolyhedralBoundedSolid> outSolidsBelow)
    {
        int i;
        int firstHalfSize;
        _PolyhedralBoundedSolidFace newface;
        PolyhedralBoundedSolid first;
        PolyhedralBoundedSolid second;

        firstHalfSize = ctx.sonf.size();
        for ( i = 0; i < firstHalfSize; i++ ) {
            newface = PolyhedralBoundedSolidEulerOperators.lmfkrh(inSolid,
                ctx.sonf.get(i).getBoundariesList().get(1),
                inSolid.getMaxFaceId()+1);
            ctx.sonf.add(newface);
        }
        first = new PolyhedralBoundedSolid();
        second = new PolyhedralBoundedSolid();
        classify(ctx, first, second);
        fixNullFaces(ctx.facesToFixAbove);
        fixNullFaces(ctx.facesToFixBelow);
        cleanup(first);
        resolvePinchedLoops(first);
        PolyhedralBoundedSolidValidationEngine.validateIntermediate(first, false);
        cleanup(second);
        resolvePinchedLoops(second);
        PolyhedralBoundedSolidValidationEngine.validateIntermediate(second, false);
        if ( sideOf(first, inSplittingPlane) < 0 ||
             sideOf(second, inSplittingPlane) > 0 ) {
            PolyhedralBoundedSolid swap = first;
            first = second;
            second = swap;
        }
        outSolidsAbove.addAll(separateShells(first));
        outSolidsBelow.addAll(separateShells(second));
    }

    /**
    A plane through a reflex vertex can cut a section made of two regions
    that touch at that vertex. Connect then closes both regions in one
    loop that passes twice through the contact point, and the section face
    is self-touching. Two forms appear, and each is resolved with Euler
    operators so that every face loop is simple:

    <ul>
    <li>The loop passes twice through the <em>same</em> vertex: the piece
    is two regions joined only at that vertex. {@code lmev} splits the
    vertex between the two half-edges (the new edge, of zero length, is a
    bridge of the loop), {@code lkemr} removes the bridge leaving two
    rings, and {@code lmfkrh} makes the second ring a face of its own. The
    two regions become shells that touch at a vertex position, which
    {@link #separateShells} returns as separate solids ([MANT1988] Sec.
    14.5.1).</li>
    <li>The loop passes through two <em>distinct</em> vertices at the same
    position: the piece is one manifold solid whose section has two faces
    sharing that point. {@code lmef} splits the face with a zero-length
    edge between them and {@code lkev} merges the two vertices.</li>
    </ul>
    */
    private static void resolvePinchedLoops(PolyhedralBoundedSolid piece)
    {
        boolean changed = true;

        while ( changed ) {
            changed = false;
            int f;
            for ( f = 0; f < piece.getPolygonsList().size() && !changed;
                  f++ ) {
                _PolyhedralBoundedSolidFace face =
                    piece.getPolygonsList().get(f);
                int l;
                for ( l = 0; l < face.getBoundariesList().size() && !changed;
                      l++ ) {
                    changed = resolveOnePinch(piece,
                        face.getBoundariesList().get(l));
                }
            }
        }
    }

    private static boolean resolveOnePinch(PolyhedralBoundedSolid piece,
        _PolyhedralBoundedSolidLoop loop)
    {
        int n = loop.getHalfEdgesList().size();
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
                _PolyhedralBoundedSolidHalfEdge ha = loop.getHalfEdgesList().get(a);
                _PolyhedralBoundedSolidHalfEdge hb = loop.getHalfEdgesList().get(b);
                _PolyhedralBoundedSolidVertex va = ha.getStartingVertex();
                _PolyhedralBoundedSolidVertex vb = hb.getStartingVertex();

                if ( va == vb ) {
                    if ( !rotatesInto(ha, hb) ) {
                        continue;
                    }
                    PolyhedralBoundedSolidEulerOperators.lmev(piece, ha, hb,
                        piece.getMaxVertexId() + 1,
                        new Vector3Dd(va.getPosition()));
                    // lmev put the new edge before ha and before hb, both
                    // in this loop: it is a bridge.
                    _PolyhedralBoundedSolidHalfEdge bridgeA = ha.previous();
                    _PolyhedralBoundedSolidHalfEdge bridgeB = hb.previous();
                    PolyhedralBoundedSolidEulerOperators.lkemr(piece,
                        bridgeA, bridgeB);
                    _PolyhedralBoundedSolidFace face = loop.getParentFace();
                    PolyhedralBoundedSolidEulerOperators.lmfkrh(piece,
                        face.getBoundariesList().get(
                            face.getBoundariesList().size() - 1),
                        piece.getMaxFaceId() + 1);
                    return true;
                }
                if ( PolyhedralBoundedSolidNumericPolicy.pointsCoincident(
                         va.getPosition(), vb.getPosition(), numericContext) ) {
                    if ( PolyhedralBoundedSolidEulerOperators.lmef(piece, ha,
                             hb, piece.getMaxFaceId() + 1) == null ) {
                        continue;
                    }
                    // lmef put the half-edge from vb before ha and the one
                    // from va before hb; lkev keeps va.
                    PolyhedralBoundedSolidEulerOperators.lkev(piece,
                        ha.previous(), hb.previous());
                    return true;
                }
            }
        }
        return false;
    }

    /**
    True when turning around the vertex of {@code from} (mirror, then next,
    as lmev does) reaches {@code to}.
    */
    private static boolean rotatesInto(_PolyhedralBoundedSolidHalfEdge from,
        _PolyhedralBoundedSolidHalfEdge to)
    {
        _PolyhedralBoundedSolidHalfEdge he = from;
        int steps;

        for ( steps = 0; steps < 1000; steps++ ) {
            if ( he == to ) {
                return true;
            }
            _PolyhedralBoundedSolidHalfEdge mirror = he.mirrorHalfEdge();
            if ( mirror == null ) {
                return false;
            }
            he = mirror.next();
            if ( he == from ) {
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
    private static List<PolyhedralBoundedSolid> separateShells(
        PolyhedralBoundedSolid piece)
    {
        ArrayList<PolyhedralBoundedSolid> shells = new ArrayList<>();

        if ( !hasTouchingShells(piece) ) {
            shells.add(piece);
            return shells;
        }
        while ( piece.getPolygonsList().size() > 0 ) {
            PolyhedralBoundedSolid shell = new PolyhedralBoundedSolid();
            movefac(piece.getPolygonsList().get(0), shell);
            cleanup(shell);
            updateMaximumIds(shell);
            PolyhedralBoundedSolidValidationEngine.validateIntermediate(shell, false);
            shells.add(shell);
        }
        return shells;
    }

    /**
    Labels the shells (connected components of the face/edge adjacency
    graph) and reports whether two different shells have a vertex at the
    same position. A split creates a vertex at every contact point, so
    shells that touch always share a vertex position.
    */
    private static boolean hasTouchingShells(PolyhedralBoundedSolid solid)
    {
        java.util.IdentityHashMap<_PolyhedralBoundedSolidFace, Integer> shellOf =
            new java.util.IdentityHashMap<>();
        ArrayList<_PolyhedralBoundedSolidFace> stack = new ArrayList<>();
        ArrayList<double[]> points = new ArrayList<>();
        int shells = 0;
        int i;

        for ( i = 0; i < solid.getPolygonsList().size(); i++ ) {
            _PolyhedralBoundedSolidFace start = solid.getPolygonsList().get(i);
            if ( shellOf.containsKey(start) ) {
                continue;
            }
            shellOf.put(start, shells);
            stack.add(start);
            while ( !stack.isEmpty() ) {
                _PolyhedralBoundedSolidFace f =
                    stack.remove(stack.size() - 1);
                int j;
                for ( j = 0; j < f.getBoundariesList().size(); j++ ) {
                    _PolyhedralBoundedSolidLoop l = f.getBoundariesList().get(j);
                    int k;
                    for ( k = 0; k < l.getHalfEdgesList().size(); k++ ) {
                        _PolyhedralBoundedSolidHalfEdge he =
                            l.getHalfEdgesList().get(k);
                        Vector3Dd p = he.getStartingVertex().getPosition();
                        points.add(new double[] {p.x(), p.y(), p.z(),
                            shells});
                        _PolyhedralBoundedSolidHalfEdge m = he.mirrorHalfEdge();
                        if ( m != null && m.getParentLoop() != null &&
                             m.getParentLoop().getParentFace() != null &&
                             !shellOf.containsKey(m.getParentLoop().getParentFace()) ) {
                            shellOf.put(m.getParentLoop().getParentFace(), shells);
                            stack.add(m.getParentLoop().getParentFace());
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
        points.sort((u, w) -> Double.compare(u[0], w[0]));
        for ( i = 0; i < points.size(); i++ ) {
            double[] u = points.get(i);
            int j;
            for ( j = i + 1; j < points.size() &&
                      points.get(j)[0] - u[0] <= tolerance; j++ ) {
                double[] w = points.get(j);
                if ( u[3] != w[3] &&
                     Math.abs(u[1] - w[1]) <= tolerance &&
                     Math.abs(u[2] - w[2]) <= tolerance ) {
                    return true;
                }
            }
        }
        return false;
    }

    private static void updateMaximumIds(PolyhedralBoundedSolid solid)
    {
        int maxVertex = -1;
        int maxFace = -1;
        int i;

        for ( i = 0; i < solid.getVerticesList().size(); i++ ) {
            maxVertex = Math.max(maxVertex,
                solid.getVerticesList().get(i).getId());
        }
        for ( i = 0; i < solid.getPolygonsList().size(); i++ ) {
            maxFace = Math.max(maxFace, solid.getPolygonsList().get(i).getId());
        }
        solid.setMaxVertexId(maxVertex);
        solid.setMaxFaceId(maxFace);
    }

    /**
    True when some vertex lies strictly above the plane and some strictly
    below. Otherwise the plane misses the solid or only touches it (at a
    vertex, along an edge or on a face), there is nothing to cut, and
    running the algorithm would only insert null edges along the contact
    and return a degenerate piece.
    */
    private static boolean straddles(PolyhedralBoundedSolid solid,
        InfinitePlane plane)
    {
        boolean above = false;
        boolean below = false;
        int i;

        for ( i = 0; i < solid.getVerticesList().size(); i++ ) {
            int side = compareToZero(plane.pointDistance(
                solid.getVerticesList().get(i).getPosition()));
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
    private static int sideOf(PolyhedralBoundedSolid piece,
        InfinitePlane plane)
    {
        double best = 0.0;
        int i;

        for ( i = 0; i < piece.getVerticesList().size(); i++ ) {
            double d = plane.pointDistance(
                piece.getVerticesList().get(i).getPosition());
            if ( Math.abs(d) > Math.abs(best) ) {
                best = d;
            }
        }
        return compareToZero(best);
    }

    /**
    Given the input `inSolid` and the cutting plane `inSplittingPlane`,
    this method appends to the `outSolidsAbove` list the solids resulting
    from cutting the solid with the plane and resulting above the plane
    (positive signed distance, on the side the plane normal points to),
    similarly, `outSolidsBelow` will be appended with solid pieces
    resulting below the plane.

    <p>At least one solid is appended to each list. Disjoint pieces on one
    side stay together as shells of one solid; pieces that touch at a
    vertex or along an edge come out as separate solids. When the plane does not cut the solid
    (it misses it, touches it, or contains one of its faces), a copy of the
    solid goes to the list of its side and an empty solid to the other
    one.</p>

    <p>`inSolid` is not modified: the algorithm runs on a structural copy
    (Fable5.2Analysis.md Stage E), and the output lists never receive the
    input object.</p>

    Current macro-algorithm follows the strategy outlined on sections
    [MANT1988].14.1, [MANT1988].14.2 and [MANT1988].14.3 and program
    [MANT1988].14.1.
    */
    public static void split(
                      PolyhedralBoundedSolid inSolid,
                      InfinitePlane inSplittingPlane,
                      List<PolyhedralBoundedSolid> outSolidsAbove,
                      List<PolyhedralBoundedSolid> outSolidsBelow)
    {
        PolyhedralBoundedSolidStatistics.recordSplitCall();
        int aboveBefore = outSolidsAbove.size();
        int belowBefore = outSolidsBelow.size();
        _SplitContext ctx = new _SplitContext();
        PolyhedralBoundedSolid work;

        //-----------------------------------------------------------------
        setNumericContext(PolyhedralBoundedSolidNumericPolicy.forSolid(inSolid));

        PolyhedralBoundedSolidValidationEngine.validateIntermediate(inSolid, false);
        work = null;
        if ( straddles(inSolid, inSplittingPlane) ) {
            work = PolyhedralBoundedSolidStructuralCopy.copy(inSolid);
            splitGenerate(ctx, work, inSplittingPlane);
            splitClassify(ctx, work, inSplittingPlane);
        }

        if ( ctx.sone.size() <= 0 ) {
            PolyhedralBoundedSolidStatistics.recordSplitNoNullEdgesCase();
            if ( sideOf(inSolid, inSplittingPlane) < 0 ) {
                outSolidsAbove.add(new PolyhedralBoundedSolid());
                outSolidsBelow.add(
                    PolyhedralBoundedSolidStructuralCopy.copy(inSolid));
            }
            else {
                outSolidsAbove.add(
                    PolyhedralBoundedSolidStructuralCopy.copy(inSolid));
                outSolidsBelow.add(new PolyhedralBoundedSolid());
            }
        }
        else {
            splitConnect(ctx);
            splitFinish(ctx, work, inSplittingPlane, outSolidsAbove,
                outSolidsBelow);
        }
        PolyhedralBoundedSolidStatistics.recordSplitProducedSolids(
            outSolidsAbove.size() - aboveBefore,
            outSolidsBelow.size() - belowBefore);
    }
}
