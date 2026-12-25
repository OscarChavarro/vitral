export class CircularListLink {
    private nextLink: CircularListLink | null;

    public constructor() {
        this.nextLink = null;
    }

    public getNextLink(): CircularListLink | null {
        return this.nextLink;
    }

    public setNextLink(value: CircularListLink | null): void {
        this.nextLink = value;
    }
}
