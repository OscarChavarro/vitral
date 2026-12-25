export class CsgRayEventCursor {
    private index: number;

    public constructor() {
        this.index = 0;
    }

    public getIndex(): number {
        return this.index;
    }

    public setIndex(value: number): void {
        this.index = value;
    }
}
