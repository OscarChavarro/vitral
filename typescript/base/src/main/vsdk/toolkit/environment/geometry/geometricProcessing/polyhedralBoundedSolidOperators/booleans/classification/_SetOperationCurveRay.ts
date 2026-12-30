//= References:                                                             =
//= [MANT1986] Mantyla Martti. "Boolean Operations of 2-Manifolds through   =
//=     Vertex Neighborhood Classification". ACM Transactions on Graphics,  =
//=     Vol. 5, No. 1, January 1986, pp. 1-29.                              =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =

import { Vector3Dd } from "../../../../../../mathCore/linealAlgebra/Vector3Dd.js";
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
    private readonly position: Vector3Dd;
    private readonly direction: Vector3Dd;

    /**
    Place on each neighborhood: index of the spoke the ray runs along, or of
    the sector it crosses, and whether it is a spoke.
    */
    private readonly place: number[] = new Array<number>(2).fill(0);
    private readonly alongSpoke: boolean[] = new Array<boolean>(2).fill(false);

    /** Counterclockwise angle from the spoke of the sector, inside it. */
    private readonly angle: number[] = new Array<number>(2).fill(0);

    /**
    Side of the surface of each solid just before and just after the ray,
    walking around the contact point: true when that part of the surface is
    counted as inside the other solid.
    */
    private readonly insideBefore: boolean[] = new Array<boolean>(2).fill(false);
    private readonly insideAfter: boolean[] = new Array<boolean>(2).fill(false);

    /** Segment: kind, and identifiers of its edge or of its two faces. */
    private segmentKind = 0;
    private segmentId1 = 0;
    private segmentId2 = 0;

    /** Half of the null edge left for this ray on each solid. */
    /// ARENA: half-edges of the operand solids, one of each; released with their solid
    private readonly endRef: (_PolyhedralBoundedSolidHalfEdge | null)[] =
        new Array<_PolyhedralBoundedSolidHalfEdge | null>(2).fill(null);

    /** Faces crossed, for segments of kind {@link #ACROSS_TWO_FACES}. */
    /// ARENA: faces of the operand solids, one of each; released with their solid
    private readonly faceRef: (_PolyhedralBoundedSolidFace | null)[] = new Array<_PolyhedralBoundedSolidFace | null>(
        2,
    ).fill(null);

    public constructor(position: Vector3Dd, direction: Vector3Dd) {
        this.position = position;
        this.direction = direction;
    }

    public getPosition(): Vector3Dd {
        return this.position;
    }

    public getDirection(): Vector3Dd {
        return this.direction;
    }

    /// BORROW (return): attribute `place`
    public getPlace(): number[] {
        return this.place;
    }

    /// BORROW (return): attribute `alongSpoke`
    public getAlongSpoke(): boolean[] {
        return this.alongSpoke;
    }

    /// BORROW (return): attribute `angle`
    public getAngle(): number[] {
        return this.angle;
    }

    /// BORROW (return): attribute `insideBefore`
    public getInsideBefore(): boolean[] {
        return this.insideBefore;
    }

    /// BORROW (return): attribute `insideAfter`
    public getInsideAfter(): boolean[] {
        return this.insideAfter;
    }

    public getSegmentKind(): number {
        return this.segmentKind;
    }

    public setSegmentKind(value: number): void {
        this.segmentKind = value;
    }

    public getSegmentId1(): number {
        return this.segmentId1;
    }

    public setSegmentId1(value: number): void {
        this.segmentId1 = value;
    }

    public getSegmentId2(): number {
        return this.segmentId2;
    }

    public setSegmentId2(value: number): void {
        this.segmentId2 = value;
    }

    /// BORROW (return): the two places of the attribute `endRef`; valid while this ray lives
    public getEnd(): (_PolyhedralBoundedSolidHalfEdge | null)[] {
        return this.endRef;
    }

    /// BORROW (return): the two places of the attribute `faceRef`; valid while this ray lives
    public getFace(): (_PolyhedralBoundedSolidFace | null)[] {
        return this.faceRef;
    }
}
