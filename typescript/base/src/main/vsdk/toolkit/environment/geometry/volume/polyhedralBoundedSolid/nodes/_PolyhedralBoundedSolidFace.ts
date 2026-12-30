//= References:                                                             =
//= [GLAS1989] Glassner, Andrew. "An introduction to ray tracing",          =
//=     Academic Press, 1989.                                               =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =

import { CircularArrayList } from "../../../../../common/dataStructures/CircularArrayList.js";
import { FundamentalEntity } from "../../../../../common/FundamentalEntity.js";
import type { ArrayLinkable } from "../../../../../common/dataStructures/ArrayLinkable.js";
import { Vector3Dd } from "../../../../../mathCore/linealAlgebra/Vector3Dd.js";
import { ArrayListOfDoubles } from "../../../../../common/dataStructures/ArrayListOfDoubles.js";
import { Geometry } from "../../../Geometry.js";
import type { PolyhedralBoundedSolid } from "../PolyhedralBoundedSolid.js";
import { PolyhedralBoundedSolidNumericPolicy } from "../PolyhedralBoundedSolidNumericPolicy.js";
import { InfinitePlane } from "../../../surface/InfinitePlane.js";
import { ComputationalGeometry } from "../../../../../processing/ComputationalGeometry.js";
import type { _PolyhedralBoundedSolidHalfEdge } from "./_PolyhedralBoundedSolidHalfEdge.js";
import type { _PolyhedralBoundedSolidLoop } from "./_PolyhedralBoundedSolidLoop.js";
import type { _PolyhedralBoundedSolidVertex } from "./_PolyhedralBoundedSolidVertex.js";

/**
As noted in [MANT1988].10.2.1, class `_PolyhedralBoundedSolidFace` represents
one planar face of the polyhedron represented by the half-edge data
structure in a `PolyhedralBoundedSolid`. A face is defined as a planar
polygon whose interior is connected, considering that could be convex or
concave, with or without holes (but without "islands", in which case there
are more than one polygon), and based in this, a polygon can have more than
one polygonal boundary.

Note that in current implementation, the first loop in the list of boundaries
is the outer boundary, and the others are "rings" or hole loops.

Note that in the sake of simplify and eficiency current programming
implementation of this class exhibit public access attributes. It is important
to note that those attributes will only be accessed directly from related
classes in the same package
(vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes) and
from methods in the `PolyhedralBoundedSolid` class, and that they should
not be used from outer classes.
*/
export class _PolyhedralBoundedSolidFace extends FundamentalEntity implements ArrayLinkable {
    /// Place of this element in the list that holds it, kept up to date by
    /// the list (see `ArrayLinkable`).
    /// BORROW: the list that holds this node; only compared
    private listOwnerRef: object | null = null;
    private listIndex = -1;

    /// BORROW (return): list that last recorded this element, or null; only to compare it
    public getListOwner(): object | null {
        return this.listOwnerRef;
    }

    public getListIndex(): number {
        return this.listIndex;
    }

    /// BORROW: `ownerRef`: list that holds this element, or null; only compared
    public setListSlot(ownerRef: object | null, index: number): void {
        this.listOwnerRef = ownerRef;
        this.listIndex = index;
    }

    /// Defined as presented in [MANT1988].10.2.1
    private id!: number;

    /// Defined as presented in [MANT1988].10.2.1
    /// BORROW: solid that owns this face; updated when the face moves to another solid
    private parentSolidRef!: PolyhedralBoundedSolid;

    /// Each face should have at least one loop, corresponding to the
    /// external boundary. Each subsequent loop will be interpreted as a ring.
    /// Defined as presented in [MANT1988].10.2.1
    /// OWN: elements released with the face
    private boundariesList!: CircularArrayList<_PolyhedralBoundedSolidLoop>;

    //=================================================================

    /// BORROW: `parentRef`: solid that owns this face; updated when the face moves to another solid
    public constructor(parentRef: PolyhedralBoundedSolid, id: number) {
        super();
        this.init(parentRef, id);
    }

    /// BORROW: `parentRef`: kept in attribute `parentSolidRef`
    private init(parentRef: PolyhedralBoundedSolid, id: number): void {
        this.id = id;
        this.parentSolidRef = parentRef;
        this.parentSolidRef.getPolygonsList().add(this);
        this.boundariesList = new CircularArrayList<_PolyhedralBoundedSolidLoop>();
    }

