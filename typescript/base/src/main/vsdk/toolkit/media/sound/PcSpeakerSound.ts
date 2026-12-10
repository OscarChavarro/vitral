import { ArrayList } from "../../../../java/util/ArrayList.js";

/**
A sound of the PC speaker, as the DMX sound library of the Doom engine plays it (the DP* lumps of Doom and Strife,
the PC speaker lumps of Heretic and Hexen): one tone for each 1/140 of a second, 0 for the silence and from 1 to 127
an index in the table of frequencies of DMX.
*/
export class PcSpeakerSound {
    /// The tones of a second
    public static readonly TONES_PER_SECOND = 140;

    private readonly tones: ArrayList<number>;

    public constructor(inTones: ArrayList<number>) {
        this.tones = new ArrayList<number>(inTones);
    }

    /**
    The number of tones
    */
    public getLength(): number {
        return this.tones.size();
    }

    public getTone(index: number): number {
        return this.tones.get(index);
    }

    public getTones(): ArrayList<number> {
        return this.tones;
    }
}
