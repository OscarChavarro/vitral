import { ColorRgb } from "../../../../../common/color/ColorRgb.js";
import { Vector3Dd } from "../../../../../mathCore/linealAlgebra/Vector3Dd.js";
import type { PatchMesh } from "../hierarchy/PatchMesh.js";
import type { TriangleElement } from "../hierarchy/TriangleElement.js";

/** Solver-owned grouping node. Patch meshes and their triangles are borrowed. */
export class ClusterNode {
    private static readonly NUMBER_OF_SAMPLES = 4;

    private id: number;
    /// ARENA: node that owns this one in its `children`; null at the root
    private parentRef: ClusterNode | null;
    /// OWN: elements are part of this object; released with it
    private readonly children: ClusterNode[];
    /// BORROW: patch mesh of the caller of the solver; must outlive this node
    private readonly meshRef: PatchMesh | null;
    private firstFace: number;
    private lastFace: number;
    private area: number;
    private minimum: Vector3Dd;
    private maximum: Vector3Dd;
    private hasBounds: boolean;
    private radiance: ColorRgb;
    private minimumRadiance: ColorRgb;
    private maximumRadiance: ColorRgb;
    private maximumReflectance: ColorRgb;
    private receivedRadiance: ColorRgb;
    private accumulatedReceived: ColorRgb;
    /// ARENA: triangle elements of the patch meshes below this node; released with their patch mesh
    private readonly samplesRef: (TriangleElement | null)[];
    private numberOfSamples: number;
    private discontinuities: boolean;
    private sourcePolygons: boolean;

    /// BORROW: `inMeshRef`: kept in attribute `meshRef`
    public constructor(inMeshRef: PatchMesh | null = null) {
        this.id = -1;
        this.parentRef = null;
        this.children = [];
        this.meshRef = inMeshRef;
        this.firstFace = -1;
        this.lastFace = -1;
        this.area = 0.0;
        this.minimum = new Vector3Dd();
        this.maximum = new Vector3Dd();
        this.hasBounds = false;
        this.radiance = new ColorRgb();
        this.minimumRadiance = new ColorRgb();
        this.maximumRadiance = new ColorRgb();
        this.maximumReflectance = new ColorRgb();
        this.receivedRadiance = new ColorRgb();
        this.accumulatedReceived = new ColorRgb();
        this.samplesRef = [];
        for (let i = 0; i < ClusterNode.NUMBER_OF_SAMPLES; i++) {
            this.samplesRef.push(null);
        }
        this.numberOfSamples = 0;
        this.discontinuities = false;
        this.sourcePolygons = false;
    }

    /// OWN: `child`: ownership passes to `children` of this node; released with it
    public addChild(child: ClusterNode): void {
        child.parentRef = this;
        this.children.push(child);
    }

    public setId(value: number): void {
        this.id = value;
    }

    private includePoint(p: Vector3Dd): void {
        if (!this.hasBounds) {
            this.minimum = p;
            this.maximum = p;
            this.hasBounds = true;
            return;
        }
        const minimum = this.minimum;
        const maximum = this.maximum;
        this.minimum = new Vector3Dd(
            p.x() < minimum.x() ? p.x() : minimum.x(),
            p.y() < minimum.y() ? p.y() : minimum.y(),
            p.z() < minimum.z() ? p.z() : minimum.z(),
        );
        this.maximum = new Vector3Dd(
            p.x() > maximum.x() ? p.x() : maximum.x(),
            p.y() > maximum.y() ? p.y() : maximum.y(),
            p.z() > maximum.z() ? p.z() : maximum.z(),
        );
    }

    /// BORROW: `childRef`: valid during the call
    private includeBounds(childRef: ClusterNode): void {
        if (childRef.hasBounds) {
            this.includePoint(childRef.minimum);
            this.includePoint(childRef.maximum);
        }
    }

