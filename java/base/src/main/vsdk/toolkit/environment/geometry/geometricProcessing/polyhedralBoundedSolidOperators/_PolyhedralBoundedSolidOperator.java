//= References:                                                             =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =

package vsdk.toolkit.environment.geometry.geometricProcessing.polyhedralBoundedSolidOperators;

// VitralSDK classes
import java.util.ArrayList;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.surface.InfinitePlane;
import vsdk.toolkit.common.dataStructures.CircularArrayList;
import vsdk.toolkit.mathCore.statistics.PolyhedralBoundedSolidStatistics;
import vsdk.toolkit.common.VSDK;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolid;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidNumericPolicy;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidFace;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidLoop;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidEdge;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidHalfEdge;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidVertex;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidEulerOperators;
import vsdk.toolkit.processing.ProcessingElement;

/**
Shared low-level services for B-Rep operators. This class is not intended to
be used directly; it provides common behavior for slicing and boolean
operators.
*/
public class _PolyhedralBoundedSolidOperator extends ProcessingElement
{
    public static final int UNION = PolyhedralBoundedSolidModeler.UNION;
    public static final int INTERSECTION =
        PolyhedralBoundedSolidModeler.INTERSECTION;
    public static final int SUBTRACT = PolyhedralBoundedSolidModeler.SUBTRACT;
    public static final int DIFFERENCE = SUBTRACT;

    protected static PolyhedralBoundedSolidNumericPolicy.ToleranceContext
        numericContext = PolyhedralBoundedSolidNumericPolicy.defaultContext();

    /// BORROW: `contextRef`: immutable value, or null; kept in attribute `numericContext`.
    protected static void setNumericContext(
        PolyhedralBoundedSolidNumericPolicy.ToleranceContext contextRef)
    {
        if ( contextRef == null ) {
            numericContext = PolyhedralBoundedSolidNumericPolicy.defaultContext();
        }
        else {
            numericContext = contextRef;
        }
    }

    /// BORROW: namespace of the operation in progress, of its caller.
    protected static _PolyhedralBoundedSolidIdNamespace idNamespaceRef = null;

    /// BORROW: `nsRef`: namespace of the operation in progress, of its caller.
    protected static void setIdNamespace(
        _PolyhedralBoundedSolidIdNamespace nsRef)
    {
        idNamespaceRef = nsRef;
    }

    /// BORROW: `eRef`: valid during the call.
    private static boolean searchForEdge(
        CircularArrayList<_PolyhedralBoundedSolidEdge> l,
        _PolyhedralBoundedSolidEdge eRef)
    {
        int i;

        for ( i = 0; i < l.size(); i++ ) {
            if ( l.get(i) == eRef ) return true;
        }
        return false;
    }

    /// BORROW: `vRef`: valid during the call.
    private static boolean searchForVertex(
        CircularArrayList<_PolyhedralBoundedSolidVertex> l,
        _PolyhedralBoundedSolidVertex vRef)
    {
        int i;

        for ( i = 0; i < l.size(); i++ ) {
            if ( l.get(i) == vRef ) return true;
        }
        return false;
    }

    /**
    Following section [MANT1988].14.7.1 and program [MANT1988].14.8.
    */
    /// BORROW: `h1Ref`, `h2Ref`: valid during the call.
    protected static boolean neighbor(_PolyhedralBoundedSolidHalfEdge h1Ref, _PolyhedralBoundedSolidHalfEdge h2Ref)
    {
        return (h1Ref.getParentLoop().getParentFace() == h2Ref.getParentLoop().getParentFace()) &&
            ( (
              h1Ref == h1Ref.getParentEdge().getRightHalf() && h2Ref == h2Ref.getParentEdge().getLeftHalf()
              ) || 
              (
              h1Ref == h1Ref.getParentEdge().getLeftHalf() && h2Ref == h2Ref.getParentEdge().getRightHalf()
              ) );
    }

