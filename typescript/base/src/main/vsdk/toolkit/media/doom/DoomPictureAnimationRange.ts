/**
Port of `vsdk.toolkit.media.doom.DoomPictureAnimationRange`. A Java enum whose constants carry fields is a class with one
frozen instance per constant, in declaration order, so that `values()`, `name()` and `ordinal()` answer what the Java
ones answer.

The animations of the pictures of the Doom engine (the table animdefs of P_InitPicAnims): the flats (the liquids) and
the wall textures that change while the game is played. Each one is given by the names of its first and its last
picture; its frames are all the pictures between them in the order of the WAD, so the names between them are not here.
A WAD has only the ones of its episodes.
*/
export class DoomPictureAnimationRange {
    public static readonly NUKAGE = new DoomPictureAnimationRange("NUKAGE", 0, true, "NUKAGE1", "NUKAGE3");
    public static readonly FWATER = new DoomPictureAnimationRange("FWATER", 1, true, "FWATER1", "FWATER4");
    public static readonly SWATER = new DoomPictureAnimationRange("SWATER", 2, true, "SWATER1", "SWATER4");
    public static readonly LAVA = new DoomPictureAnimationRange("LAVA", 3, true, "LAVA1", "LAVA4");
    public static readonly BLOOD = new DoomPictureAnimationRange("BLOOD", 4, true, "BLOOD1", "BLOOD3");
    public static readonly RROCK = new DoomPictureAnimationRange("RROCK", 5, true, "RROCK05", "RROCK08");
    public static readonly SLIME_WATER = new DoomPictureAnimationRange("SLIME_WATER", 6, true, "SLIME01", "SLIME04");
    public static readonly SLIME_BROWN = new DoomPictureAnimationRange("SLIME_BROWN", 7, true, "SLIME05", "SLIME08");
    public static readonly SLIME_ROCK = new DoomPictureAnimationRange("SLIME_ROCK", 8, true, "SLIME09", "SLIME12");
    public static readonly BLODGR = new DoomPictureAnimationRange("BLODGR", 9, false, "BLODGR1", "BLODGR4");
    public static readonly SLADRIP = new DoomPictureAnimationRange("SLADRIP", 10, false, "SLADRIP1", "SLADRIP3");
    public static readonly BLODRIP = new DoomPictureAnimationRange("BLODRIP", 11, false, "BLODRIP1", "BLODRIP4");
    public static readonly FIREWALL = new DoomPictureAnimationRange("FIREWALL", 12, false, "FIREWALA", "FIREWALL");
    public static readonly GSTFONT = new DoomPictureAnimationRange("GSTFONT", 13, false, "GSTFONT1", "GSTFONT3");
    public static readonly FIRELAVA = new DoomPictureAnimationRange("FIRELAVA", 14, false, "FIRELAV3", "FIRELAVA");
    public static readonly FIREMAG = new DoomPictureAnimationRange("FIREMAG", 15, false, "FIREMAG1", "FIREMAG3");
    public static readonly FIREBLU = new DoomPictureAnimationRange("FIREBLU", 16, false, "FIREBLU1", "FIREBLU2");
    public static readonly ROCKRED = new DoomPictureAnimationRange("ROCKRED", 17, false, "ROCKRED1", "ROCKRED3");
    public static readonly BFALL = new DoomPictureAnimationRange("BFALL", 18, false, "BFALL1", "BFALL4");
    public static readonly SFALL = new DoomPictureAnimationRange("SFALL", 19, false, "SFALL1", "SFALL4");
    public static readonly WFALL = new DoomPictureAnimationRange("WFALL", 20, false, "WFALL1", "WFALL4");
    public static readonly DBRAIN = new DoomPictureAnimationRange("DBRAIN", 21, false, "DBRAIN1", "DBRAIN4");

    /** How long the engine shows each frame, in tics */
    public static readonly TICS_PER_FRAME = 8;

    private static readonly VALUES: readonly DoomPictureAnimationRange[] = [
        DoomPictureAnimationRange.NUKAGE,
        DoomPictureAnimationRange.FWATER,
        DoomPictureAnimationRange.SWATER,
        DoomPictureAnimationRange.LAVA,
        DoomPictureAnimationRange.BLOOD,
        DoomPictureAnimationRange.RROCK,
        DoomPictureAnimationRange.SLIME_WATER,
        DoomPictureAnimationRange.SLIME_BROWN,
        DoomPictureAnimationRange.SLIME_ROCK,
        DoomPictureAnimationRange.BLODGR,
        DoomPictureAnimationRange.SLADRIP,
        DoomPictureAnimationRange.BLODRIP,
        DoomPictureAnimationRange.FIREWALL,
        DoomPictureAnimationRange.GSTFONT,
        DoomPictureAnimationRange.FIRELAVA,
        DoomPictureAnimationRange.FIREMAG,
        DoomPictureAnimationRange.FIREBLU,
        DoomPictureAnimationRange.ROCKRED,
        DoomPictureAnimationRange.BFALL,
        DoomPictureAnimationRange.SFALL,
        DoomPictureAnimationRange.WFALL,
        DoomPictureAnimationRange.DBRAIN,
    ];

    private constructor(
        private readonly constantName: string,
        private readonly constantOrdinal: number,
        private readonly flat: boolean,
        private readonly firstName: string,
        private readonly lastName: string,
    ) {
        Object.freeze(this);
    }

    /// OWN (return): new list of the static values; the caller owns it
    public static values(): DoomPictureAnimationRange[] {
        return [...DoomPictureAnimationRange.VALUES];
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
    Whether its pictures are flats or wall textures
    */
    public isFlat(): boolean {
        return this.flat;
    }

    public getFirstName(): string {
        return this.firstName;
    }

    public getLastName(): string {
        return this.lastName;
    }
}
