//= References:                                                             =
//= [MANT1986] Mantyla Martti. "Boolean Operations of 2-Manifolds through   =
//=     Vertex Neighborhood Classification". ACM Transactions on Graphics,  =
//=     Vol. 5, No. 1, January 1986, pp. 1-29.                              =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =

package vsdk.toolkit.environment.geometry.geometricProcessing.polyhedralBoundedSolidOperators;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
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
    private final Vector3Dd position;
    private final Vector3Dd direction;

    /**
    Place on each neighborhood: index of the spoke the ray runs along, or of
    the sector it crosses, and whether it is a spoke.
    */
    private final int[] place = new int[2];
    private final boolean[] alongSpoke = new boolean[2];

    /** Counterclockwise angle from the spoke of the sector, inside it. */
    private final double[] angle = new double[2];

    /**
    Side of the surface of each solid just before and just after the ray,
    walking around the contact point: true when that part of the surface is
    counted as inside the other solid.
    */
    private final boolean[] insideBefore = new boolean[2];
    private final boolean[] insideAfter = new boolean[2];

    /** Segment: kind, and identifiers of its edge or of its two faces. */
    private int segmentKind;
    private int segmentId1;
    private int segmentId2;

    /** Half of the null edge left for this ray on each solid. */
    /// ARENA: half-edges of the operand solids, one of each; released with their solid.
    private final _PolyhedralBoundedSolidHalfEdge[] endRef =
        new _PolyhedralBoundedSolidHalfEdge[2];

    /** Faces crossed, for segments of kind {@link #ACROSS_TWO_FACES}. */
    /// ARENA: faces of the operand solids, one of each; released with their solid.
    private final _PolyhedralBoundedSolidFace[] faceRef =
        new _PolyhedralBoundedSolidFace[2];

    _SetOperationCurveRay(Vector3Dd position, Vector3Dd direction)
    {
        this.position = position;
        this.direction = direction;
    }

    public Vector3Dd getPosition() {
        return position;
    }

    public Vector3Dd getDirection() {
        return direction;
    }

    /// BORROW (return): attribute `place`.
    public int[] getPlace() {
        return place;
    }

    /// BORROW (return): attribute `alongSpoke`.
    public boolean[] getAlongSpoke() {
        return alongSpoke;
    }

    /// BORROW (return): attribute `angle`.
    public double[] getAngle() {
        return angle;
    }

    /// BORROW (return): attribute `insideBefore`.
    public boolean[] getInsideBefore() {
        return insideBefore;
    }

    /// BORROW (return): attribute `insideAfter`.
    public boolean[] getInsideAfter() {
        return insideAfter;
    }

    public int getSegmentKind() {
        return segmentKind;
    }

    public void setSegmentKind(int value) {
        segmentKind = value;
    }

    public int getSegmentId1() {
        return segmentId1;
    }

    public void setSegmentId1(int value) {
        segmentId1 = value;
    }

    public int getSegmentId2() {
        return segmentId2;
    }

    public void setSegmentId2(int value) {
        segmentId2 = value;
    }

    /// BORROW (return): the two places of the attribute `endRef`; valid while this ray lives.
    public _PolyhedralBoundedSolidHalfEdge[] getEnd() {
        return endRef;
    }

    /// BORROW (return): the two places of the attribute `faceRef`; valid while this ray lives.
    public _PolyhedralBoundedSolidFace[] getFace() {
        return faceRef;
    }
}
