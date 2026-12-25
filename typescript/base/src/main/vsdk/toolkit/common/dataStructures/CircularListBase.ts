import { CircularListLink } from "./CircularListLink.js";

export class CircularListBase {
    /// ARENA: last link of the ring, or null; whoever adds the links owns them
    private lastRef: CircularListLink | null;

    public constructor() {
        this.lastRef = null;
    }

    /// ARENA: `dataRef`: kept in attribute `lastRef`
    public addLink(dataRef: CircularListLink): void {
        if (this.lastRef !== null) {
            dataRef.setNextLink(this.lastRef.getNextLink());
        } else {
            this.lastRef = dataRef;
        }
        this.lastRef.setNextLink(dataRef);
    }

    /// ARENA: `dataRef`: kept in attribute `lastRef`
    public appendLink(dataRef: CircularListLink): void {
        if (this.lastRef !== null) {
            dataRef.setNextLink(this.lastRef.getNextLink());
            this.lastRef.setNextLink(dataRef);
            this.lastRef = dataRef;
        } else {
            this.lastRef = dataRef;
            dataRef.setNextLink(dataRef);
        }
    }

    /// ARENA (return): `firstRef`
    public remove(): CircularListLink | null {
        if (this.lastRef === null) {
            return null;
        }

        /// ARENA: result of `CircularListLink.getNextLink`; valid in this function
        const firstRef = this.lastRef.getNextLink() as CircularListLink;
        if (firstRef === this.lastRef) {
            this.lastRef = null;
        } else {
            this.lastRef.setNextLink(firstRef.getNextLink());
        }

        return firstRef;
    }

    public clear(): void {
        this.lastRef = null;
    }

    /// ARENA (return): attribute `lastRef`
    public lastLink(): CircularListLink | null {
        return this.lastRef;
    }
}
