import { Double } from "../../../../../java/lang/Double.js";

// Interval in the original affine ray parameterization, including its endpoints.
export class RayCrossingQuery {
    public constructor(
        private minT: number,
        private maxT: number,
        private minimumChordSquared = 0,
        // Compatibility cutoff in normalized-direction distance units.
        private minimumExteriorApproach = Double.NEGATIVE_INFINITY,
    ) {}

    public getMinT(): number {
        return this.minT;
    }

    public getMaxT(): number {
        return this.maxT;
    }

    public getMinimumChordSquared(): number {
        return this.minimumChordSquared;
    }

    public getMinimumExteriorApproach(): number {
        return this.minimumExteriorApproach;
    }
}
