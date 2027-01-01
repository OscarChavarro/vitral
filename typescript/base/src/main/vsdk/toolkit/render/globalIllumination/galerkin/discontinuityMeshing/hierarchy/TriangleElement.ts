import { ColorRgb } from "../../../../../common/color/ColorRgb.js";
import { Vector2Dd } from "../../../../../mathCore/linealAlgebra/Vector2Dd.js";
import type { Vector3Dd } from "../../../../../mathCore/linealAlgebra/Vector3Dd.js";
import { DiscontinuitySegment } from "../discontinuities/DiscontinuitySegment.js";
import { PlanarPolygonClipper } from "../../../../../environment/geometry/geometricProcessing/polygonClippers/planarPolygonClipper/PlanarPolygonClipper.js";
import type { TriangleLink } from "../linking/TriangleLink.js";
import type { PatchMesh } from "./PatchMesh.js";

/**
A triangle of the element tree of one patch, with a constant radiance
(constant basis). Its vertices are kept in the frame of the patch (PatchFrame)
and in space. It owns its children (2 or 3, or none for a leaf) and the links
that have it as their receiver. It keeps the discontinuity segments of its
patch that cross its interior, clipped to it: they decide where it is split,
and an element without the segments of a source lies in one shadow region of
that source.
*/
export class TriangleElement {
    private static readonly MAXIMUM_CHILDREN = 3;

    private readonly id: number;
    /// BORROW: patch mesh that owns the tree of this element; outlives it
    private readonly meshRef: PatchMesh;
    /// ARENA: element that owns this one in its `children`; null for a root
    private readonly parentRef: TriangleElement | null;
    /// OWN: released with this object
    private readonly children: (TriangleElement | null)[];
    private numberOfChildren: number;
    private readonly planeVertex: Vector2Dd[];
    private readonly spaceVertex: Vector3Dd[];
    private readonly area: number;
    private radiance: ColorRgb;
    private receivedRadiance: ColorRgb;
    private clusterReceived: ColorRgb;
    private splitRequested: boolean; // Written only by the serial split phase
    private readonly segments: DiscontinuitySegment[];
    /// OWN: elements are part of this object; released with it
    private links: TriangleLink[]; // Owned; this element is their receiver

    /**
    @param inId unique id of the element in the solve
    @param inMeshRef the patch the element lies on
    @param inParentRef null for a root element
    @param a, b, c the vertices in the frame of the patch, counter clockwise
    */
    /// ARENA: `inParentRef`: element of the tree of its `PatchMesh`; released with the patch mesh
    /// BORROW: `inMeshRef`: kept in attribute `meshRef`
    public constructor(
        inId: number,
        inMeshRef: PatchMesh,
        inParentRef: TriangleElement | null,
        a: Vector2Dd,
        b: Vector2Dd,
        c: Vector2Dd,
    ) {
        this.id = inId;
        this.meshRef = inMeshRef;
        this.parentRef = inParentRef;
        this.children = [];
        this.numberOfChildren = 0;
        this.planeVertex = [new Vector2Dd(a), new Vector2Dd(b), new Vector2Dd(c)];
        this.spaceVertex = [];
        for (let i = 0; i < 3; i++) {
            this.spaceVertex.push(this.meshRef.getFrame().toSpace(this.planeVertex[i]!));
        }
        const ab = b.subtract(a);
        const ac = c.subtract(a);
        this.area = 0.5 * Math.abs(ab.x() * ac.y() - ab.y() * ac.x());
        this.radiance = new ColorRgb();
        this.receivedRadiance = new ColorRgb();
        this.clusterReceived = new ColorRgb();
        this.splitRequested = false;
        this.segments = [];
        this.links = [];
        for (let i = 0; i < TriangleElement.MAXIMUM_CHILDREN; i++) {
            this.children.push(null);
        }
    }

    public getId(): number {
        return this.id;
    }

    /// BORROW (return): attribute `meshRef`
    public getMesh(): PatchMesh {
        return this.meshRef;
    }

    /// ARENA (return): element of the tree of its `PatchMesh`; released with the patch mesh
    public getParent(): TriangleElement | null {
        return this.parentRef;
    }

    public isLeaf(): boolean {
        return this.numberOfChildren === 0;
    }

    public getNumberOfChildren(): number {
        return this.numberOfChildren;
    }

    /// ARENA (return): element of the tree of its `PatchMesh`; released with the patch mesh
    public getChild(index: number): TriangleElement {
        return this.children[index]!;
    }

    /** Gives the element its children, once. They become owned by it */
    /// BORROW: `newChildrenRef`: valid during the call
    public setChildren(newChildrenRef: readonly TriangleElement[], count: number): void {
        for (let i = 0; i < count && i < TriangleElement.MAXIMUM_CHILDREN; i++) {
            this.children[i] = newChildrenRef[i]!;
        }
        this.numberOfChildren = count < TriangleElement.MAXIMUM_CHILDREN ? count : TriangleElement.MAXIMUM_CHILDREN;
    }

    public getPlaneVertex(index: number): Vector2Dd {
        return this.planeVertex[index]!;
    }

    public getSpaceVertex(index: number): Vector3Dd {
        return this.spaceVertex[index]!;
    }

    public getArea(): number {
        return this.area;
    }

