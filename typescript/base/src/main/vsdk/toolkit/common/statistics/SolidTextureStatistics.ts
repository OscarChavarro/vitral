/** Per-worker solid-texture counters, represented exactly as Java longs. */
export class SolidTextureStatistics {
    private callsToNoise = 0n;
    private callsToDNoise = 0n;
    public constructor(partsPerThread: readonly SolidTextureStatistics[] | null = null) {
        this.reset();
        if (partsPerThread !== null)
            for (const part of partsPerThread) {
                this.callsToNoise += part.callsToNoise;
                this.callsToDNoise += part.callsToDNoise;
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
