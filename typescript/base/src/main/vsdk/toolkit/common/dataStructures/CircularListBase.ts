import { CircularListLink } from "./CircularListLink.js";

export class CircularListBase {
    private last: CircularListLink | null;

    public constructor() {
        this.last = null;
    }

    public addLink(data: CircularListLink): void {
        if (this.last !== null) {
            data.setNextLink(this.last.getNextLink());
        } else {
            this.last = data;
        }
        this.last.setNextLink(data);
    }

    public appendLink(data: CircularListLink): void {
        if (this.last !== null) {
            data.setNextLink(this.last.getNextLink());
            this.last.setNextLink(data);
            this.last = data;
        } else {
            this.last = data;
            data.setNextLink(data);
        }
    }

    public remove(): CircularListLink | null {
        if (this.last === null) {
            return null;
        }

        const first = this.last.getNextLink() as CircularListLink;
        if (first === this.last) {
            this.last = null;
        } else {
            this.last.setNextLink(first.getNextLink());
        }

        return first;
    }

    public clear(): void {
        this.last = null;
    }

    public lastLink(): CircularListLink | null {
        return this.last;
    }
}
