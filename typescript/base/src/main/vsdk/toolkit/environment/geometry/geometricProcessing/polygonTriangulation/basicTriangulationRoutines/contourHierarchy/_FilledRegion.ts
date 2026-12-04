import type { _IndexedVertex } from "./_IndexedVertex.js";

/**
Connected piece of the interior of a polygon. The outer contour is
counterclockwise and the holes are clockwise.
*/
export class _FilledRegion {
    private readonly outer: _IndexedVertex[];
    private readonly holes: _IndexedVertex[][] = [];

    public constructor(outer: _IndexedVertex[]) {
        this.outer = outer;
    }

    public getOuter(): _IndexedVertex[] {
        return this.outer;
    }

    public getHoles(): _IndexedVertex[][] {
        return this.holes;
    }
}