    /// BORROW: `loopRef`: valid during the call
    private static boundaryLoopAreaMagnitude(loopRef: _PolyhedralBoundedSolidLoop | null): number {
        /// BORROW: result of `_PolyhedralBoundedSolidLoop.getBoundaryStartHalfEdge`; valid in this function
        let startRef: _PolyhedralBoundedSolidHalfEdge;
        /// BORROW: `startRef`, result of `_PolyhedralBoundedSolidHalfEdge.next`; valid in this function
        let heRef: _PolyhedralBoundedSolidHalfEdge;
        let normalAccumulator: Vector3Dd;

        if (loopRef === null || loopRef.getBoundaryStartHalfEdge() === null) {
            return 0.0;
        }

        startRef = loopRef.getBoundaryStartHalfEdge()!;
        heRef = startRef;
        normalAccumulator = new Vector3Dd();
        do {
            const p = heRef.getStartingVertex().getPosition();
            const q = heRef.next()!.getStartingVertex().getPosition();

            normalAccumulator = normalAccumulator.add(
                new Vector3Dd(
                    (p.y() - q.y()) * (p.z() + q.z()),
                    (p.z() - q.z()) * (p.x() + q.x()),
                    (p.x() - q.x()) * (p.y() + q.y()),
                ),
            );
            heRef = heRef.next()!;
        } while (heRef !== startRef);

        return normalAccumulator.length();
    }

    /// ARENA (return): loop of the `boundariesList` of its face; released with the solid
    private selectLoopForPlaneCalculation(): _PolyhedralBoundedSolidLoop | null {
        /// BORROW: result of `CircularArrayList.get`, `candidateRef`; valid in this function
        let selectedLoopRef: _PolyhedralBoundedSolidLoop | null;
        let i: number;
        let maxAreaMagnitude: number;

        if (this.boundariesList.size() < 1) {
            return null;
        }

        selectedLoopRef = this.boundariesList.get(0);
        maxAreaMagnitude = _PolyhedralBoundedSolidFace.boundaryLoopAreaMagnitude(selectedLoopRef);

        for (i = 1; i < this.boundariesList.size(); i++) {
            /// BORROW: result of `CircularArrayList.get`; valid in this function
            const candidateRef = this.boundariesList.get(i);
            const candidateAreaMagnitude = _PolyhedralBoundedSolidFace.boundaryLoopAreaMagnitude(candidateRef);
            if (candidateAreaMagnitude > maxAreaMagnitude) {
                maxAreaMagnitude = candidateAreaMagnitude;
                selectedLoopRef = candidateRef;
            }
        }

        return selectedLoopRef;
    }

    /**
    Find the halfedge from vertex `vn1` to vertex `vn2`.
    Returns null if halfedge not found, or current founded halfedge otherwise.
    Build based over function `fhe` in program [MANT1988].11.9.

    Java overload `findHalfEdge(int vn1)`: find the first halfedge originating
    from vertex `vn1`. Returns null if halfedge not found, or current founded
    halfedge otherwise.
    @param vn1
    @param vn2
    @return requested half edge
    */
    /// ARENA (return): half-edge of the `halfEdgesList` of its loop; released with the solid
    public findHalfEdge(vn1: number, vn2?: number): _PolyhedralBoundedSolidHalfEdge | null {
        /// BORROW: result of `CircularArrayList.get`; valid in this function
        let loopRef: _PolyhedralBoundedSolidLoop;
        /// BORROW: result of `_PolyhedralBoundedSolidLoop.halfEdgeVertices`, result of
        /// `_PolyhedralBoundedSolidLoop.firstHalfEdgeAtVertex`; valid in this function
        let heRef: _PolyhedralBoundedSolidHalfEdge | null;
        let i: number;

        if (vn2 !== undefined) {
            for (i = 0; i < this.boundariesList.size(); i++) {
                loopRef = this.boundariesList.get(i)!;
                heRef = loopRef.halfEdgeVertices(vn1, vn2);
                if (heRef !== null) {
                    return heRef;
                }
            }
            return null;
        }

        for (i = 0; i < this.boundariesList.size(); i++) {
            loopRef = this.boundariesList.get(i)!;
            heRef = loopRef.firstHalfEdgeAtVertex(vn1);
            if (heRef !== null) {
                return heRef;
            }
        }
        return null;
    }

    /// OWN (return): new object; the caller owns it
    public getContainingPlane(): InfinitePlane | null {
        const numericContext = PolyhedralBoundedSolidNumericPolicy.forFace(this);
        /// OWN: returned to the caller
        let plane = this.calculatePlaneByNewell(numericContext.bigEpsilon());
        if (plane === null) {
            plane = this.calculatePlaneByCorner(numericContext.bigEpsilon());
        }
        return plane;
    }

