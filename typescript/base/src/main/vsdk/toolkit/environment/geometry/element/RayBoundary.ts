import type { Geometry } from "../Geometry.js";
import { RayInstancePath } from "./RayInstancePath.js";
import type { RayInstanceStep } from "./RayInstanceStep.js";

// Mathematical provenance only. Scene resolves appearance from the borrowed leaf.
export class RayBoundary {
    private t: number;
    /// BORROW: geometry of the scene that was hit; valid while the scene lives
    private geometryRef: Geometry | null;
    private normalReversed: boolean;
    // Face/element within the leaf geometry, or -1 when not applicable.
    private surfaceIndex: number;
    // Ordered from the leaf instance outward. Values are snapshots, identities borrowed.
    private readonly path: RayInstancePath;

    public getProvenance(): RayInstancePath {
        return this.path;
    }
    public appendInstance(step: RayInstanceStep): boolean {
        return this.path.appendInstance(step);
    }
    public getInstanceCount(): number {
        return this.path.getInstanceCount();
    }
    public getInstance(index: number, result: RayInstanceStep): boolean {
        return this.path.getInstance(index, result);
    }
    public clearInstances(): void {
        this.path.clearInstances();
    }

    public constructor();
    /** C++ copy constructor. */
    public constructor(other: RayBoundary);
    /// BORROW: `geometryRef`: kept in attribute `geometryRef`
    public constructor(t: number, geometryRef: Geometry | null, normalReversed?: boolean, surfaceIndex?: number);
    public constructor(value?: number | RayBoundary, leaf: Geometry | null = null, reversed = false, index = -1) {
        if (value instanceof RayBoundary) {
            this.t = value.t;
            this.geometryRef = value.geometryRef;
            this.normalReversed = value.normalReversed;
            this.surfaceIndex = value.surfaceIndex;
            this.path = new RayInstancePath(value.path);
            return;
        }
        this.t = value ?? 0;
        this.geometryRef = leaf;
        this.normalReversed = reversed;
        this.surfaceIndex = index;
        this.path = new RayInstancePath();
    }
    /** C++ copy assignment. */
    public assign(other: RayBoundary): RayBoundary {
        if (this !== other) {
            this.t = other.t;
            this.geometryRef = other.geometryRef;
            this.normalReversed = other.normalReversed;
            this.surfaceIndex = other.surfaceIndex;
            this.path.assign(other.path);
        }
        return this;
    }

    public getT(): number {
        return this.t;
    }

    public setT(value: number): void {
        this.t = value;
    }

    /// BORROW (return): attribute `geometryRef`
    public getGeometry(): Geometry | null {
        return this.geometryRef;
    }

    /// BORROW: `valueRef`: kept in attribute `geometryRef`
    public setGeometry(valueRef: Geometry | null): void {
        this.geometryRef = valueRef;
    }

    public isNormalReversed(): boolean {
        return this.normalReversed;
    }

    public setNormalReversed(value: boolean): void {
        this.normalReversed = value;
    }

    public getSurfaceIndex(): number {
        return this.surfaceIndex;
    }

    public setSurfaceIndex(value: number): void {
        this.surfaceIndex = value;
    }
}
