import { ArrayList } from "../../../../java/util/ArrayList.js";
import type { DoomPatchPlacement } from "./DoomPatchPlacement.js";
import { DoomPicture } from "./DoomPicture.js";

/**
A wall texture of the Doom engine, as TEXTURE1 and TEXTURE2 define it: a
name, a size and the patches that make it, in the order they are drawn
*/
export class DoomTextureDefinition {
    private readonly name: string;
    private readonly width: number;
    private readonly height: number;
    private readonly patches: ArrayList<DoomPatchPlacement>;

    public constructor(
        inName = "",
        inWidth = 0,
        inHeight = 0,
        inPatches: ArrayList<DoomPatchPlacement> = new ArrayList<DoomPatchPlacement>(),
    ) {
        this.name = inName;
        this.width = inWidth;
        this.height = inHeight;
        this.patches = new ArrayList<DoomPatchPlacement>(inPatches);
    }

    public getName(): string {
        return this.name;
    }

    public getWidth(): number {
        return this.width;
    }

    public getHeight(): number {
        return this.height;
    }

    public getPatches(): ArrayList<DoomPatchPlacement> {
        return this.patches;
    }

    /**
    The texture: the pictures of its patches (in the order of getPatches();
    an empty picture for a patch that is missing) drawn over a transparent
    texture, each one at its origin and cut to the texture
    */
    public compose(pictures: ArrayList<DoomPicture>): DoomPicture {
        const indexes = new ArrayList<number>();
        const opaque = new ArrayList<number>();
        for (let i = 0; i < this.width * this.height; i++) {
            indexes.add(0);
            opaque.add(0);
        }
        for (let p = 0; p < this.patches.size() && p < pictures.size(); p++) {
            const picture = pictures.get(p);
            const placement = this.patches.get(p);
            for (let y = 0; y < picture.getHeight(); y++) {
                const ty = placement.getOriginY() + y;
                for (let x = 0; x < picture.getWidth(); x++) {
                    const tx = placement.getOriginX() + x;
                    if (tx < 0 || tx >= this.width || ty < 0 || ty >= this.height || !picture.isOpaque(x, y)) {
                        continue;
                    }
                    indexes.set(ty * this.width + tx, picture.getIndex(x, y) & 0xff);
                    opaque.set(ty * this.width + tx, 1);
                }
            }
        }
        return new DoomPicture(this.width, this.height, 0, 0, indexes, opaque);
    }
}