    /**
    Computes the face plane using the Newell method: accumulates the sum of
    (p_i - p_{i+1}) x (p_i + p_{i+1}) / 2 over all loop vertices to obtain a
    normal proportional to the signed area, then uses the vertex centroid as the
    reference point.  More robust than picking three vertices for non-convex or
    nearly-degenerate faces produced by boolean operations.
    @param tolerance degenerate-face threshold; returns null when the computed
    normal length is at or below this value.
    @return a plane containing the face, or null when the face is degenerate.
    */
    /// OWN (return): new object; the caller owns it
    private calculatePlaneByNewell(tolerance: number): InfinitePlane | null {
        /// BORROW: result of `_PolyhedralBoundedSolidLoop.getBoundaryStartHalfEdge`, result of
        /// `_PolyhedralBoundedSolidHalfEdge.next`; valid in this function
        let heRef: _PolyhedralBoundedSolidHalfEdge;
        let p: Vector3Dd;
        let q: Vector3Dd;

        /// BORROW: result of `_PolyhedralBoundedSolidFace.selectLoopForPlaneCalculation`; valid in this function
        const loopRef = this.selectLoopForPlaneCalculation();
        if (loopRef === null || loopRef.getBoundaryStartHalfEdge() === null) {
            return null;
        }

        heRef = loopRef.getBoundaryStartHalfEdge()!;
        /// BORROW: `heRef`; valid in this function
        const startRef = heRef;
        let nx = 0.0;
        let ny = 0.0;
        let nz = 0.0;
        let cx = 0.0;
        let cy = 0.0;
        let cz = 0.0;
        let count = 0;

        do {
            p = heRef.getStartingVertex().getPosition();
            q = heRef.next()!.getStartingVertex().getPosition();
            nx += (p.y() - q.y()) * (p.z() + q.z());
            ny += (p.z() - q.z()) * (p.x() + q.x());
            nz += (p.x() - q.x()) * (p.y() + q.y());
            cx += p.x();
            cy += p.y();
            cz += p.z();
            count++;
            heRef = heRef.next()!;
        } while (heRef !== startRef);

        if (count < 3) {
            return null;
        }

        let normal = new Vector3Dd(nx, ny, nz);
        const length = normal.length();
        if (length <= tolerance) {
            return null;
        }
        // The Newell normal measures twice the area. Vector3Dd.normalized()
        // leaves vectors shorter than VSDK.EPSILON unchanged, so a face of a
        // model at 10^-3 got a plane with a normal of length 10^-6 and every
        // distance to it shrank a millionfold. Normalize explicitly.
        normal = normal.multiply(1.0 / length);

        const centroid = new Vector3Dd(cx / count, cy / count, cz / count);
        return new InfinitePlane(normal, centroid);
    }

