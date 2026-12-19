import { ArrayList } from "../../../../java/util/ArrayList.js";
import type { DoomPatchPlacement } from "./DoomPatchPlacement.js";
import type { DoomPicture } from "./DoomPicture.js";
import type { DoomTextureDefinition } from "./DoomTextureDefinition.js";

/**
Port of `vsdk.toolkit.media.doom.DoomTextureComposition`.

A wall texture of the Doom engine seen as what makes it: its definition in
TEXTURE1 or TEXTURE2, the picture of each of its patches, in the order they
are drawn (an empty one for a patch that the WAD has not), and the texture
that they compose
*/
export class DoomTextureComposition {
    private readonly lump: string;
    private readonly index: number;
    private readonly definition: DoomTextureDefinition;
    private readonly pictures: ArrayList<DoomPicture>;
    private readonly texture: DoomPicture;

    /**
    @param lump the name of the lump of the definition, such as "TEXTURE1"
    @param index the place of the texture in that lump
    @param pictures the picture of each patch of the definition
    */
    public constructor(
        lump: string,
        index: number,
        definition: DoomTextureDefinition,
        pictures: ArrayList<DoomPicture>,
    ) {
        this.lump = lump;
        this.index = index;
        this.definition = definition;
        this.pictures = new ArrayList<DoomPicture>(pictures);
        this.texture = definition.compose(pictures);
    }

    public getLump(): string {
        return this.lump;
    }

    public getIndex(): number {
        return this.index;
    }

    public getDefinition(): DoomTextureDefinition {
        return this.definition;
    }

    /** @return the texture, with its patches drawn */
    public getTexture(): DoomPicture {
        return this.texture;
    }

    public getPatchCount(): number {
        return this.pictures.size();
    }

    public getPlacement(patch: number): DoomPatchPlacement {
        return this.definition.getPatches().get(patch);
    }

    /** @return the picture of a patch, empty when the WAD has not its lump */
    public getPatchPicture(patch: number): DoomPicture {
        return this.pictures.get(patch);
    }
}
