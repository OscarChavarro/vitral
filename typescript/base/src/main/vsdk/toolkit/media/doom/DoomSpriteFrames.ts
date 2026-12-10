import { ArrayList } from "../../../../java/util/ArrayList.js";
import type { DoomPicture } from "./DoomPicture.js";

/**
Pictures of the frames of sprites of a WAD, each one with the name of its lump (the sprite, the frame as a letter
and the rotation: PISGA0), and with its offsets, which place it on the screen or on its thing
*/
export class DoomSpriteFrames {
    private readonly names: ArrayList<string>;
    private readonly pictures: ArrayList<DoomPicture>;

    public constructor(inNames: ArrayList<string>, inPictures: ArrayList<DoomPicture>) {
        this.names = new ArrayList<string>(inNames);
        this.pictures = new ArrayList<DoomPicture>(inPictures);
    }

    public getCount(): number {
        return this.names.size();
    }

    public getName(frame: number): string {
        return this.names.get(frame);
    }

    public getPicture(frame: number): DoomPicture {
        return this.pictures.get(frame);
    }

    /**
    The frame of a lump name, without case, or -1
    */
    public find(name: string): number {
        for (let i = 0; i < this.getCount(); i++) {
            if (this.names.get(i).toUpperCase() === name.toUpperCase()) {
                return i;
            }
        }
        return -1;
    }
}
