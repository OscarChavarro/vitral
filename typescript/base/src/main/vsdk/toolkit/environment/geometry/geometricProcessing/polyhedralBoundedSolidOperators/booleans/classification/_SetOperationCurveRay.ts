//= References:                                                             =
//= [MANT1986] Mantyla Martti. "Boolean Operations of 2-Manifolds through   =
//=     Vertex Neighborhood Classification". ACM Transactions on Graphics,  =
//=     Vol. 5, No. 1, January 1986, pp. 1-29.                              =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =

import { Vector3Dd } from "../../../../../../common/linealAlgebra/Vector3Dd.js";
import { _PolyhedralBoundedSolidFace } from "../../../../volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.js";
import { _PolyhedralBoundedSolidHalfEdge } from "../../../../volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.js";

/**
The intersection curve as it leaves one contact point of the two solids in
one direction. The neighborhood classifier ([MANT1988] Sec. 15.6) creates
the rays and leaves on each solid one half of a null edge for each of them;
connect ([MANT1988] Sec. 15.7) joins that half with the one of the ray that
comes back along the same segment.

<p>The arrays have one element for each solid: {@link #A} and {@link #B}.</p>
*/
export class _SetOperationCurveRay {
    public static readonly A = 0;
    public static readonly B = 1;

    /** Kinds of segment the ray runs along, in order of preference. */
    public static readonly ALONG_EDGE_OF_A = 0;
    public static readonly ALONG_EDGE_OF_B = 1;
    public static readonly ACROSS_TWO_FACES = 2;

    /** Contact point and unit direction. */
    public readonly position: Vector3Dd;
    public readonly direction: Vector3Dd;

    /**
    Place on each neighborhood: index of the spoke the ray runs along, or of
    the sector it crosses, and whether it is a spoke.
    */
    public readonly place: number[] = new Array<number>(2).fill(0);
    public readonly alongSpoke: boolean[] = new Array<boolean>(2).fill(false);

    /** Counterclockwise angle from the spoke of the sector, inside it. */
    public readonly angle: number[] = new Array<number>(2).fill(0);

    /**
    Side of the surface of each solid just before and just after the ray,
    walking around the contact point: true when that part of the surface is
    counted as inside the other solid.
    */
    public readonly insideBefore: boolean[] = new Array<boolean>(2).fill(false);
    public readonly insideAfter: boolean[] = new Array<boolean>(2).fill(false);

    /** Segment: kind, and identifiers of its edge or of its two faces. */
    public segmentKind = 0;
    public segmentId1 = 0;
    public segmentId2 = 0;

    /** Half of the null edge left for this ray on each solid. */
    public readonly end: (_PolyhedralBoundedSolidHalfEdge | null)[] = new Array<_PolyhedralBoundedSolidHalfEdge | null>(
        2,
    ).fill(null);

    /** Faces crossed, for segments of kind {@link #ACROSS_TWO_FACES}. */
    public readonly face: (_PolyhedralBoundedSolidFace | null)[] = new Array<_PolyhedralBoundedSolidFace | null>(
        2,
    ).fill(null);

    public constructor(position: Vector3Dd, direction: Vector3Dd) {
        this.position = position;
        this.direction = direction;
    }
}
