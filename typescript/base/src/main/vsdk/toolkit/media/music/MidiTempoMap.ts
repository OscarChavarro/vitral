import { ArrayList } from "../../../../java/util/ArrayList.js";
import { MidiEventMetaType } from "./MidiEventMetaType.js";
import type { MidiSequence } from "./MidiSequence.js";

/**
Port of `vsdk.toolkit.media.music.MidiTempoMap`.

The seconds of the ticks of a `MidiSequence`, and the ticks of its seconds:
its division and the changes of tempo of all of its tracks. Without any, a
quarter note lasts half a second. With the SMPTE division, a tick always
lasts the same.
*/
export class MidiTempoMap {
    /// The microseconds of a quarter note of a sequence that does not say it
    public static readonly DEFAULT_TEMPO = 500000;
    private static readonly MICROSECONDS = 1000000.0;

    /// The tick where each tempo starts, its seconds, and the seconds of its ticks
    private readonly ticks: ArrayList<number>;
    private readonly starts: ArrayList<number>;
    private readonly tickLengths: ArrayList<number>;

    public constructor(sequence: MidiSequence) {
        this.ticks = new ArrayList<number>();
        this.starts = new ArrayList<number>();
        this.tickLengths = new ArrayList<number>();
        const division = sequence.getDivision();
        if ((division & 0x8000) !== 0) {
            // The high byte is minus the frames of a second, and the low one the ticks of a frame
            const framesPerSecond = 256 - (division >> 8);
            this.addTempo(0, 0.0, 1.0 / Math.max(1, framesPerSecond * (division & 0xff)));
            return;
        }
        const ticksPerQuarter = Math.max(1, division);
        this.addTempo(0, 0.0, MidiTempoMap.DEFAULT_TEMPO / MidiTempoMap.MICROSECONDS / ticksPerQuarter);
        const events = sequence.getEventsInOrder();
        for (let i = 0; i < events.size(); i++) {
            const event = events.get(i);
            if (event.getMetaType() === MidiEventMetaType.TEMPO) {
                this.addTempo(
                    event.getTick(),
                    this.getSeconds(event.getTick()),
                    event.getTempo() / MidiTempoMap.MICROSECONDS / ticksPerQuarter,
                );
            }
        }
    }

    private addTempo(tick: number, start: number, tickLength: number): void {
        this.ticks.add(tick);
        this.starts.add(start);
        this.tickLengths.add(tickLength);
    }

    public getSeconds(tick: number): number {
        let tempo = this.ticks.size() - 1;
        while (tempo > 0 && this.ticks.get(tempo) > tick) {
            tempo--;
        }
        return this.starts.get(tempo) + (tick - this.ticks.get(tempo)) * this.tickLengths.get(tempo);
    }

    public getTick(seconds: number): number {
        let tempo = this.starts.size() - 1;
        while (tempo > 0 && this.starts.get(tempo) > seconds) {
            tempo--;
        }
        return this.ticks.get(tempo) + (seconds - this.starts.get(tempo)) / this.tickLengths.get(tempo);
    }
}
