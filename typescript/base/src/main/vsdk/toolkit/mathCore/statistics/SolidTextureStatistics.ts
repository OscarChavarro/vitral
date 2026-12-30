/** Per-worker solid-texture counters, represented exactly as Java longs. */
export class SolidTextureStatistics {
    private callsToNoise = 0n;
    private callsToDNoise = 0n;
    /// BORROW: `partsPerThreadRef`: valid during the call
    public constructor(partsPerThreadRef: readonly SolidTextureStatistics[] | null = null) {
        this.reset();
        /// BORROW: `partRef`: element of `partsPerThreadRef`; valid in this function
        if (partsPerThreadRef !== null)
            for (const partRef of partsPerThreadRef) {
                this.callsToNoise += partRef.callsToNoise;
                this.callsToDNoise += partRef.callsToDNoise;
            }
    }
    public reset(): void {
        this.callsToNoise = 0n;
        this.callsToDNoise = 0n;
    }

    public getCallsToNoise(): bigint {
        return this.callsToNoise;
    }

    public setCallsToNoise(value: bigint): void {
        this.callsToNoise = value;
    }

    public getCallsToDNoise(): bigint {
        return this.callsToDNoise;
    }

    public setCallsToDNoise(value: bigint): void {
        this.callsToDNoise = value;
    }
}
