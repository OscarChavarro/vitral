import { CircularListLink } from "./CircularListLink.js";

export class CircularListNode<T> extends CircularListLink {
    private data: T;

    public constructor(inData: T) {
        super();
        this.data = inData;
    }

    public getData(): T {
        return this.data;
    }
}
