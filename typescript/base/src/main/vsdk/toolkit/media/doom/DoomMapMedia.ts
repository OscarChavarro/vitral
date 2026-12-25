import { ArrayList } from "../../../../java/util/ArrayList.js";
import type { RGBColorPalette } from "../palette/RGBColorPalette.js";
import { DoomPicture } from "./DoomPicture.js";
import type { DoomPictureAnimation } from "./DoomPictureAnimation.js";

/**
The images a map of the Doom engine shows: the palette, the wall textures
and the flats its sides and sectors name, and its sky texture. Names are
looked for without case, as the engine does; the name of no texture ("-")
and a texture or a flat that the WAD has not give an empty picture.

It also has the animations of those textures and flats, with the pictures of
all their frames, also those that the map does not name.

C++ owns the palette it is given and forbids copies; TypeScript keeps the
palette given.
*/
export class DoomMapMedia {
    /// OWN: part of this object; released with it
    private readonly palette: RGBColorPalette;
    private readonly textureNames: ArrayList<string>;
    private readonly textures: ArrayList<DoomPicture>;
    private readonly flatNames: ArrayList<string>;
    private readonly flats: ArrayList<DoomPicture>;
    private readonly sky: DoomPicture;
    private readonly none: DoomPicture;
    private readonly animations: ArrayList<DoomPictureAnimation>;

    /// OWN: `inPalette`: ownership passes to this object; released with it
    public constructor(
        inPalette: RGBColorPalette,
        inTextureNames: ArrayList<string>,
        inTextures: ArrayList<DoomPicture>,
        inFlatNames: ArrayList<string>,
        inFlats: ArrayList<DoomPicture>,
        inSky: DoomPicture,
        inAnimations: ArrayList<DoomPictureAnimation> = new ArrayList<DoomPictureAnimation>(),
    ) {
        this.palette = inPalette;
        this.textureNames = new ArrayList<string>(inTextureNames);
        this.textures = new ArrayList<DoomPicture>(inTextures);
        this.flatNames = new ArrayList<string>(inFlatNames);
        this.flats = new ArrayList<DoomPicture>(inFlats);
        this.sky = inSky;
        this.none = new DoomPicture();
        this.animations = new ArrayList<DoomPictureAnimation>(inAnimations);
    }

    private static find(names: ArrayList<string>, name: string): number {
        for (let i = 0; i < names.size(); i++) {
            if (names.get(i).toUpperCase() === name.toUpperCase()) {
                return i;
            }
        }
        return -1;
    }

    public getPalette(): RGBColorPalette {
        return this.palette;
    }

    public getTextureNames(): ArrayList<string> {
        return this.textureNames;
    }

    public getFlatNames(): ArrayList<string> {
        return this.flatNames;
    }

    public getTexture(name: string): DoomPicture {
        const i = DoomMapMedia.find(this.textureNames, name);
        return i < 0 ? this.none : this.textures.get(i);
    }

    public getFlat(name: string): DoomPicture {
        const i = DoomMapMedia.find(this.flatNames, name);
        return i < 0 ? this.none : this.flats.get(i);
    }

    public getSky(): DoomPicture {
        return this.sky;
    }

    public getAnimations(): ArrayList<DoomPictureAnimation> {
        return this.animations;
    }

    /**
    The animation of a flat or of a wall texture, or null when it does not change
    */
    /// BORROW (return): animation inside this object, or null; valid while it lives
    public findAnimation(name: string, flat: boolean): DoomPictureAnimation | null {
        for (let i = 0; i < this.animations.size(); i++) {
            if (this.animations.get(i).isFlat() === flat && this.animations.get(i).indexOf(name) >= 0) {
                return this.animations.get(i);
            }
        }
        return null;
    }
}
