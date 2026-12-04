/** Orders points by x, and then by y. Positive and negative zeros are equal. */
export class _PlanarPointKey {
    public readonly x: number;
    public readonly y: number;

    public constructor(x: number, y: number) {
        this.x = x;
        this.y = y;
    }

    public compareTo(other: _PlanarPointKey): number {
        if (this.x !== other.x) {
            return this.x < other.x ? -1 : 1;
        }
        if (this.y !== other.y) {
            return this.y < other.y ? -1 : 1;
        }
        return 0;
    }
}