    public finish(): void {
        if (this.meshRef !== null) {
            this.firstFace = this.lastFace = this.meshRef.getFaceIndex();
            this.maximumReflectance = this.meshRef.getReflectance();
            for (let i = 0; i < this.meshRef.getNumberOfRoots(); i++) {
                /// BORROW: result of `PatchMesh.getRoot`; valid in this function
                const triangleRef = this.meshRef.getRoot(i);
                this.area += triangleRef.getArea();
                for (let k = 0; k < 3; k++) {
                    this.includePoint(triangleRef.getSpaceVertex(k));
                }
            }
        } else {
            for (let i = 0; i < this.children.length; i++) {
                /// BORROW: element of `children`; valid in this function
                const childRef = this.children[i]!;
                childRef.finish();
                if (i === 0) {
                    this.firstFace = childRef.firstFace;
                }
                this.lastFace = childRef.lastFace;
                this.area += childRef.area;
                this.maximumReflectance = this.maximumReflectance.maximum(childRef.maximumReflectance);
                this.includeBounds(childRef);
            }
        }
        if (this.area > 0.0) {
            for (let i = 0; i < ClusterNode.NUMBER_OF_SAMPLES; i++) {
                this.samplesRef[i] = this.triangleAtArea(this.area * ((i + 0.5) / ClusterNode.NUMBER_OF_SAMPLES));
            }
            this.numberOfSamples = ClusterNode.NUMBER_OF_SAMPLES;
        }
    }

    /// ARENA (return): element of the tree of its `PatchMesh`; released with the patch mesh
    private triangleAtArea(offset: number): TriangleElement | null {
        if (this.meshRef !== null) {
            for (let i = 0; i < this.meshRef.getNumberOfRoots(); i++) {
                /// BORROW: result of `PatchMesh.getRoot`; valid in this function
                const triangleRef = this.meshRef.getRoot(i);
                if (offset < triangleRef.getArea()) {
                    return triangleRef;
                }
                offset -= triangleRef.getArea();
            }
        } else {
            for (let i = 0; i < this.children.length; i++) {
                /// BORROW: element of `children`; valid in this function
                const childRef = this.children[i]!;
                if (offset < childRef.area) {
                    return childRef.triangleAtArea(offset);
                }
                offset -= childRef.area;
            }
        }
        return null;
    }

    /** The radiance range of the leaves under the element; range[0] low, range[1] high, first[0] none yet */
    /// BORROW: `elementRef`, `firstRef`: valid during the call
    private static leafRange(elementRef: TriangleElement, range: ColorRgb[], firstRef: boolean[]): void {
        if (elementRef.isLeaf()) {
            if (firstRef[0]) {
                range[0] = range[1] = elementRef.getRadiance();
                firstRef[0] = false;
            } else {
                range[0] = range[0]!.minimum(elementRef.getRadiance());
                range[1] = range[1]!.maximum(elementRef.getRadiance());
            }
            return;
        }
        for (let i = 0; i < elementRef.getNumberOfChildren(); i++) {
            ClusterNode.leafRange(elementRef.getChild(i), range, firstRef);
        }
    }

    public updateRadiance(): void {
        let sum = new ColorRgb();
        const first = [true];
        if (this.meshRef !== null) {
            const range = [this.minimumRadiance, this.maximumRadiance];
            for (let i = 0; i < this.meshRef.getNumberOfRoots(); i++) {
                /// BORROW: result of `PatchMesh.getRoot`; valid in this function
                const triangleRef = this.meshRef.getRoot(i);
                if (triangleRef.getArea() <= 0.0) {
                    continue;
                }
                sum = sum.addScaled(triangleRef.getArea(), triangleRef.getRadiance());
                ClusterNode.leafRange(triangleRef, range, first);
            }
            this.minimumRadiance = range[0]!;
            this.maximumRadiance = range[1]!;
        } else {
            for (let i = 0; i < this.children.length; i++) {
                /// BORROW: element of `children`; valid in this function
                const childRef = this.children[i]!;
                childRef.updateRadiance();
                if (childRef.area <= 0.0) {
                    continue;
                }
                sum = sum.addScaled(childRef.area, childRef.radiance);
                if (first[0]) {
                    this.minimumRadiance = childRef.minimumRadiance;
                    this.maximumRadiance = childRef.maximumRadiance;
                    first[0] = false;
                } else {
                    this.minimumRadiance = this.minimumRadiance.minimum(childRef.minimumRadiance);
                    this.maximumRadiance = this.maximumRadiance.maximum(childRef.maximumRadiance);
                }
            }
        }
        this.radiance = this.area > 0.0 ? sum.multiply(1.0 / this.area) : new ColorRgb();
        if (first[0]) {
            this.minimumRadiance = this.maximumRadiance = new ColorRgb();
        }
    }

