/**
Times and sizes of one call of `ParallelHiddenLineRenderer`, for benchmarks.
Times are in nanoseconds (`System.nanoTime`).

TypeScript counterpart of Java's
`vsdk.toolkit.render.hiddenLine.ParallelHiddenLineTimings`.
*/
export class ParallelHiddenLineTimings {
    private preparationNanoseconds = 0;
    private transferNanoseconds = 0;
    private edgeProcessingNanoseconds = 0;
    private mergeNanoseconds = 0;
    private freeLinesNanoseconds = 0;
    private totalNanoseconds = 0;
    private numberOfEdges = 0;
    private numberOfBlocks = 0;
    private numberOfWorkers = 0;

    public constructor() {
        this.clear();
    }

    public clear(): void {
        this.preparationNanoseconds = 0;
        this.transferNanoseconds = 0;
        this.edgeProcessingNanoseconds = 0;
        this.mergeNanoseconds = 0;
        this.freeLinesNanoseconds = 0;
        this.totalNanoseconds = 0;
        this.numberOfEdges = 0;
        this.numberOfBlocks = 0;
        this.numberOfWorkers = 0;
    }

    /** @return time to prepare the rendering: edge and contour caches, and the
    visibility-query caches of the solids */
    public getPreparationNanoseconds(): number {
        return this.preparationNanoseconds;
    }

    public setPreparationNanoseconds(value: number): void {
        this.preparationNanoseconds = value;
    }

    /** @return time to encode what the workers rebuild (TypeScript: the workers
    do not share the memory of the caller; 0 in Java and C++) */
    public getTransferNanoseconds(): number {
        return this.transferNanoseconds;
    }

    public setTransferNanoseconds(value: number): void {
        this.transferNanoseconds = value;
    }

    /** @return time from the first block taken to the last one finished */
    public getEdgeProcessingNanoseconds(): number {
        return this.edgeProcessingNanoseconds;
    }

    public setEdgeProcessingNanoseconds(value: number): void {
        this.edgeProcessingNanoseconds = value;
    }

    /** @return time to append the results of the blocks, in order */
    public getMergeNanoseconds(): number {
        return this.mergeNanoseconds;
    }

    public setMergeNanoseconds(value: number): void {
        this.mergeNanoseconds = value;
    }

    /** @return time to process the free lines (0 without them) */
    public getFreeLinesNanoseconds(): number {
        return this.freeLinesNanoseconds;
    }

    public setFreeLinesNanoseconds(value: number): void {
        this.freeLinesNanoseconds = value;
    }

    /** @return time of the whole call */
    public getTotalNanoseconds(): number {
        return this.totalNanoseconds;
    }

    public setTotalNanoseconds(value: number): void {
        this.totalNanoseconds = value;
    }

    /** @return edges of the solids processed */
    public getNumberOfEdges(): number {
        return this.numberOfEdges;
    }

    public setNumberOfEdges(value: number): void {
        this.numberOfEdges = value;
    }

    /** @return blocks the edges were divided in (0: processed by the caller) */
    public getNumberOfBlocks(): number {
        return this.numberOfBlocks;
    }

    public setNumberOfBlocks(value: number): void {
        this.numberOfBlocks = value;
    }

    /** @return workers that processed blocks (0: processed by the caller) */
    public getNumberOfWorkers(): number {
        return this.numberOfWorkers;
    }

    public setNumberOfWorkers(value: number): void {
        this.numberOfWorkers = value;
    }

    public toString(): string {
        const ms = (nanoseconds: number): string => (nanoseconds / 1.0e6).toFixed(3);
        return (
            "edges " +
            this.numberOfEdges +
            ", blocks " +
            this.numberOfBlocks +
            ", workers " +
            this.numberOfWorkers +
            ": preparation " +
            ms(this.preparationNanoseconds) +
            " ms, transfer " +
            ms(this.transferNanoseconds) +
            " ms, edges " +
            ms(this.edgeProcessingNanoseconds) +
            " ms, merge " +
            ms(this.mergeNanoseconds) +
            " ms, free lines " +
            ms(this.freeLinesNanoseconds) +
            " ms, total " +
            ms(this.totalNanoseconds) +
            " ms"
        );
    }
}
