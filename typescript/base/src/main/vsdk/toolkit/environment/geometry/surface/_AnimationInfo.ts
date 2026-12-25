/** MD2 animation range metadata (Java's package private `_AnimationInfo`). */
export class _AnimationInfo {
    private name: string | null = null;
    //int number; // Not the number of frames but the order.
    /** Java `short` */
    private start = 0;
    /** Java `short` */
    private end = 0;

    public constructor();
    public constructor(ai: _AnimationInfo);
    public constructor(ai?: _AnimationInfo) {
        if (ai !== undefined) {
            this.name = ai.name;
            this.start = ai.start;
            this.end = ai.end;
        }
    }

    public getName(): string | null {
        return this.name;
    }

    public setName(value: string | null): void {
        this.name = value;
    }

    public getStart(): number {
        return this.start;
    }

    public setStart(value: number): void {
        this.start = value;
    }

    public getEnd(): number {
        return this.end;
    }

    public setEnd(value: number): void {
        this.end = value;
    }
}
