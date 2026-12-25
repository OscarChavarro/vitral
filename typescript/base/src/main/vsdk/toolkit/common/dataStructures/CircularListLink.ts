export class CircularListLink {
    /// ARENA: next link of the same ring; whoever adds the links owns them
    private nextLinkRef: CircularListLink | null;

    public constructor() {
        this.nextLinkRef = null;
    }

    /// ARENA (return): attribute `nextLinkRef`
    public getNextLink(): CircularListLink | null {
        return this.nextLinkRef;
    }

    /// ARENA: `valueRef`: kept in attribute `nextLinkRef`
    public setNextLink(valueRef: CircularListLink | null): void {
        this.nextLinkRef = valueRef;
    }
}