    public pushReceived(incoming: ColorRgb): void {
        this.accumulatedReceived = incoming.add(this.receivedRadiance);
        for (let i = 0; i < this.children.length; i++) {
            this.children[i]!.pushReceived(this.accumulatedReceived);
        }
    }

    public getId(): number {
        return this.id;
    }

    /// ARENA (return): node of the `ClusterHierarchy` of the solver; released with the hierarchy
    public getParent(): ClusterNode | null {
        return this.parentRef;
    }

    public getNumberOfChildren(): number {
        return this.children.length;
    }

    /// ARENA (return): node of the `ClusterHierarchy` of the solver; released with the hierarchy
    public getChild(index: number): ClusterNode {
        return this.children[index]!;
    }

    /// BORROW (return): attribute `meshRef`
    public getMesh(): PatchMesh | null {
        return this.meshRef;
    }

    public getFirstFace(): number {
        return this.firstFace;
    }

    public getLastFace(): number {
        return this.lastFace;
    }

    public getArea(): number {
        return this.area;
    }

    public hasBoundingBox(): boolean {
        return this.hasBounds;
    }

    public getMinimum(): Vector3Dd {
        return this.minimum;
    }

    public getMaximum(): Vector3Dd {
        return this.maximum;
    }

    public getRadiance(): ColorRgb {
        return this.radiance;
    }

    public getMinimumRadiance(): ColorRgb {
        return this.minimumRadiance;
    }

    public getMaximumRadiance(): ColorRgb {
        return this.maximumRadiance;
    }

    public getMaximumReflectance(): ColorRgb {
        return this.maximumReflectance;
    }

    public getReceivedRadiance(): ColorRgb {
        return this.receivedRadiance;
    }

    public getAccumulatedReceived(): ColorRgb {
        return this.accumulatedReceived;
    }

    public setReceivedRadiance(value: ColorRgb): void {
        this.receivedRadiance = value;
    }

    public getNumberOfSamples(): number {
        return this.numberOfSamples;
    }

    /// ARENA (return): element of the tree of its `PatchMesh`; released with the patch mesh
    public getSample(index: number): TriangleElement | null {
        return this.samplesRef[index]!;
    }

    /**
    After the discontinuity location: records, for this node and its
    descendants, whether some descendant patch holds discontinuity segments
    and whether some descendant patch lies on a source polygon
    */
    public markDiscontinuities(): void {
        this.discontinuities = false;
        this.sourcePolygons = false;
        if (this.meshRef !== null) {
            this.discontinuities = this.meshRef.getDiscontinuities().getNumberOfSegments() > 0;
            this.sourcePolygons = this.meshRef.getSourcePolygonIndex() >= 0;
        }
        for (let i = 0; i < this.children.length; i++) {
            /// BORROW: element of `children`; valid in this function
            const childRef = this.children[i]!;
            childRef.markDiscontinuities();
            this.discontinuities = this.discontinuities || childRef.discontinuities;
            this.sourcePolygons = this.sourcePolygons || childRef.sourcePolygons;
        }
    }

    public hasDiscontinuities(): boolean {
        return this.discontinuities;
    }

    public containsSourcePolygon(): boolean {
        return this.sourcePolygons;
    }
}
