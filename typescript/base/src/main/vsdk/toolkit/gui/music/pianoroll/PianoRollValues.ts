import { ArrayList } from "../../../../../java/util/ArrayList.js";

/**
Port of `vsdk.toolkit.gui.music.pianoroll.PianoRollValues`.

The values of something that the music changes while it plays, the volume or
the pan of a track, from 0 to 127: each one lasts up to the next change
*/
export class PianoRollValues {
    private readonly firstValue: number;
    private readonly times: ArrayList<number>;
    private readonly values: ArrayList<number>;

    /**
    @param inFirstValue the value before the first change
    */
    public constructor(inFirstValue: number) {
        this.firstValue = inFirstValue;
        this.times = new ArrayList<number>();
        this.values = new ArrayList<number>();
    }

    /**
    Adds a change, after the ones added before
    */
    public addChange(time: number, value: number): void {
        this.times.add(time);
        this.values.add(value);
    }

    public getChangeCount(): number {
        return this.times.size();
    }

    public getValueAt(time: number): number {
        let value = this.firstValue;
        for (let i = 0; i < this.times.size() && this.times.get(i) <= time; i++) {
            value = this.values.get(i);
        }
        return value;
    }
}
