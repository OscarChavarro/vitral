/**
A record of the SECTORS lump: a region of the map with a floor and a
ceiling. Heights are in map units and
the flats are named as in the WAD. The special and the tag are kept as
numbers; each game gives them a meaning.
*/
export class DoomSector {
    private readonly floorHeight: number;
    private readonly ceilingHeight: number;
    private readonly floorFlat: string;
    private readonly ceilingFlat: string;
    private readonly lightLevel: number;
    private readonly special: number;
    private readonly tag: number;

    public constructor(
        inFloorHeight = 0,
        inCeilingHeight = 0,
        inFloorFlat = "",
        inCeilingFlat = "",
        inLightLevel = 0,
        inSpecial = 0,
        inTag = 0,
    ) {
        this.floorHeight = inFloorHeight;
        this.ceilingHeight = inCeilingHeight;
        this.floorFlat = inFloorFlat;
        this.ceilingFlat = inCeilingFlat;
        this.lightLevel = inLightLevel;
        this.special = inSpecial;
        this.tag = inTag;
    }

    public getFloorHeight(): number {
        return this.floorHeight;
    }

    public getCeilingHeight(): number {
        return this.ceilingHeight;
    }

    public getFloorFlat(): string {
        return this.floorFlat;
    }

    public getCeilingFlat(): string {
        return this.ceilingFlat;
    }

    public getLightLevel(): number {
        return this.lightLevel;
    }

    public getSpecial(): number {
        return this.special;
    }

    public getTag(): number {
        return this.tag;
    }
}
