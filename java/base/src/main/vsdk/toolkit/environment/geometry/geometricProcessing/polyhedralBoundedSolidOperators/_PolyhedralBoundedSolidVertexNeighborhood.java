//= References:                                                             =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =

package vsdk.toolkit.environment.geometry.geometricProcessing.polyhedralBoundedSolidOperators;

import java.util.ArrayList;
import java.util.function.Supplier;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.surface.InfinitePlane;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidNumericPolicy;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidHalfEdge;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidVertex;

/**
Neighbourhood of a vertex classified against a plane through it, following
section [MANT1988].14.5.2 and program [MANT1988].14.4. Problem
[MANT1988].15.4 observes that the vertex/face classifier of the set
operations is the same procedure as the splitter's; both build their
neighbourhood here (Fable5.2Analysis.md pending item 11) and keep their own
reclassification rules: [MANT1988].14.5 for the splitter, table
[MANT1988].15.3 (which depends on the operation) for the set operations.
*/
final class _PolyhedralBoundedSolidVertexNeighborhood
    extends _PolyhedralBoundedSolidOperator
{
    private _PolyhedralBoundedSolidVertexNeighborhood()
    {
    }

    /**
    Classifies the neighbourhood of `vtxRef` against `plane`. The loop turns
    with mirror(he).next(), so the sector of `heRef` (its face, between
    he.previous() and he) lies between the entry of the previous half-edge
    and the entry of `heRef`: an entry for the far end of each edge, preceded
    by an entry for the bisector of the sector when the sector is reflex.
    Convex and flat sectors are bounded by their two edge entries; a
    reflex one is split by its bisector into two sectors narrower than a
    half-turn, as the book requires. Edge entries that lie on the plane are
    tagged INPLANE_EDGE.
    @param factory creates the entry type of the caller
    */
    /// BORROW: `vtxRef`: valid during the call.
    static <T extends _PolyhedralBoundedSolidSectorClassification>
    ArrayList<T> classify(_PolyhedralBoundedSolidVertex vtxRef,
        InfinitePlane plane, Supplier<T> factory)
    {
        ArrayList<T> neighbors = new ArrayList<T>();
        /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.next`, result of
        /// `_PolyhedralBoundedSolidVertex.getEmanatingHalfEdge`; valid in this method.
        _PolyhedralBoundedSolidHalfEdge heRef = vtxRef.getEmanatingHalfEdge();
        T c;

        do {
            if ( isReflexSector(heRef) ) {
                Vector3Dd bisect = inwardReflexBisector(heRef);
                c = factory.get();
                c.setSector(heRef);
                c.setClassification(compareToZero(plane.pointDistance(bisect)));
                c.setWide(true);
                c.setPosition(new Vector3Dd(bisect));
                c.setSituation(
                    _PolyhedralBoundedSolidSectorClassification.CROSSING_EDGE);
                neighbors.add(c);
            }
            Vector3Dd far = heRef.next().getStartingVertex().getPosition();
            c = factory.get();
            c.setSector(heRef);
            c.setClassification(compareToZero(plane.pointDistance(far)));
            c.setWide(false);
            c.setPosition(new Vector3Dd(far));
            c.setSituation(c.getClassification() == _PolyhedralBoundedSolidSectorClassification.ON
                ? _PolyhedralBoundedSolidSectorClassification.INPLANE_EDGE
                : _PolyhedralBoundedSolidSectorClassification.UNDEFINED);
            neighbors.add(c);
            heRef = heRef.mirrorHalfEdge().next();
        } while ( heRef != vtxRef.getEmanatingHalfEdge() );

        return neighbors;
    }

    /**
    True when the face sector at he.startingVertex, between he.previous()
    and he, is reflex: (next - v) x (prev - v) points against the face
    normal (loops run counterclockwise about the normal). A flat sector (a
    vertex inserted inside an edge) is not: its two edge entries already
    bound it, and a bisector sample there lies on the plane whenever the
    face crosses it, which the edge reclassification would then turn into a
    spurious entry. The test compares the sine of the angle, so it does not
    depend on the size of the model.
    */
    /// BORROW: `heRef`: valid during the call.
    static boolean isReflexSector(_PolyhedralBoundedSolidHalfEdge heRef)
    {
        Vector3Dd v = heRef.getStartingVertex().getPosition();
        Vector3Dd a = heRef.next().getStartingVertex().getPosition().subtract(v);
        Vector3Dd b = heRef.previous().getStartingVertex().getPosition().subtract(v);
        Vector3Dd n = heRef.getParentLoop().getParentFace().getContainingPlane()
            .getNormal();
        Vector3Dd axb = a.crossProduct(b);

        if ( axb.length() <= numericContext.unitVectorTolerance() *
                 a.length() * b.length() ) {
            return false;
        }
        return axb.dotProduct(n) < 0.0;
    }

    /**
    A point on the bisector of the reflex face corner at
    `heRef.startingVertex`, inside the face, at half the length of the shorter
    of its two edges: only its side of a plane through the vertex is used,
    and at that distance the comparison with the tolerance is relative to
    the local size of the model. For a reflex corner the sum of the two
    unit edge directions points out of the face, so it is negated.
    */
    /// BORROW: `heRef`: valid during the call.
    static Vector3Dd inwardReflexBisector(_PolyhedralBoundedSolidHalfEdge heRef)
    {
        Vector3Dd v = heRef.getStartingVertex().getPosition();
        Vector3Dd toNext = heRef.next().getStartingVertex().getPosition().subtract(v);
        Vector3Dd toPrevious =
            heRef.previous().getStartingVertex().getPosition().subtract(v);
        double reach = 0.5 * Math.min(toNext.length(), toPrevious.length());
        Vector3Dd a = unit(toNext);
        Vector3Dd b = unit(toPrevious);
        Vector3Dd sum = a.add(b);

        if ( sum.length() <= numericContext.unitVectorTolerance() ) {
            // Straight angle: any inward normal works.
            sum = heRef.getParentLoop().getParentFace().getContainingPlane().getNormal()
                .crossProduct(a).multiply(-1.0);
        }
        return v.subtract(unit(sum).multiply(reach));
    }

    private static Vector3Dd unit(Vector3Dd v)
    {
        double length = v.length();
        return length > 0.0 ? v.multiply(1.0 / length) : v;
    }

    private static int compareToZero(double value)
    {
        return PolyhedralBoundedSolidNumericPolicy.compareToZero(value,
            numericContext);
    }
}
