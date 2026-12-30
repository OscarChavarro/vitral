import type { Vector3Dd } from "../../mathCore/linealAlgebra/Vector3Dd.js";

export class KDQuery<T> {
    private found = 0;
    /// BORROW: `resultsRef`: array of the caller of `KDTree.query`; valid during the query
    /// BORROW: `distancesRef`: array of the caller of `KDTree.query`, or a local one of it; valid during the query
    public constructor(
        private readonly point: Vector3Dd,
        private readonly wanted: number,
        private readonly resultsRef: T[],
        private readonly distancesRef: number[],
        private maximumDistance: number,
        private readonly squaredRadius: number,
        private readonly excludeFlags: number,
    ) {}

    public getFound(): number {
        return this.found;
    }

    public setFound(value: number): void {
        this.found = value;
    }

    public getPoint(): Vector3Dd {
        return this.point;
    }

    public getWanted(): number {
        return this.wanted;
    }

    /// BORROW (return): array of the caller of `KDTree.query`; valid during the query
    public getResults(): T[] {
        return this.resultsRef;
    }

    /// BORROW (return): array of `KDTree.query` or of its caller; valid during the query
    public getDistances(): number[] {
        return this.distancesRef;
    }

    public getMaximumDistance(): number {
        return this.maximumDistance;
    }

    public setMaximumDistance(value: number): void {
        this.maximumDistance = value;
    }

    public getSquaredRadius(): number {
        return this.squaredRadius;
    }

    public getExcludeFlags(): number {
        return this.excludeFlags;
    }
}