    /**
    @deprecated Kept for git-history reference; replaced by calculatePlaneByNewell.
    Current implementation takes in to account only the first loop.
    @return a plane containing the face, or null when it cannot be calculated.
    */
    /// OWN (return): new object; the caller owns it
    private calculatePlaneByCorner(tolerance: number): InfinitePlane | null {
        const numericContext = PolyhedralBoundedSolidNumericPolicy.forFace(this);
        const nonColinearDotTolerance = numericContext.coplanarDotTolerance();
        /// BORROW: result of `_PolyhedralBoundedSolidLoop.getBoundaryStartHalfEdge`, result of
        /// `_PolyhedralBoundedSolidHalfEdge.next`, `heInferiorRef`, result of
        /// `_PolyhedralBoundedSolidHalfEdge.previous`; valid in this function
        let heRef: _PolyhedralBoundedSolidHalfEdge | null;
        let p0 = new Vector3Dd();
        let p1: Vector3Dd;
        let a = new Vector3Dd();
        let b = new Vector3Dd();
        let n1: Vector3Dd;
        let temp: Vector3Dd;
        let readyVecA: boolean;
        let readyVecB: boolean;
        let dotP: number;
        //domPlane: 1=xy, 2=xz, 3=yz
        let domPlane: number;
        let vPrev: Vector3Dd;
        let vNext = new Vector3Dd();

        if (this.boundariesList.size() < 1) {
            return null;
        }
        /// BORROW: result of `_PolyhedralBoundedSolidFace.selectLoopForPlaneCalculation`; valid in this function
        const loopRef = this.selectLoopForPlaneCalculation();
        if (loopRef === null) {
            return null;
        }
        heRef = loopRef.getBoundaryStartHalfEdge();
        if (heRef === null) {
            // Loop without starting halfedge
            return null;
        }
        /// BORROW: `heRef`; valid in this function
        const heStartRef = heRef;

        // Calculate temporal normal (the sense may not be the correct), to find
        // the dominant plane.
        // The superior point is calculated too.
        readyVecA = false;
        readyVecB = false;

        do {
            //Obtain any two non collinear vectors
            p0 = heRef!.getStartingVertex().getPosition();
            p1 = heRef!.next()!.getStartingVertex().getPosition();
            temp = p1.subtract(p0);
            if (!readyVecA) {
                if (temp.length() > tolerance) {
                    a = new Vector3Dd(temp);
                    a = a.normalized();
                    readyVecA = true;
                }
            } else if (!readyVecB) {
                if (temp.length() > tolerance) {
                    temp = temp.normalized();
                    dotP = Math.abs(temp.dotProduct(a));
                    if (dotP < 1 - nonColinearDotTolerance) {
                        b = new Vector3Dd(temp);
                        readyVecB = true;
                    }
                }
            }
            heRef = heRef!.next();
        } while (heRef !== heStartRef && !readyVecB);
        if (a.length() === 0 || b.length() === 0) {
            // Any vector is zero.
            return null;
        }
        n1 = a.crossProduct(b); //Temporal normal.
        // Special case: triangle
        if (loopRef.getHalfEdgesList().size() === 3) {
            n1 = n1.normalized();
            return new InfinitePlane(n1, p0);
        }
        //Test for dominant plane.
        //domPlane: 1=xy, 2=xz, 3=yz
        if (Math.abs(n1.z()) > Math.abs(n1.x())) {
            if (Math.abs(n1.z()) > Math.abs(n1.y())) {
                domPlane = 1;
            } else {
                domPlane = 2;
            }
        } else if (Math.abs(n1.x()) > Math.abs(n1.y())) {
            domPlane = 3;
        } else {
            domPlane = 2;
        }
        //Find inferior point of face, given the dominant plane.
        heRef = loopRef.getBoundaryStartHalfEdge();
        /// BORROW: `heRef`; valid in this function
        let heInferiorRef = heRef!;
        heRef = heRef!.next();
        while (heRef !== heStartRef) {
            p0 = heRef!.getStartingVertex().getPosition();
            switch (domPlane) {
                case 1: //xy plane
                    if (p0.y() < heInferiorRef.getStartingVertex().getPosition().y()) {
                        heInferiorRef = heRef!;
                    }
                    break;
                case 2: //xz plane
                    if (p0.z() < heInferiorRef.getStartingVertex().getPosition().z()) {
                        heInferiorRef = heRef!;
                    }
                    break;
                case 3: //yz plane
                    if (p0.z() < heInferiorRef.getStartingVertex().getPosition().z()) {
                        heInferiorRef = heRef!;
                    }
                    break;
            }
            heRef = heRef!.next();
        }
        // Find next and previous vectors from inferior point(previously found)
        // to calculate the plane.
        heRef = heInferiorRef;
        p0 = heInferiorRef.getStartingVertex().getPosition();
        do {
            heRef = heRef!.next();
            p1 = heRef!.getStartingVertex().getPosition();
            vNext = p1.subtract(p0);
            if (vNext.length() > tolerance) {
                vNext = vNext.normalized();
                break;
            }
        } while (heRef !== heInferiorRef);
        heRef = heInferiorRef;
        do {
            // The previous vector should not be collinear with the first one found.
            heRef = heRef!.previous();
            p1 = heRef!.getStartingVertex().getPosition();
            vPrev = p1.subtract(p0);
            if (vPrev.length() > tolerance) {
                vPrev = vPrev.normalized();
                dotP = Math.abs(vPrev.dotProduct(vNext));
                if (dotP < 1 - nonColinearDotTolerance) {
                    break;
                }
            }
        } while (heRef !== heInferiorRef);
        n1 = vNext.crossProduct(vPrev);
        return new InfinitePlane(n1, p0);
    }

    /**
    @coord: 1 means drop x, 2 means drop y and 3 means drop z
    */
    private dropCoordinate(input: Vector3Dd, coord: number): Vector3Dd {
        switch (coord) {
            case 1:
                // Drop X
                return new Vector3Dd(input.y(), input.z(), 0);
            case 2:
                // Drop Y
                return new Vector3Dd(input.x(), input.z(), 0);
            case 3:
            default:
                // Drop Z
                return new Vector3Dd(input.x(), input.y(), 0);
        }
    }

