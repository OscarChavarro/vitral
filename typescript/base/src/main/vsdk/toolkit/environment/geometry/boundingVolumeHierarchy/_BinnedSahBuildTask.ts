/** Pending node of the top-down build */
export class _BinnedSahBuildTask {
    private node = 0;
    private first = 0;
    private count = 0;
    private depth = 0;

    public getNode(): number {
        return this.node;
    }

    public setNode(value: number): void {
        this.node = value;
    }

    public getFirst(): number {
        return this.first;
    }

    public setFirst(value: number): void {
        this.first = value;
    }

    public getCount(): number {
        return this.count;
    }

    public setCount(value: number): void {
        this.count = value;
    }

    public getDepth(): number {
        return this.depth;
    }

    public setDepth(value: number): void {
        this.depth = value;
    }
}
