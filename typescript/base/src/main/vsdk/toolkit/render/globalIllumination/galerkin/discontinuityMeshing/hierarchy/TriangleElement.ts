import { ColorRgb } from "../../../../../common/color/ColorRgb.js";
import { Vector2Dd } from "../../../../../common/linealAlgebra/Vector2Dd.js";
import type { Vector3Dd } from "../../../../../common/linealAlgebra/Vector3Dd.js";
import { DiscontinuitySegment } from "../discontinuities/DiscontinuitySegment.js";
import { PlanarClipping } from "../geometry/PlanarClipping.js";
import type { TriangleLink } from "../linking/TriangleLink.js";
import type { PatchMesh } from "./PatchMesh.js";

/**
A triangle of the element tree of one patch, with a constant radiance
(constant basis, decision 8 of doc/discontinuityMeshing.md). Its vertices
are kept in the frame of the patch (PatchFrame) and in space. It owns its
children (2 or 3, or none for a leaf) and the links that have it as their
receiver. It keeps the discontinuity segments of its patch that cross its
interior, clipped to it: they decide where it is split, and an element
without the segments of a source lies in one shadow region of that source.
*/
export class TriangleElement {
    private static readonly MAXIMUM_CHILDREN = 3;

    private readonly id: number;
    private readonly mesh: PatchMesh;
    private readonly parent: TriangleElement | null;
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
    private links: TriangleLink[]; // Owned; this element is their receiver

    /**
    @param inId unique id of the element in the solve
    @param inMesh the patch the element lies on
    @param inParent null for a root element
    @param a, b, c the vertices in the frame of the patch, counter clockwise
    */
    public constructor(
        inId: number,
        inMesh: PatchMesh,
        inParent: TriangleElement | null,
        a: Vector2Dd,
        b: Vector2Dd,
        c: Vector2Dd,
    ) {
        this.id = inId;
        this.mesh = inMesh;
        this.parent = inParent;
        this.children = [];
        this.numberOfChildren = 0;
        this.planeVertex = [new Vector2Dd(a), new Vector2Dd(b), new Vector2Dd(c)];
        this.spaceVertex = [];
        for (let i = 0; i < 3; i++) {
            this.spaceVertex.push(this.mesh.getFrame().toSpace(this.planeVertex[i]!));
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

    public getMesh(): PatchMesh {
        return this.mesh;
    }

    public getParent(): TriangleElement | null {
        return this.parent;
    }

    public isLeaf(): boolean {
        return this.numberOfChildren === 0;
    }

    public getNumberOfChildren(): number {
        return this.numberOfChildren;
    }

    public getChild(index: number): TriangleElement {
        return this.children[index]!;
    }

    /** Gives the element its children, once. They become owned by it */
    public setChildren(newChildren: readonly TriangleElement[], count: number): void {
        for (let i = 0; i < count && i < TriangleElement.MAXIMUM_CHILDREN; i++) {
            this.children[i] = newChildren[i]!;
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
    public leafAt(point: Vector2Dd, tolerance: number): TriangleElement | null {
        if (!this.contains(point, tolerance)) {
            return null;
        }
        let element: TriangleElement = this;
        while (!element.isLeaf()) {
            let next: TriangleElement | null = null;
            for (let i = 0; i < element.numberOfChildren && next === null; i++) {
                if (element.children[i]!.contains(point, tolerance)) {
                    next = element.children[i]!;
                }
            }
            if (next === null) {
                // On a shared edge, out by rounding: the first child is as good as any
                next = element.children[0]!;
            }
            element = next;
        }
        return element;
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
        PlanarClipping.makeCounterClockwise(outline);
        this.segments.length = 0;
        for (let i = 0; i < candidates.length; i++) {
            const a = new Vector2Dd(candidates[i]!.getStart());
            const b = new Vector2Dd(candidates[i]!.getEnd());
            if (!PlanarClipping.clipSegmentToConvex(outline, a, b, 0.0)) {
                continue;
            }
            if (b.subtract(a).length() <= tolerance || PlanarClipping.liesOnConvexBoundary(outline, a, b, tolerance)) {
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

    public getLink(index: number): TriangleLink {
        return this.links[index]!;
    }

    public addLink(link: TriangleLink): void {
        this.links.push(link);
    }

    /** Removes the links from the list without destroying them: the caller takes them */
    public releaseLinks(taken: TriangleLink[]): void {
        for (let i = 0; i < this.links.length; i++) {
            taken.push(this.links[i]!);
        }
        this.links = [];
    }
}
