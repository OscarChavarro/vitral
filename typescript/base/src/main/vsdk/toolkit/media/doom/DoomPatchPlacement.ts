/**
A patch of a texture (a record of a texture of TEXTURE1 or TEXTURE2): the
name of the patch, its index in PNAMES, which gives the name, and the texel
of the texture where its top left corner goes, which may be outside the
texture
*/
export class DoomPatchPlacement {
    private readonly patchName: string;
    private readonly originX: number;
    private readonly originY: number;
    private readonly patchIndex: number;

    /**
    @param inPatchIndex the index of the patch in PNAMES, or -1 when it is not known
    */
    public constructor(inPatchName = "", inOriginX = 0, inOriginY = 0, inPatchIndex = -1) {
        this.patchIndex = inPatchIndex;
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

    /** @return the index of the patch in PNAMES, or -1 when it is not known */
    public getPatchIndex(): number {
        return this.patchIndex;
    }
}
