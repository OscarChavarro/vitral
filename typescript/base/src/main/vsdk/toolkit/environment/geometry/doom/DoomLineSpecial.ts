/**
Port of `vsdk.toolkit.environment.geometry.doom.DoomLineSpecial`. A Java enum whose constants carry fields is a class with one
frozen instance per constant, in declaration order, so that `values()`, `name()` and `ordinal()` answer what the Java
ones answer.

The specials of a record of the LINEDEFS lump (DoomLine.getSpecial) that change how the line is drawn without any action
of the player. The other ones (doors, lifts, exits...) are kept in the number, and each game gives them a meaning.
*/
export class DoomLineSpecial {
    /** The textures of its front side move one texel to the left in each tic */
    public static readonly SCROLL_FRONT_SIDE = new DoomLineSpecial("SCROLL_FRONT_SIDE", 0, 48);

    private static readonly VALUES: readonly DoomLineSpecial[] = [DoomLineSpecial.SCROLL_FRONT_SIDE];

    private constructor(
        private readonly constantName: string,
        private readonly constantOrdinal: number,
        private readonly number: number,
    ) {
        Object.freeze(this);
    }

    public static values(): DoomLineSpecial[] {
        return [...DoomLineSpecial.VALUES];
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
    The number of the special in the line
    */
    public getNumber(): number {
        return this.number;
    }

    /**
    Whether the special of a line is this one
    */
    public isSpecial(special: number): boolean {
        return special === this.number;
    }
}
