import type { Vector3Dd } from "../linealAlgebra/Vector3Dd.js";

export class KDQuery<T> {
    private found = 0;
    public constructor(
        private readonly point: Vector3Dd,
        private readonly wanted: number,
        private readonly results: T[],
        private readonly distances: number[],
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

    public getResults(): T[] {
        return this.results;
    }

    public getDistances(): number[] {
        return this.distances;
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
