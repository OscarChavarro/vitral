import { Vector2Di } from "../../../mathCore/linealAlgebra/Vector2Di.js";

/**
A record of the SIDEDEFS lump: the face of a line towards one sector, with
the textures of its upper, lower and middle parts and the offset of those
textures, in map units. "-" names no texture, as in the WAD.
*/
export class DoomLineSide {
    private readonly textureOffset: Vector2Di;
    private readonly upperTexture: string;
    private readonly lowerTexture: string;
    private readonly middleTexture: string;
    private readonly sector: number;

    public constructor(
        inTextureOffset: Vector2Di = new Vector2Di(),
        inUpperTexture = "",
        inLowerTexture = "",
        inMiddleTexture = "",
        inSector = 0,
    ) {
        this.textureOffset = inTextureOffset;
        this.upperTexture = inUpperTexture;
        this.lowerTexture = inLowerTexture;
        this.middleTexture = inMiddleTexture;
        this.sector = inSector;
    }

    public getTextureOffset(): Vector2Di {
        return this.textureOffset;
    }

    public getUpperTexture(): string {
        return this.upperTexture;
    }

    public getLowerTexture(): string {
        return this.lowerTexture;
    }

    public getMiddleTexture(): string {
        return this.middleTexture;
    }

    /**
    Index in DoomMap.getSectors()
    */
    public getSector(): number {
        return this.sector;
    }
}
