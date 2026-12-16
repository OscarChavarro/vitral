import { ArrayList } from "../../../../java/util/ArrayList.js";

/**
Port of `vsdk.toolkit.media.doom.DoomPictureAnimation`.

An animation of the Doom engine: the names of the flats or of the wall textures that take turns, in their order. Every
place of the map that shows one of them shows the next one after some tics, and the first one after the last one, so
that each place starts with the picture it names.
*/
export class DoomPictureAnimation {
    private readonly flat: boolean;
    private readonly names: ArrayList<string>;
    private readonly ticsPerFrame: number;

    /**
    @param inFlat whether its pictures are flats or wall textures
    @param inNames the names of its frames, at least one
    @param inTicsPerFrame how long each frame is shown, in tics, at least 1
    */
    public constructor(inFlat: boolean, inNames: ArrayList<string>, inTicsPerFrame: number) {
        this.flat = inFlat;
        this.names = new ArrayList<string>(inNames);
        this.ticsPerFrame = inTicsPerFrame;
    }

    public isFlat(): boolean {
        return this.flat;
    }

    public getNames(): ArrayList<string> {
        return this.names;
    }

    public getTicsPerFrame(): number {
        return this.ticsPerFrame;
    }

    /**
    The frame with a name, looked for without case, or -1
    */
    public indexOf(name: string): number {
        for (let i = 0; i < this.names.size(); i++) {
            if (this.names.get(i).toUpperCase() === name.toUpperCase()) {
                return i;
            }
        }
        return -1;
    }

    /**
    The picture that a place which names one of the frames shows at a tic, from 0; the same name when it is not a frame
    */
    public getNameAt(name: string, tic: number): string {
        const index = this.indexOf(name);
        return index < 0 ? name : this.names.get((index + Math.trunc(tic / this.ticsPerFrame)) % this.names.size());
    }
}
