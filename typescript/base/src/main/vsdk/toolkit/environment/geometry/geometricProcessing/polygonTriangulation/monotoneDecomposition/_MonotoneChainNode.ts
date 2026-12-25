export class _MonotoneChainNode {
    private vertexIndex = 0;
    private nextNodeIndex = 0;
    private previousNodeIndex = 0;
    private marked = false;

    public getVertexIndex(): number {
        return this.vertexIndex;
    }

    public setVertexIndex(value: number): void {
        this.vertexIndex = value;
    }

    public getNextNodeIndex(): number {
        return this.nextNodeIndex;
    }

    public setNextNodeIndex(value: number): void {
        this.nextNodeIndex = value;
    }

    public getPreviousNodeIndex(): number {
        return this.previousNodeIndex;
    }

    public setPreviousNodeIndex(value: number): void {
        this.previousNodeIndex = value;
    }

    public isMarked(): boolean {
        return this.marked;
    }

    public setMarked(value: boolean): void {
        this.marked = value;
    }
}
