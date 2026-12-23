import { ColorRgb } from "../../../../../common/color/ColorRgb.js";
import { Vector3Dd } from "../../../../../common/linealAlgebra/Vector3Dd.js";
import type { PatchMesh } from "../hierarchy/PatchMesh.js";
import type { TriangleElement } from "../hierarchy/TriangleElement.js";

/** Solver-owned grouping node. Patch meshes and their triangles are borrowed. */
export class ClusterNode {
    private static readonly NUMBER_OF_SAMPLES = 4;

    private id: number;
    private parent: ClusterNode | null;
    private readonly children: ClusterNode[];
    private readonly mesh: PatchMesh | null;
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
    private readonly samples: (TriangleElement | null)[];
    private numberOfSamples: number;
    private discontinuities: boolean;
    private sourcePolygons: boolean;

    public constructor(inMesh: PatchMesh | null = null) {
        this.id = -1;
        this.parent = null;
        this.children = [];
        this.mesh = inMesh;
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
        this.samples = [];
        for (let i = 0; i < ClusterNode.NUMBER_OF_SAMPLES; i++) {
            this.samples.push(null);
        }
        this.numberOfSamples = 0;
        this.discontinuities = false;
        this.sourcePolygons = false;
    }

    public addChild(child: ClusterNode): void {
        child.parent = this;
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

    private includeBounds(child: ClusterNode): void {
        if (child.hasBounds) {
            this.includePoint(child.minimum);
            this.includePoint(child.maximum);
        }
    }

    public finish(): void {
        if (this.mesh !== null) {
            this.firstFace = this.lastFace = this.mesh.getFaceIndex();
            this.maximumReflectance = this.mesh.getReflectance();
            for (let i = 0; i < this.mesh.getNumberOfRoots(); i++) {
                const triangle = this.mesh.getRoot(i);
                this.area += triangle.getArea();
                for (let k = 0; k < 3; k++) {
                    this.includePoint(triangle.getSpaceVertex(k));
                }
            }
        } else {
            for (let i = 0; i < this.children.length; i++) {
                const child = this.children[i]!;
                child.finish();
                if (i === 0) {
                    this.firstFace = child.firstFace;
                }
                this.lastFace = child.lastFace;
                this.area += child.area;
                this.maximumReflectance = this.maximumReflectance.maximum(child.maximumReflectance);
                this.includeBounds(child);
            }
        }
        if (this.area > 0.0) {
            for (let i = 0; i < ClusterNode.NUMBER_OF_SAMPLES; i++) {
                this.samples[i] = this.triangleAtArea(this.area * ((i + 0.5) / ClusterNode.NUMBER_OF_SAMPLES));
            }
            this.numberOfSamples = ClusterNode.NUMBER_OF_SAMPLES;
        }
    }

    private triangleAtArea(offset: number): TriangleElement | null {
        if (this.mesh !== null) {
            for (let i = 0; i < this.mesh.getNumberOfRoots(); i++) {
                const triangle = this.mesh.getRoot(i);
                if (offset < triangle.getArea()) {
                    return triangle;
                }
                offset -= triangle.getArea();
            }
        } else {
            for (let i = 0; i < this.children.length; i++) {
                const child = this.children[i]!;
                if (offset < child.area) {
                    return child.triangleAtArea(offset);
                }
                offset -= child.area;
            }
        }
        return null;
    }

    /** The radiance range of the leaves under the element; range[0] low, range[1] high, first[0] none yet */
    private static leafRange(element: TriangleElement, range: ColorRgb[], first: boolean[]): void {
        if (element.isLeaf()) {
            if (first[0]) {
                range[0] = range[1] = element.getRadiance();
                first[0] = false;
            } else {
                range[0] = range[0]!.minimum(element.getRadiance());
                range[1] = range[1]!.maximum(element.getRadiance());
            }
            return;
        }
        for (let i = 0; i < element.getNumberOfChildren(); i++) {
            ClusterNode.leafRange(element.getChild(i), range, first);
        }
    }

    public updateRadiance(): void {
        let sum = new ColorRgb();
        const first = [true];
        if (this.mesh !== null) {
            const range = [this.minimumRadiance, this.maximumRadiance];
            for (let i = 0; i < this.mesh.getNumberOfRoots(); i++) {
                const triangle = this.mesh.getRoot(i);
                if (triangle.getArea() <= 0.0) {
                    continue;
                }
                sum = sum.addScaled(triangle.getArea(), triangle.getRadiance());
                ClusterNode.leafRange(triangle, range, first);
            }
            this.minimumRadiance = range[0]!;
            this.maximumRadiance = range[1]!;
        } else {
            for (let i = 0; i < this.children.length; i++) {
                const child = this.children[i]!;
                child.updateRadiance();
                if (child.area <= 0.0) {
                    continue;
                }
                sum = sum.addScaled(child.area, child.radiance);
                if (first[0]) {
                    this.minimumRadiance = child.minimumRadiance;
                    this.maximumRadiance = child.maximumRadiance;
                    first[0] = false;
                } else {
                    this.minimumRadiance = this.minimumRadiance.minimum(child.minimumRadiance);
                    this.maximumRadiance = this.maximumRadiance.maximum(child.maximumRadiance);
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

    public getParent(): ClusterNode | null {
        return this.parent;
    }

    public getNumberOfChildren(): number {
        return this.children.length;
    }

    public getChild(index: number): ClusterNode {
        return this.children[index]!;
    }

    public getMesh(): PatchMesh | null {
        return this.mesh;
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

    public getSample(index: number): TriangleElement | null {
        return this.samples[index]!;
    }

    /**
    After the discontinuity location: records, for this node and its
    descendants, whether some descendant patch holds discontinuity segments
    and whether some descendant patch lies on a source polygon
    */
    public markDiscontinuities(): void {
        this.discontinuities = false;
        this.sourcePolygons = false;
        if (this.mesh !== null) {
            this.discontinuities = this.mesh.getDiscontinuities().getNumberOfSegments() > 0;
            this.sourcePolygons = this.mesh.getSourcePolygonIndex() >= 0;
        }
        for (let i = 0; i < this.children.length; i++) {
            const child = this.children[i]!;
            child.markDiscontinuities();
            this.discontinuities = this.discontinuities || child.discontinuities;
            this.sourcePolygons = this.sourcePolygons || child.sourcePolygons;
        }
    }

    public hasDiscontinuities(): boolean {
        return this.discontinuities;
    }

    public containsSourcePolygon(): boolean {
        return this.sourcePolygons;
    }
}