    /**
    This is the answer to problem [MANT1988].14.2.

    \todo  Check for consistency of `emanatingHalfEdge` pointers for vertices.
    */
    /// BORROW: `sRef`: valid during the call.
    protected static void cleanup(PolyhedralBoundedSolid sRef)
    {
        int i;
        int j;
        /// BORROW: result of `CircularArrayList.get`; valid in this method.
        _PolyhedralBoundedSolidFace fRef;
        /// BORROW: result of `CircularArrayList.get`; valid in this method.
        _PolyhedralBoundedSolidLoop lRef;
        /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.next`, result of
        /// `_PolyhedralBoundedSolidLoop.getBoundaryStartHalfEdge`; valid in this method.
        _PolyhedralBoundedSolidHalfEdge heRef;

        for ( i = 0; i < sRef.getPolygonsList().size(); i++ ) {
            fRef = sRef.getPolygonsList().get(i);
            for ( j = 0; j < fRef.getBoundariesList().size(); j++ ) {
                lRef = fRef.getBoundariesList().get(j);
                heRef = lRef.getBoundaryStartHalfEdge();
                do {
                    //
                    if ( !searchForEdge(sRef.getEdgesList(), heRef.getParentEdge()) ) {
                        sRef.getEdgesList().add(heRef.getParentEdge());
                    }
                    if ( !searchForVertex(sRef.getVerticesList(), heRef.getStartingVertex()) ) {
                        sRef.getVerticesList().add(heRef.getStartingVertex());
                        heRef.getStartingVertex().setEmanatingHalfEdge(heRef);
                    }
                    //
                    heRef = heRef.next();
                } while( heRef != lRef.getBoundaryStartHalfEdge() );
            }
        }
    }

    /**
    Following section [MANT1988].14.8. and program [MANT1988].14.12.
    */
    /// ARENA: `fRef`: face moved to `sRef`, which holds it from then on.
    /// BORROW: `sRef`: solid of the caller that receives the faces and will hold them.
    protected static void movefac(_PolyhedralBoundedSolidFace fRef,
                                  PolyhedralBoundedSolid sRef)
    {
        /// BORROW: result of `CircularArrayList.get`; valid in this method.
        _PolyhedralBoundedSolidLoop lRef;
        /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.next`, result of
        /// `_PolyhedralBoundedSolidLoop.getBoundaryStartHalfEdge`; valid in this method.
        _PolyhedralBoundedSolidHalfEdge heRef;
        /// BORROW: result of `_PolyhedralBoundedSolidLoop.getParentFace`; valid in this method.
        _PolyhedralBoundedSolidFace f2Ref;
        int i;

        if ( !canMoveFace(fRef) ) {
            return;
        }

        fRef.getParentSolid().getPolygonsList().locateWindowAtElem(fRef);
        fRef.getParentSolid().getPolygonsList().removeElemAtWindow();
        sRef.getPolygonsList().add(fRef);
        fRef.setParentSolid(sRef);

        for ( i = 0; i < fRef.getBoundariesList().size(); i++ ) {
            lRef = fRef.getBoundariesList().get(i);
            heRef = lRef.getBoundaryStartHalfEdge();
            do {
                /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.mirrorHalfEdge`; valid in
                /// this method.
                _PolyhedralBoundedSolidHalfEdge mirrorRef = heRef.mirrorHalfEdge();
                if ( mirrorRef == null || mirrorRef.getParentLoop() == null ||
                     mirrorRef.getParentLoop().getParentFace() == null ) {
                    heRef = heRef.next();
                    continue;
                }
                f2Ref = mirrorRef.getParentLoop().getParentFace();
                if ( f2Ref.getParentSolid() != sRef && canMoveFace(f2Ref) ) {
                    movefac(f2Ref, sRef);
                }
                heRef = heRef.next();
            } while( heRef != lRef.getBoundaryStartHalfEdge() );
        }                
    }

    /// BORROW: `fRef`: valid during the call.
    private static boolean canMoveFace(_PolyhedralBoundedSolidFace fRef)
    {
        int i;

        if ( fRef == null || fRef.getBoundariesList() == null ) {
            return false;
        }
        for ( i = 0; i < fRef.getBoundariesList().size(); i++ ) {
            /// BORROW: result of `CircularArrayList.get`; valid in this method.
            _PolyhedralBoundedSolidLoop lRef = fRef.getBoundariesList().get(i);
            /// BORROW: result of `_PolyhedralBoundedSolidLoop.getBoundaryStartHalfEdge`; valid in
            /// this method.
            _PolyhedralBoundedSolidHalfEdge startRef;
            /// BORROW: `startRef`, result of `_PolyhedralBoundedSolidHalfEdge.next`; valid in this
            /// method.
            _PolyhedralBoundedSolidHalfEdge heRef;
            int guard;

            if ( lRef == null || lRef.getBoundaryStartHalfEdge() == null ||
                 lRef.getHalfEdgesList() == null ) {
                return false;
            }
            startRef = lRef.getBoundaryStartHalfEdge();
            heRef = startRef;
            guard = 0;
            do {
                if ( heRef == null ||
                     heRef.getParentEdge() == null ||
                     heRef.getParentLoop() == null ||
                     heRef.getStartingVertex() == null ||
                     heRef.mirrorHalfEdge() == null ||
                     heRef.next() == null ) {
                    return false;
                }
                heRef = heRef.next();
                guard++;
            } while ( heRef != startRef && guard <= lRef.getHalfEdgesList().size() + 1 );
            if ( heRef != startRef ) {
                return false;
            }
        }
        return true;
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
    /// ARENA: `f1Ref`, `f2Ref`: face of the solid's `polygonsList`; released with the solid.
    private static void laringmv(_PolyhedralBoundedSolidFace f1Ref,
                                 _PolyhedralBoundedSolidFace f2Ref)
    {
        laringmv(f1Ref, f2Ref, null);
    }

    /**
    As {@link #laringmv(_PolyhedralBoundedSolidFace, _PolyhedralBoundedSolidFace)}
    but never moves `keepRef`. `join` passes the remainder of an inner ring it
    has just divided: that remainder is the hole the section polygon leaves
    in `f1Ref`, while the divided-off part became the outer loop of `f2Ref` (the
    disk). Both coincide geometrically, so no containment test can tell them
    apart; topology does (Fable5.2Analysis.md defect B-01).
    */
    /// ARENA: `f1Ref`, `f2Ref`: face of the solid's `polygonsList`; released with the solid.
    /// BORROW: `keepRef`: valid during the call.
    private static void laringmv(_PolyhedralBoundedSolidFace f1Ref,
                                 _PolyhedralBoundedSolidFace f2Ref,
                                 _PolyhedralBoundedSolidLoop keepRef)
    {
        /// BORROW: result of `CircularArrayList.get`; valid in this method.
        _PolyhedralBoundedSolidLoop lRef;
        int i;

        // [MANT1988].13.5 moves the rings that are not inside the outer loop
        // of `f1Ref`. A ring clearly inside `f1Ref` only (_RingSideTest) stays;
        // every other ring follows the legacy rule and moves to `f2Ref`. A
        // containment test for every ring was tried (mythosPlan Phase 3) and
        // regressed reference flows: mid-connect loops are not simple
        // regions and pending strut rings usually sit on the dividing chord,
        // so only unambiguous geometry overrides the legacy rule.
        _RingSideTest sides = new _RingSideTest(f1Ref, f2Ref);
        for ( i = 1; i < f1Ref.getBoundariesList().size(); i++ ) {
        lRef = f1Ref.getBoundariesList().get(i);
            if ( lRef == keepRef ) {
                continue;
            }
            if ( Boolean.getBoolean("vsdk.setop.tracePipelineSummary") ) {
                traceRingMoveShadowDecision(f1Ref, f2Ref, lRef,
                    "laringmv MOVE wouldMove="
                    + ringBelongsToOtherHalf(f1Ref, f2Ref, lRef));
            }
            if ( sides.side(lRef) == 1 ) {
                continue;
            }
            if ( PolyhedralBoundedSolidEulerOperators.lringmv(f1Ref.getParentSolid(), lRef, f2Ref, false) ) {
                i--;
            }
        }
    }

    /**
    Decides on which side of a face division a pending ring belongs
    ([MANT1988].13.5, completed): after a {@code lmef} divides a face into
    `f1Ref` (keeping the old outer loop side) and `f2Ref`, a ring belongs to the
    half whose region geometrically contains its representative point.
    Containment is evaluated by 2D parity against each half's outer loop on
    the dominant projection plane. The three observed regimes (mythosPlan
    Phase 3 shadow study):
    <ul>
    <li>Chord division (regions disjoint): exactly one parity test is true
        — the ring follows it. This keeps cusp-region strut rings with
        their junction partners instead of stranding them.</li>
    <li>Interior closed curve (one region nested in the other): both tests
        are true for rings in the nested region; the nested half wins
        (decided by testing one vertex of f2's outer loop against f1's).</li>
    <li>Ring on the dividing boundary (zero clearance: the common
        single-chord pending strut): both tests are unreliable/false —
        the legacy behavior (move to `f2Ref`) is preserved.</li>
    </ul>
    @param f1Ref face that kept the original outer loop side
    @param f2Ref face created by the division
    @param lRef pending ring currently parented by {@code f1Ref}
    @return true when the ring must move to {@code f2Ref}
    */
    /// BORROW: `f1Ref`, `f2Ref`, `lRef`: valid during the call.
    private static boolean ringBelongsToOtherHalf(
        _PolyhedralBoundedSolidFace f1Ref,
        _PolyhedralBoundedSolidFace f2Ref,
        _PolyhedralBoundedSolidLoop lRef)
    {
        if ( f1Ref == null || f2Ref == null || lRef == null ||
             lRef.getBoundaryStartHalfEdge() == null ||
             lRef.getBoundaryStartHalfEdge().getStartingVertex() == null ) {
            return true;
        }
        Vector3Dd point = lRef.getBoundaryStartHalfEdge().getStartingVertex().getPosition();
        Boolean insideF1 = outerLoopParityContains(f1Ref, point);
        Boolean insideF2 = outerLoopParityContains(f2Ref, point);
        if ( insideF1 == null || insideF2 == null ) {
            return true;
        }
        if ( insideF1.booleanValue() != insideF2.booleanValue() ) {
            return insideF2.booleanValue();
        }
        if ( insideF1.booleanValue() ) {
            // Nested halves: the ring belongs to the inner region. Decide
            // which outer loop is nested by testing a representative vertex
            // of f2's outer loop against f1's outer loop.
            /// BORROW: result of `CircularArrayList.get`; valid in this method.
            _PolyhedralBoundedSolidLoop f2OuterRef = f2Ref.getBoundariesList().size() > 0
                ? f2Ref.getBoundariesList().get(0) : null;
            if ( f2OuterRef == null || f2OuterRef.getBoundaryStartHalfEdge() == null ||
                 f2OuterRef.getBoundaryStartHalfEdge().getStartingVertex() == null ) {
                return true;
            }
            Boolean f2NestedInF1 = outerLoopParityContains(f1Ref,
                f2OuterRef.getBoundaryStartHalfEdge().getStartingVertex().getPosition());
            if ( f2NestedInF1 == null ) {
                return true;
            }
            return f2NestedInF1.booleanValue();
        }
        // Outside both (on the dividing boundary or degenerate): legacy.
        return true;
    }

    /**
    The outer loop of a face as {@link _RingSideTest} needs it: its
    vertices in order and the coordinate dropped to project it. Built once
    per face, so that testing many rings against the same division walks
    the loop and computes the plane once (performance.md P-04). The answers
    are those of {@link #outerLoopParityContains}, and the distance from a
    point to the outer loop (3D segments).
    */
    private static final class _OuterLoopShadow
    {
        /** False when the loop has no start half-edge or is not closed. */
        private final boolean walkable;
        /** False when the face has no plane. */
        private final boolean planar;
        private final int dropAxis;
        /// OWN: part of this object; released with it.
        private final Vector3Dd[] points;
        /// OWN: part of this object; released with it.
        private final double[] u;
        /// OWN: part of this object; released with it.
        private final double[] v;

        /// BORROW: `fRef`: valid during the call.
        _OuterLoopShadow(_PolyhedralBoundedSolidFace fRef)
        {
            ArrayList<Vector3Dd> found = new ArrayList<Vector3Dd>();
            /// BORROW: result of `CircularArrayList.get`; valid in this method.
            _PolyhedralBoundedSolidLoop outerRef = fRef.getBoundariesList().get(0);
            /// BORROW: result of `_PolyhedralBoundedSolidLoop.getBoundaryStartHalfEdge`; valid in
            /// this method.
            _PolyhedralBoundedSolidHalfEdge startRef =
                outerRef == null ? null : outerRef.getBoundaryStartHalfEdge();
            /// BORROW: `startRef`, result of `_PolyhedralBoundedSolidHalfEdge.next`; valid in this
            /// method.
            _PolyhedralBoundedSolidHalfEdge heRef = startRef;
            boolean closed = startRef != null;
            int guard = 0;

            while ( closed ) {
                if ( heRef.getStartingVertex() == null ) {
                    closed = false;
                    break;
                }
                found.add(heRef.getStartingVertex().getPosition());
                heRef = heRef.next();
                guard++;
                if ( heRef == null ) {
                    closed = false;
                }
                else if ( heRef == startRef || guard >= 100000 ) {
                    break;
                }
            }
            walkable = closed;
            points = found.toArray(new Vector3Dd[0]);
            /// OWN: used only in this method; released at its end.
            InfinitePlane plane = fRef.getContainingPlane();
            planar = plane != null;
            int axis = 2;
            if ( planar ) {
                Vector3Dd normal = plane.getNormal();
                double ax = Math.abs(normal.x());
                double ay = Math.abs(normal.y());
                double az = Math.abs(normal.z());
                if ( ax >= ay && ax >= az ) {
                    axis = 0;
                }
                else if ( ay >= ax && ay >= az ) {
                    axis = 1;
                }
            }
            dropAxis = axis;
            u = new double[points.length];
            v = new double[points.length];
            for ( guard = 0; guard < points.length; guard++ ) {
                u[guard] = shadowProjectedU(points[guard], dropAxis);
                v[guard] = shadowProjectedV(points[guard], dropAxis);
            }
        }

        /**
        Distance from `point` to the outer loop (3D segments), on plain
        numbers: no vector is allocated per segment.
        */
        double clearance(Vector3Dd point)
        {
            double best = Double.MAX_VALUE;
            double px = point.x();
            double py = point.y();
            double pz = point.z();
            int i;

            if ( !walkable ) {
                return 0.0;
            }
            for ( i = 0; i < points.length; i++ ) {
                Vector3Dd a = points[i];
                Vector3Dd b = points[(i + 1) % points.length];
                double abx = b.x() - a.x();
                double aby = b.y() - a.y();
                double abz = b.z() - a.z();
                double len2 = abx * abx + aby * aby + abz * abz;
                double t = len2 > 0.0 ?
                    ((px - a.x()) * abx + (py - a.y()) * aby +
                     (pz - a.z()) * abz) / len2 : 0.0;
                t = Math.max(0.0, Math.min(1.0, t));
                double dx = px - (a.x() + abx * t);
                double dy = py - (a.y() + aby * t);
                double dz = pz - (a.z() + abz * t);
                best = Math.min(best, Math.sqrt(dx * dx + dy * dy + dz * dz));
            }
            return best;
        }

        /** As {@link #outerLoopParityContains}. */
        Boolean contains(Vector3Dd point)
        {
            double pu;
            double pv;
            boolean inside = false;
            int i;

            if ( !planar || !walkable || point == null ) {
                return null;
            }
            pu = shadowProjectedU(point, dropAxis);
            pv = shadowProjectedV(point, dropAxis);
            for ( i = 0; i < points.length; i++ ) {
                int next = (i + 1) % points.length;
                if ( (v[i] > pv) != (v[next] > pv) ) {
                    double crossingU = (u[next] - u[i]) * (pv - v[i]) /
                        (v[next] - v[i]) + u[i];
                    if ( pu < crossingU ) {
                        inside = !inside;
                    }
                }
            }
            return Boolean.valueOf(inside);
        }
    }

    /**
    Side of a face division on which a ring clearly lies, for many rings of
    the same division: the two outer loops and the tolerance are prepared
    once. Moving a ring from one
    face to the other does not change their outer loops, so one instance
    serves a whole pass over the rings.
    */
    private static final class _RingSideTest
    {
        /// ARENA: face of the solid's `polygonsList`; released with the solid.
        private final _PolyhedralBoundedSolidFace firstFaceRef;
        /// ARENA: face of the solid's `polygonsList`; released with the solid.
        private final _PolyhedralBoundedSolidFace secondFaceRef;
        /// OWN: part of this object; released with it.
        private _OuterLoopShadow shadow1;
        /// OWN: part of this object; released with it.
        private _OuterLoopShadow shadow2;
        private double tolerance;

        /// ARENA: `f1Ref`, `f2Ref`: face of the solid's `polygonsList`; released with the solid.
        _RingSideTest(_PolyhedralBoundedSolidFace f1Ref,
            _PolyhedralBoundedSolidFace f2Ref)
        {
            this.firstFaceRef = f1Ref;
            this.secondFaceRef = f2Ref;
        }

        /**
        1 when the representative point of `lRef` is inside the outer loop of
        the first face only, 2 when inside that of the second face only,
        both times farther than the tolerance from either outer loop; 0
        otherwise (ambiguous: the caller keeps its legacy rule). A ring
        clearly inside one region cannot belong to the other, whatever the
        shape of the loops in the middle of the connect stage.
        */
        /// BORROW: `lRef`: valid during the call.
        int side(_PolyhedralBoundedSolidLoop lRef)
        {
            if ( lRef == null || lRef.getBoundaryStartHalfEdge() == null ||
                 lRef.getBoundaryStartHalfEdge().getStartingVertex() == null ||
                 firstFaceRef.getBoundariesList().size() == 0 ||
                 secondFaceRef.getBoundariesList().size() == 0 ||
                 firstFaceRef.getBoundariesList().get(0) == lRef ||
                 secondFaceRef.getBoundariesList().get(0) == lRef ) {
                return 0;
            }
            if ( shadow1 == null ) {
                shadow1 = new _OuterLoopShadow(firstFaceRef);
                shadow2 = new _OuterLoopShadow(secondFaceRef);
                tolerance = PolyhedralBoundedSolidNumericPolicy
                    .forSolid(firstFaceRef.getParentSolid()).bigEpsilon();
            }
            Vector3Dd point = lRef.getBoundaryStartHalfEdge().getStartingVertex().getPosition();
            if ( shadow1.clearance(point) <= tolerance ||
                 shadow2.clearance(point) <= tolerance ) {
                return 0;
            }
            Boolean in1 = shadow1.contains(point);
            Boolean in2 = shadow2.contains(point);
            if ( in1 == null || in2 == null ||
                 in1.booleanValue() == in2.booleanValue() ) {
                return 0;
            }
            return in1.booleanValue() ? 1 : 2;
        }
    }

    /**
    2D parity (ray crossing) containment of a point against the outer loop
    of a face, on the dominant projection plane of the face normal.
    @param fRef face whose outer loop is tested
    @param point point to classify
    @return TRUE/FALSE parity result, or null when not computable
    */
    /// BORROW: `fRef`: valid during the call.
    private static Boolean outerLoopParityContains(
        _PolyhedralBoundedSolidFace fRef,
        Vector3Dd point)
    {
        if ( fRef == null || point == null || fRef.getBoundariesList().size() == 0 ||
             fRef.getContainingPlane() == null ) {
            return null;
        }
        /// BORROW: result of `CircularArrayList.get`; valid in this method.
        _PolyhedralBoundedSolidLoop outerLoopRef = fRef.getBoundariesList().get(0);
        if ( outerLoopRef == null || outerLoopRef.getBoundaryStartHalfEdge() == null ) {
            return null;
        }

        Vector3Dd normal = fRef.getContainingPlane().getNormal();
        double ax = Math.abs(normal.x());
        double ay = Math.abs(normal.y());
        double az = Math.abs(normal.z());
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
        boolean inside = false;
        int guard = 0;
        /// BORROW: result of `_PolyhedralBoundedSolidLoop.getBoundaryStartHalfEdge`; valid in this
        /// method.
        _PolyhedralBoundedSolidHalfEdge startRef = outerLoopRef.getBoundaryStartHalfEdge();
        /// BORROW: `startRef`, `nextRef`; valid in this method.
        _PolyhedralBoundedSolidHalfEdge heRef = startRef;
        do {
            /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.next`; valid in this method.
            _PolyhedralBoundedSolidHalfEdge nextRef = heRef.next();
            if ( nextRef == null || heRef.getStartingVertex() == null ||
                 nextRef.getStartingVertex() == null ) {
                return null;
            }
            double au = shadowProjectedU(heRef.getStartingVertex().getPosition(), dropAxis);
            double av = shadowProjectedV(heRef.getStartingVertex().getPosition(), dropAxis);
            double bu = shadowProjectedU(nextRef.getStartingVertex().getPosition(), dropAxis);
            double bv = shadowProjectedV(nextRef.getStartingVertex().getPosition(), dropAxis);
            if ( (av > pv) != (bv > pv) ) {
                double crossingU = (bu - au) * (pv - av) / (bv - av) + au;
                if ( pu < crossingU ) {
                    inside = !inside;
                }
            }
            heRef = nextRef;
            guard++;
        } while ( heRef != startRef && guard < 100000 );
        return Boolean.valueOf(inside);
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
    /// BORROW: `f1Ref`, `f2Ref`, `lRef`: valid during the call.
    private static void traceRingMoveShadowDecision(
        _PolyhedralBoundedSolidFace f1Ref,
        _PolyhedralBoundedSolidFace f2Ref,
        _PolyhedralBoundedSolidLoop lRef,
        String site)
    {
        if ( !Boolean.getBoolean("vsdk.setop.tracePipelineSummary") ) {
            return;
        }
        if ( f1Ref == null || f2Ref == null || lRef == null ||
             f1Ref.getBoundariesList().size() == 0 ||
             lRef.getBoundaryStartHalfEdge() == null ||
             lRef.getBoundaryStartHalfEdge().getStartingVertex() == null ||
             f1Ref.getContainingPlane() == null ) {
            System.out.println("[LARINGMV] f1=" + (f1Ref == null ? "?" : f1Ref.getId())
                + " f2=" + (f2Ref == null ? "?" : f2Ref.getId())
                + " ring=untestable site=" + site);
            return;
        }
        /// BORROW: result of `CircularArrayList.get`; valid in this method.
        _PolyhedralBoundedSolidLoop outerLoopRef = f1Ref.getBoundariesList().get(0);
        if ( outerLoopRef == lRef || outerLoopRef.getBoundaryStartHalfEdge() == null ) {
            System.out.println("[LARINGMV] f1=" + f1Ref.getId() + " f2=" + f2Ref.getId()
                + " ring=outer? site=" + site);
            return;
        }

        Vector3Dd normal = f1Ref.getContainingPlane().getNormal();
        double ax = Math.abs(normal.x());
        double ay = Math.abs(normal.y());
        double az = Math.abs(normal.z());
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

        Vector3Dd point = lRef.getBoundaryStartHalfEdge().getStartingVertex().getPosition();
        double pu = shadowProjectedU(point, dropAxis);
        double pv = shadowProjectedV(point, dropAxis);

        boolean inside = false;
        double minClearance = Double.MAX_VALUE;
        int outerSize = 0;
        /// BORROW: result of `_PolyhedralBoundedSolidLoop.getBoundaryStartHalfEdge`; valid in this
        /// method.
        _PolyhedralBoundedSolidHalfEdge startRef = outerLoopRef.getBoundaryStartHalfEdge();
        /// BORROW: `startRef`, `nextRef`; valid in this method.
        _PolyhedralBoundedSolidHalfEdge heRef = startRef;
        boolean walkable = true;
        do {
            /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.next`; valid in this method.
            _PolyhedralBoundedSolidHalfEdge nextRef = heRef.next();
            if ( nextRef == null || heRef.getStartingVertex() == null ||
                 nextRef.getStartingVertex() == null ) {
                walkable = false;
                break;
            }
            double au = shadowProjectedU(heRef.getStartingVertex().getPosition(), dropAxis);
            double av = shadowProjectedV(heRef.getStartingVertex().getPosition(), dropAxis);
            double bu = shadowProjectedU(nextRef.getStartingVertex().getPosition(), dropAxis);
            double bv = shadowProjectedV(nextRef.getStartingVertex().getPosition(), dropAxis);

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
            double clearance = Math.sqrt(du * du + dv * dv);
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

        int ringSize = lRef.getHalfEdgesList() == null ? -1 : lRef.getHalfEdgesList().size();
        System.out.println("[LARINGMV] f1=" + f1Ref.getId() + " f2=" + f2Ref.getId()
            + " ringV=" + (lRef.getBoundaryStartHalfEdge().getStartingVertex().getId())
            + " ringSize=" + ringSize
            + " outerSize=" + outerSize
            + " walkable=" + walkable
            + " inside=" + inside
            + String.format(" clearance=%.6f", minClearance)
            + " p=" + point
            + " site=" + site);
    }

    private static double shadowProjectedU(Vector3Dd p, int dropAxis)
    {
        if ( dropAxis == 0 ) {
            return p.y();
        }
        return p.x();
    }

    private static double shadowProjectedV(Vector3Dd p, int dropAxis)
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
    /// ARENA: `oldfRef`, `newfRef`: face of the solid's `polygonsList`; released with the solid.
    /// ARENA: `dividedInnerRingRef`: loop of the `boundariesList` of its face; released with the
    /// solid.
    /// ARENA (return): loop of the `boundariesList` of its face; released with the solid.
    private static _PolyhedralBoundedSolidLoop holeLeftByDividedRing(
        _PolyhedralBoundedSolidFace oldfRef,
        _PolyhedralBoundedSolidFace newfRef,
        _PolyhedralBoundedSolidLoop dividedInnerRingRef)
    {
        if ( dividedInnerRingRef == null || newfRef == null ||
             dividedInnerRingRef.getParentFace() != oldfRef ||
             newfRef.getBoundariesList().size() < 1 ) {
            return null;
        }
        /// BORROW: result of `CircularArrayList.get`; valid in this method.
        _PolyhedralBoundedSolidLoop newOuterRef = newfRef.getBoundariesList().get(0);
        if ( Boolean.getBoolean("vsdk.setop.tracePipelineSummary") ) {
            System.out.println("[RINGDIV] oldf=" + oldfRef.getId() + " newf=" +
                newfRef.getId() + " remainder=" +
                dividedInnerRingRef.getHalfEdgesList().size() + " dot=" +
                windingDot(dividedInnerRingRef, oldfRef) + " newfLoops=" +
                newfRef.getBoundariesList().size() + " newOuter=" +
                newOuterRef.getHalfEdgesList().size() + " dotVsOldf=" +
                windingDot(newOuterRef, oldfRef));
        }
        if ( isWoundAsHole(dividedInnerRingRef, oldfRef) ) {
            return dividedInnerRingRef;
        }
        // Both copies are measured against oldf's normal: newf's own plane
        // follows whatever winding its outer loop got, so it cannot tell.
        if ( newfRef.getBoundariesList().size() != 1 ||
             !isWoundAsHole(newOuterRef, oldfRef) ||
             !isWoundAsDisk(dividedInnerRingRef, oldfRef) ) {
            return null;
        }
        /// BORROW: result of `_PolyhedralBoundedSolidFace.getParentSolid`; valid in this method.
        PolyhedralBoundedSolid sRef = oldfRef.getParentSolid();
        // newf keeps one loop only while the exchange happens: first move the
        // disk in as outer loop, then send the hole piece to oldf.
        if ( !PolyhedralBoundedSolidEulerOperators.lringmv(sRef,
                 dividedInnerRingRef, newfRef, true) ) {
            return null;
        }
        if ( !PolyhedralBoundedSolidEulerOperators.lringmv(sRef, newOuterRef, oldfRef,
                 false) ) {
            return null;
        }
        return newOuterRef;
    }

    /// BORROW: `loopRef`, `faceRef`: valid during the call.
    private static boolean isWoundAsDisk(_PolyhedralBoundedSolidLoop loopRef,
        _PolyhedralBoundedSolidFace faceRef)
    {
        return windingDot(loopRef, faceRef) > VSDK.EPSILON * VSDK.EPSILON;
    }

    /**
    True when `loopRef` is a loop of `faceRef` whose winding (Newell normal) is
    opposite to the face normal, i.e. it is wound as a hole. A loop with no
    measurable area answers false.
    */
    /// BORROW: `loopRef`, `faceRef`: valid during the call.
    private static boolean isWoundAsHole(_PolyhedralBoundedSolidLoop loopRef,
        _PolyhedralBoundedSolidFace faceRef)
    {
        return windingDot(loopRef, faceRef) < -VSDK.EPSILON * VSDK.EPSILON;
    }

    /** Newell normal of `loopRef` dotted with `faceRef`'s normal (0 if unknown). */
    /// BORROW: `loopRef`, `faceRef`: valid during the call.
    private static double windingDot(_PolyhedralBoundedSolidLoop loopRef,
        _PolyhedralBoundedSolidFace faceRef)
    {
        if ( loopRef == null || faceRef == null ||
             faceRef.getContainingPlane() == null ||
             loopRef.getHalfEdgesList().size() < 3 ) {
            return 0.0;
        }
        double nx = 0.0;
        double ny = 0.0;
        double nz = 0.0;
        int i;
        int n = loopRef.getHalfEdgesList().size();
        for ( i = 0; i < n; i++ ) {
            Vector3Dd a = loopRef.getHalfEdgesList().get(i).getStartingVertex().getPosition();
            Vector3Dd b = loopRef.getHalfEdgesList().get((i + 1) % n)
                .getStartingVertex().getPosition();
            nx += (a.y() - b.y()) * (a.z() + b.z());
            ny += (a.z() - b.z()) * (a.x() + b.x());
            nz += (a.x() - b.x()) * (a.y() + b.y());
        }
        Vector3Dd normal = faceRef.getContainingPlane().getNormal();
        return nx * normal.x() + ny * normal.y() + nz * normal.z();
    }

    /**
    Following section [MANT1988].14.7.2. and program [MANT1988].14.10.
    */
    /// ARENA: `h1Ref`, `h2Ref`: half-edge of the `halfEdgesList` of its loop; released with the
    /// solid.
    protected static void join(_PolyhedralBoundedSolidHalfEdge h1Ref,
                               _PolyhedralBoundedSolidHalfEdge h2Ref,
                               boolean withDebug)
    {
        PolyhedralBoundedSolidStatistics.recordJoinCall();
        /// BORROW: result of `_PolyhedralBoundedSolidLoop.getParentFace`; valid in this method.
        _PolyhedralBoundedSolidFace oldfRef;
        /// ARENA: new face of the solid's `polygonsList`; released with the solid.
        _PolyhedralBoundedSolidFace newfRef;
        /// BORROW: result of `_PolyhedralBoundedSolidFace.getParentSolid`; valid in this method.
        PolyhedralBoundedSolid sRef;

        if ( withDebug ) {
            System.out.println("       -> JOIN:");
            System.out.println("          . H1: " + h1Ref);
            System.out.println("          . H2: " + h2Ref);
        }

        oldfRef = h1Ref.getParentLoop().getParentFace();
        newfRef = null;
        sRef = oldfRef.getParentSolid();
        /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.getParentLoop`; valid in this method.
        _PolyhedralBoundedSolidLoop dividedInnerRingRef = null;
        if ( h1Ref.getParentLoop() == h2Ref.getParentLoop() ) {
            if ( oldfRef.getBoundariesList().size() > 1 &&
                 oldfRef.getBoundariesList().get(0) != h1Ref.getParentLoop() ) {
                dividedInnerRingRef = h1Ref.getParentLoop();
            }
            if ( h1Ref.previous().previous() != h2Ref ) {
                int fid1 = (idNamespaceRef != null)
                    ? idNamespaceRef.nextFaceId(sRef)
                    : sRef.getMaxFaceId() + 1;
                newfRef = PolyhedralBoundedSolidEulerOperators.lmef(sRef, h1Ref, h2Ref.next(), fid1);
                if ( withDebug ) {
                    //h1.next().parentEdge.debugColor = new ColorRgb(1, 0, 0);
                }
            }
        }
        else {
            PolyhedralBoundedSolidEulerOperators.lmekr(sRef, h1Ref, h2Ref.next());
            if ( withDebug ) {
                //h1.next().parentEdge.debugColor = new ColorRgb(0, 1, 0);
            }
        }

        if ( h1Ref.next().next() != h2Ref ) {
            int fid2 = (idNamespaceRef != null)
                ? idNamespaceRef.nextFaceId(sRef)
                : sRef.getMaxFaceId() + 1;
            // The second division used to leave every ring in the face it
            // splits. That stranded strut rings far from their junction
            // partners, which the connector then had to rescue (pending item
            // 3 of Fable5.2Analysis.md). Moving every ring regressed
            // MOON_BLOCK; moving only rings that clearly lie in the new half
            // (below) removed every rescue of the reference corpus and the
            // box fuzz.
            /// BORROW: result of `_PolyhedralBoundedSolidLoop.getParentFace`; valid in this method.
            _PolyhedralBoundedSolidFace splitFace2Ref =
                h2Ref.getParentLoop().getParentFace();
            /// ARENA: new face of the solid's `polygonsList`; released with the solid.
            _PolyhedralBoundedSolidFace newFace2Ref =
                PolyhedralBoundedSolidEulerOperators.lmef(sRef, h2Ref, h1Ref.next(), fid2);
            if ( withDebug ) {
                //h2.next().parentEdge.debugColor = new ColorRgb(0, 0, 1);
            }
            if ( Boolean.getBoolean("vsdk.setop.tracePipelineSummary") &&
                 splitFace2Ref != null &&
                 splitFace2Ref.getBoundariesList().size() >= 2 ) {
                int shadowI;
                for ( shadowI = 1;
                      shadowI < splitFace2Ref.getBoundariesList().size();
                      shadowI++ ) {
                    traceRingMoveShadowDecision(splitFace2Ref, newFace2Ref,
                        splitFace2Ref.getBoundariesList().get(shadowI),
                        "lmef2 KEEP wouldMove=" + ringBelongsToOtherHalf(
                            splitFace2Ref, newFace2Ref,
                            splitFace2Ref.getBoundariesList().get(shadowI)));
                }
            }
            // Rings of the face divided by the second lmef that clearly lie
            // in the new half follow it ([MANT1988].13.5).
            if ( splitFace2Ref != null && newFace2Ref != null ) {
                int k;
                _RingSideTest sides =
                    new _RingSideTest(splitFace2Ref, newFace2Ref);
                for ( k = 1; k < splitFace2Ref.getBoundariesList().size(); k++ ) {
                    /// BORROW: result of `CircularArrayList.get`; valid in this method.
                    _PolyhedralBoundedSolidLoop ringRef =
                        splitFace2Ref.getBoundariesList().get(k);
                    if ( sides.side(ringRef) == 2 &&
                         PolyhedralBoundedSolidEulerOperators.lringmv(sRef,
                             ringRef, newFace2Ref, false) ) {
                        k--;
                    }
                }
            }
            if ( newfRef != null && oldfRef.getBoundariesList().size() >= 2 ) {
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
}