    /** Point in space of the coordinates (u, v) of the standard triangle: a + u (b - a) + v (c - a) */
    public spacePointAt(u: number, v: number): Vector3Dd {
        const s = this.spaceVertex;
        return s[0]!.add(s[1]!.subtract(s[0]!).multiply(u)).add(s[2]!.subtract(s[0]!).multiply(v));
    }

    /** Whether the point of the frame of the patch lies in the closed triangle, up to tolerance */
    public contains(point: Vector2Dd, tolerance: number): boolean {
        // Signed areas of the point against each edge, relative to the triangle size
        for (let i = 0; i < 3; i++) {
            const p = this.planeVertex[i]!;
            const q = this.planeVertex[(i + 1) % 3]!;
            const edge = q.subtract(p);
            const toPoint = point.subtract(p);
            const cross = edge.x() * toPoint.y() - edge.y() * toPoint.x();
            if (cross < -tolerance * edge.length()) {
                return false;
            }
        }
        return true;
    }

    /** The leaf containing the point of the frame of the patch, or null when the point is outside */
    /// ARENA (return): element of the tree of its `PatchMesh`; released with the patch mesh
    public leafAt(point: Vector2Dd, tolerance: number): TriangleElement | null {
        if (!this.contains(point, tolerance)) {
            return null;
        }
        /// BORROW: this object, `nextRef`; valid in this function
        let elementRef: TriangleElement = this;
        while (!elementRef.isLeaf()) {
            /// BORROW: element of `elementRef.children`; valid in this function
            let nextRef: TriangleElement | null = null;
            for (let i = 0; i < elementRef.numberOfChildren && nextRef === null; i++) {
                if (elementRef.children[i]!.contains(point, tolerance)) {
                    nextRef = elementRef.children[i]!;
                }
            }
            if (nextRef === null) {
                // On a shared edge, out by rounding: the first child is as good as any
                nextRef = elementRef.children[0]!;
            }
            elementRef = nextRef;
        }
        return elementRef;
    }

    public getRadiance(): ColorRgb {
        return this.radiance;
    }

    public setRadiance(value: ColorRgb): void {
        this.radiance = value;
    }

    public getReceivedRadiance(): ColorRgb {
        return this.receivedRadiance;
    }

    public setReceivedRadiance(value: ColorRgb): void {
        this.receivedRadiance = value;
    }

    public getClusterReceived(): ColorRgb {
        return this.clusterReceived;
    }

    public setClusterReceived(value: ColorRgb): void {
        this.clusterReceived = value;
    }

    public getPlaneCentroid(): Vector2Dd {
        return this.planeVertex[0]!.add(this.planeVertex[1]!)
            .add(this.planeVertex[2]!)
            .multiply(1.0 / 3.0);
    }

    public getNumberOfSegments(): number {
        return this.segments.length;
    }

    public getSegment(i: number): DiscontinuitySegment {
        return this.segments[i]!;
    }

    /** Whether some of its segments come from the source polygon */
    public hasSegmentsOf(source: number): boolean {
        for (let i = 0; i < this.segments.length; i++) {
            if (this.segments[i]!.getSource() === source) {
                return true;
            }
        }
        return false;
    }

    /**
    Whether it holds segments that bound the light of the source polygon
    (a negative index: a patch on no source polygon): its own VE and EV
    segments, and the contact lines (D0), which bound the light of any source
    */
    public hasRelevantSegments(source: number): boolean {
        for (let i = 0; i < this.segments.length; i++) {
            const segment = this.segments[i]!;
            if (segment.getType() === DiscontinuitySegment.Type.D0 || (source >= 0 && segment.getSource() === source)) {
                return true;
            }
        }
        return false;
    }

    /**
    Keeps the segments that cross the interior of the element, clipped to it
    (the ones on its boundary are dropped)
    */
    public setSegments(candidates: readonly DiscontinuitySegment[], tolerance: number): void {
        const outline: Vector2Dd[] = [];
        for (let i = 0; i < 3; i++) {
            outline.push(this.planeVertex[i]!);
        }
        PlanarPolygonClipper.makeCounterClockwise(outline);
        this.segments.length = 0;
        for (let i = 0; i < candidates.length; i++) {
            const a = new Vector2Dd(candidates[i]!.getStart());
            const b = new Vector2Dd(candidates[i]!.getEnd());
            if (!PlanarPolygonClipper.clipSegmentToConvex(outline, a, b, 0.0)) {
                continue;
            }
            if (
                b.subtract(a).length() <= tolerance ||
                PlanarPolygonClipper.liesOnConvexBoundary(outline, a, b, tolerance)
            ) {
                continue;
            }
            this.segments.push(candidates[i]!.withEnds(a, b));
        }
    }

    public isSplitRequested(): boolean {
        return this.splitRequested;
    }

    public setSplitRequested(value: boolean): void {
        this.splitRequested = value;
    }

    public getNumberOfLinks(): number {
        return this.links.length;
    }

    /// ARENA (return): link of the `links` of this element; released with it
    public getLink(index: number): TriangleLink {
        return this.links[index]!;
    }

    /// OWN: `link`: ownership passes to `links`; released with it
    public addLink(link: TriangleLink): void {
        this.links.push(link);
    }

    /** Removes the links from the list without destroying them: the caller takes them */
    /// BORROW: `takenRef`: valid during the call
    public releaseLinks(takenRef: TriangleLink[]): void {
        for (let i = 0; i < this.links.length; i++) {
            takenRef.push(this.links[i]!);
        }
        this.links = [];
    }
}
