//= References:                                                             =
//= [MANT1986] Mantyla Martti. "Boolean Operations of 2-Manifolds through   =
//=     Vertex Neighborhood Classification". ACM Transactions on Graphics,  =
//=     Vol. 5, No. 1, January 1986, pp. 1-29.                              =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =

package vsdk.toolkit.environment.geometry.geometricProcessing.polyhedralBoundedSolidOperators;

import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidFace;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidHalfEdge;

/**
The intersection curve as it leaves one contact point of the two solids in
one direction. The neighborhood classifier ([MANT1988] Sec. 15.6) creates
the rays and leaves on each solid one half of a null edge for each of them;
connect ([MANT1988] Sec. 15.7) joins that half with the one of the ray that
comes back along the same segment.

<p>The arrays have one element for each solid: {@link #A} and {@link #B}.</p>
*/
final class _SetOperationCurveRay
{
    static final int A = 0;
    static final int B = 1;

    /** Kinds of segment the ray runs along, in order of preference. */
    static final int ALONG_EDGE_OF_A = 0;
    static final int ALONG_EDGE_OF_B = 1;
    static final int ACROSS_TWO_FACES = 2;

    /** Contact point and unit direction. */
    final Vector3Dd position;
    final Vector3Dd direction;

    /**
    Place on each neighborhood: index of the spoke the ray runs along, or of
    the sector it crosses, and whether it is a spoke.
    */
    final int[] place = new int[2];
    final boolean[] alongSpoke = new boolean[2];

    /** Counterclockwise angle from the spoke of the sector, inside it. */
    final double[] angle = new double[2];

    /**
    Side of the surface of each solid just before and just after the ray,
    walking around the contact point: true when that part of the surface is
    counted as inside the other solid.
    */
    final boolean[] insideBefore = new boolean[2];
    final boolean[] insideAfter = new boolean[2];

    /** Segment: kind, and identifiers of its edge or of its two faces. */
    int segmentKind;
    int segmentId1;
    int segmentId2;

    /** Half of the null edge left for this ray on each solid. */
    final _PolyhedralBoundedSolidHalfEdge[] end =
        new _PolyhedralBoundedSolidHalfEdge[2];

    /** Faces crossed, for segments of kind {@link #ACROSS_TWO_FACES}. */
    final _PolyhedralBoundedSolidFace[] face =
        new _PolyhedralBoundedSolidFace[2];

    _SetOperationCurveRay(Vector3Dd position, Vector3Dd direction)
    {
        this.position = position;
        this.direction = direction;
    }
}