    /**
    Given a point p in the containing plane of this face, the method returns:
    @param p
    @param tolerance
    @return Geometry.OUTSIDE if point is outside polygon, Geometry.LIMIT if
    its in the polygon border, Geometry.INSIDE if point is inside border.
    PRE:
    - Polygon is planar
    - Point p is in the containing plane
    The structure of this algorithm follows the one outlined in
    [GLAS1989].2.3.2. with a little variation in the handlig of `sh`
    which allows this code to manage internal loops.

    Functionally, this is equivalent to procedure `contfv` proposed at
    problem [MANT1988].13.3.

    Java overload with a caller-supplied plane: variant that reuses a
    caller-supplied containing plane instead of recomputing it. Read-only
    analysis passes (point classification) test many points against the same
    unchanged face, so precomputing the plane once and threading it here avoids
    a full Newell recompute (plus tolerance-context rebuild) per point. The
    supplied plane must be `this` face's containing plane (or null to fall
    back to recomputation).
    @param planeRef precomputed containing plane for this face, or null.
    */
    /// BORROW: `planeRef`: valid during the call
    public testPointInside(p: Vector3Dd, tolerance: number, planeRef?: InfinitePlane | null): number {
        if (planeRef === undefined) {
            return this.testPointInsideDetailed(p, tolerance).status();
        }
        return this.testPointInsideDetailed(p, tolerance, planeRef).status();
    }

