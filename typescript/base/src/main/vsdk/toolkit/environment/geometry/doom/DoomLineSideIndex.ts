/**
Port of `vsdk.toolkit.environment.geometry.doom.DoomLineSideIndex`. A Java enum whose constants carry fields is a class with one
frozen instance per constant, in declaration order, so that `values()`, `name()` and `ordinal()` answer what the Java
ones answer.

The values of the side of a line (DoomLine.getFrontSide, DoomLine.getBackSide) that are not an index in
DoomMap.getLineSides().
*/
export class DoomLineSideIndex {
    /** The line has not that side */
    public static readonly NO_SIDE = new DoomLineSideIndex("NO_SIDE", 0, -1);

    private static readonly VALUES: readonly DoomLineSideIndex[] = [DoomLineSideIndex.NO_SIDE];

    private constructor(
        private readonly constantName: string,
        private readonly constantOrdinal: number,
        private readonly index: number,
    ) {
        Object.freeze(this);
    }

    public static values(): DoomLineSideIndex[] {
        return [...DoomLineSideIndex.VALUES];
    }

    public name(): string {
        return this.constantName;
    }

    public ordinal(): number {
        return this.constantOrdinal;
    }

    public toString(): string {
        return this.constantName;
    }

    /**
    The value in a record of the LINEDEFS lump
    */
    public getIndex(): number {
        return this.index;
    }
}
