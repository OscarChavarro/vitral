/**
Edge of a triangulation, as one of its two faces and the index in it of the
vertex that is opposite to the edge, or as its two vertices.
*/
export class _HandlePair<First, Second> {
    private first: First;
    private second: Second;

    public constructor(first: First, second: Second) {
        this.first = first;
        this.second = second;
    }

    public copy(): _HandlePair<First, Second> {
        return new _HandlePair<First, Second>(this.first, this.second);
    }

    public equals(other: _HandlePair<First, Second>): boolean {
        return this.first === other.first && this.second === other.second;
    }

    public getFirst(): First {
        return this.first;
    }

    public setFirst(value: First): void {
        this.first = value;
    }

    public getSecond(): Second {
        return this.second;
    }

    public setSecond(value: Second): void {
        this.second = value;
    }
}