    /// BORROW: `planeRef`: valid during the call
    public testPointInsideDetailed(
        p: Vector3Dd,
        tolerance: number,
        planeRef?: InfinitePlane | null,
    ): PointInsideResult {
        if (planeRef === undefined) {
            return this.testPointInsideDetailed(p, tolerance, this.getContainingPlane());
        }

        let nc: number; // Number of crossings
        let sh: number; // Sign holder for vertex crossings
        let nsh: number; // Next sign holder for vertex crossings

        //-----------------------------------------------------------------
        //- 1. For all vertices in face, project them in to dominant
        //- coordinate's plane
        const polygon2Du = new ArrayListOfDoubles(100);
        const polygon2Dv = new ArrayListOfDoubles(100);
        const polygon2Dh: _PolyhedralBoundedSolidHalfEdge[] = [];
        const polygon2Dvv: _PolyhedralBoundedSolidVertex[] = [];
        let u: number;
        let v: number;
        let projectedPoint: Vector3Dd;
        let dominantCoordinate: number;
        let i: number;

        if (planeRef === null) {
            planeRef = this.getContainingPlane();
        }
        const n = planeRef!.getNormal();

        if (Math.abs(n.x()) >= Math.abs(n.y()) && Math.abs(n.x()) >= Math.abs(n.z())) {
            dominantCoordinate = 1;
        } else if (Math.abs(n.y()) >= Math.abs(n.x()) && Math.abs(n.y()) >= Math.abs(n.z())) {
            dominantCoordinate = 2;
        } else {
            dominantCoordinate = 3;
        }

        /// BORROW: result of `_PolyhedralBoundedSolidLoop.getBoundaryStartHalfEdge`, result of
        /// `_PolyhedralBoundedSolidHalfEdge.next`; valid in this function
        let heRef: _PolyhedralBoundedSolidHalfEdge | null;

        for (i = 0; i < this.boundariesList.size(); i++) {
            /// BORROW: `heRef`; valid in this function
            let heOldRef: _PolyhedralBoundedSolidHalfEdge;

            /// BORROW: result of `CircularArrayList.get`; valid in this function
            const loopRef = this.boundariesList.get(i)!;
            heRef = loopRef.getBoundaryStartHalfEdge();
            if (heRef === null) {
                // Loop without starting halfedge
                return new PointInsideResult(Geometry.OUTSIDE);
            }
            /// BORROW: `heRef`; valid in this function
            const heStartRef = heRef;
            do {
                if (Vector3Dd.distance(p, heRef.getStartingVertex().getPosition()) < 2 * tolerance) {
                    return new PointInsideResult(Geometry.LIMIT);
                }

                projectedPoint = this.dropCoordinate(heRef.getStartingVertex().getPosition(), dominantCoordinate);
                polygon2Du.add(projectedPoint.x());
                polygon2Dv.add(projectedPoint.y());
                polygon2Dh.push(heRef);
                heOldRef = heRef;
                polygon2Dvv.push(heRef.getStartingVertex());
                heRef = heRef.next();
                if (heRef === null) {
                    // Loop is not closed!
                    return new PointInsideResult(Geometry.OUTSIDE);
                }
                projectedPoint = this.dropCoordinate(heRef.getStartingVertex().getPosition(), dominantCoordinate);
                polygon2Du.add(projectedPoint.x());
                polygon2Dv.add(projectedPoint.y());
                polygon2Dvv.push(heRef.getStartingVertex());

                if (Vector3Dd.distance(p, heRef.getStartingVertex().getPosition()) < 2 * tolerance) {
                    return new PointInsideResult(Geometry.LIMIT);
                }

                if (
                    ComputationalGeometry.lineSegmentContainmentTest(
                        heOldRef.getStartingVertex().getPosition(),
                        heRef.getStartingVertex().getPosition(),
                        p,
                        tolerance,
                    ) === Geometry.LIMIT
                ) {
                    return new PointInsideResult(Geometry.LIMIT);
                }
            } while (heRef !== heStartRef);
        }

        projectedPoint = this.dropCoordinate(p, dominantCoordinate);
        u = projectedPoint.x();
        v = projectedPoint.y();

        //-----------------------------------------------------------------
        //- 2. Translate the 2D polygon such that the intersection point is
        //- in the origin
        for (i = 0; i < polygon2Du.size(); i++) {
            let val: number;
            val = polygon2Du.get(i) - u;
            polygon2Du.set(i, val);
            val = polygon2Dv.get(i) - v;
            polygon2Dv.set(i, val);
        }
        nc = 0;

        //-----------------------------------------------------------------
        //- 3. Iterate edges
        let ua: number;
        let va: number;
        let ub: number;
        let vb: number;

        for (i = 0; i < polygon2Du.size() - 1; i += 2) {
            // This iteration tests the line segment (ua, va) - (ub, vb)
            ua = polygon2Du.get(i);
            va = polygon2Dv.get(i);
            ub = polygon2Du.get(i + 1);
            vb = polygon2Dv.get(i + 1);

            // Note that testing line is (y = 0), so "segment crossed" can be
            // detected as a sign change in the v dimension.

            // First, calculate the va and vb signs in sh and nsh respectively
            if (va < 0) {
                sh = -1;
            } else {
                sh = 1;
            }
            if (vb < 0) {
                nsh = -1;
            } else {
                nsh = 1;
            }

            // If a sign change in the v dimension occurs, then report cross...
            if (sh !== nsh) {
                // But taking into account the special case crossing occurring
                // over a vertex
                if (ua >= 0 && ub >= 0) {
                    nc++;
                } else if (ua >= 0 || ub >= 0) {
                    if (ua - (va * (ub - ua)) / (vb - va) > 0) {
                        nc++;
                    }
                }
            }
        }

        if (nc % 2 === 1) {
            return new PointInsideResult(Geometry.INSIDE);
        }

        return new PointInsideResult(Geometry.OUTSIDE);
    }

    public revert(): void {
        let i: number;

        for (i = 0; i < this.boundariesList.size(); i++) {
            this.boundariesList.get(i)!.revert();
        }
    }

    public override toString(): string {
        let msg: string;

        msg = "Face id [" + this.id + "], " + this.boundariesList.size() + " loops.";

        return msg;
    }

    public getId(): number {
        return this.id;
    }

    public setId(value: number): void {
        this.id = value;
    }

    /// BORROW (return): solid that owns this face; updated when the face moves to another solid
    public getParentSolid(): PolyhedralBoundedSolid {
        return this.parentSolidRef;
    }

    /// BORROW: `valueRef`: solid that owns this face; updated when the face moves to another solid
    public setParentSolid(valueRef: PolyhedralBoundedSolid): void {
        this.parentSolidRef = valueRef;
    }

    public getBoundariesList(): CircularArrayList<_PolyhedralBoundedSolidLoop> {
        return this.boundariesList;
    }
}

export namespace _PolyhedralBoundedSolidFace {
    export class PointInsideResult {
        private readonly statusValue: number;

        public constructor(status: number) {
            this.statusValue = status;
        }

        public status(): number {
            return this.statusValue;
        }
    }
}

export const PointInsideResult = _PolyhedralBoundedSolidFace.PointInsideResult;
export type PointInsideResult = _PolyhedralBoundedSolidFace.PointInsideResult;
