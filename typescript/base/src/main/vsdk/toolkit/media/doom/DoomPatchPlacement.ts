/**
A patch of a texture (a record of a texture of TEXTURE1 or TEXTURE2): the
name of the patch (from PNAMES) and the texel of the texture where its
top left corner goes, which may be outside the texture
*/
export class DoomPatchPlacement {
    private readonly patchName: string;
    private readonly originX: number;
    private readonly originY: number;

    public constructor(inPatchName = "", inOriginX = 0, inOriginY = 0) {
        this.patchName = inPatchName;
        this.originX = inOriginX;
        this.originY = inOriginY;
    }

    public getPatchName(): string {
        return this.patchName;
    }

    public getOriginX(): number {
        return this.originX;
    }

    public getOriginY(): number {
        return this.originY;
    }
}
