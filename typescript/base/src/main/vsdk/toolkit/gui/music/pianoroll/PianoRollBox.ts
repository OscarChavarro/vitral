/**
Port of `vsdk.toolkit.gui.music.pianoroll.PianoRollBox`.

Where a part of a `PianoRoll` is: a rectangle in pixels, from its upper left
corner
*/
export class PianoRollBox {
    private readonly x: number;
    private readonly y: number;
    private readonly width: number;
    private readonly height: number;

    public constructor(inX: number, inY: number, inWidth: number, inHeight: number) {
        this.x = inX;
        this.y = inY;
        this.width = inWidth;
        this.height = inHeight;
    }

    public getX(): number {
        return this.x;
    }

    public getY(): number {
        return this.y;
    }

    public getWidth(): number {
        return this.width;
    }

    public getHeight(): number {
        return this.height;
    }

    public getRight(): number {
        return this.x + this.width;
    }

    public getBottom(): number {
        return this.y + this.height;
    }

    public contains(inX: number, inY: number): boolean {
        return inX >= this.x && inX < this.x + this.width && inY >= this.y && inY < this.y + this.height;
    }

    /**
    The part of this rectangle inside another one; without width or height when
    there is none
    */
    public clipTo(other: PianoRollBox): PianoRollBox {
        const left = Math.max(this.x, other.x);
        const top = Math.max(this.y, other.y);
        return new PianoRollBox(
            left,
            top,
            Math.max(0.0, Math.min(this.getRight(), other.getRight()) - left),
            Math.max(0.0, Math.min(this.getBottom(), other.getBottom()) - top),
        );
    }
}
