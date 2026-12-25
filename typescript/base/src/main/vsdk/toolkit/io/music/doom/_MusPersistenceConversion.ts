import { ArrayList } from "../../../../../java/util/ArrayList.js";
import { GeneralMidi } from "../../../media/music/GeneralMidi.js";
import { MidiEvent } from "../../../media/music/MidiEvent.js";
import type { MidiEventCommand } from "../../../media/music/MidiEventCommand.js";
import { MidiEventController } from "../../../media/music/MidiEventController.js";
import { MidiTrack } from "../../../media/music/MidiTrack.js";
import { MusPersistence } from "./MusPersistence.js";

/**
The conversion of one score: the bytes that remain in its lump, its MIDI
channels, and the track made
*/
export class _MusPersistenceConversion {
    private remaining: number;
    private readonly midiChannels: number[];
    private readonly track: MidiTrack;
    private readonly eventIndexes: ArrayList<number>;
    private tick: number;

    /// The ticks after the last event read
    private delay: number;
    private ended: boolean;
    private valid: boolean;

    public constructor(inRemaining: number) {
        this.remaining = inRemaining;
        this.midiChannels = new Array<number>(MusPersistence.CHANNELS).fill(0);
        for (let i = 0; i < MusPersistence.CHANNELS; i++) {
            this.midiChannels[i] = -1;
        }
        this.track = new MidiTrack();
        this.eventIndexes = new ArrayList<number>();
        this.tick = 0;
        this.delay = 0;
        this.ended = false;
        this.valid = true;
    }

    public getRemaining(): number {
        return this.remaining;
    }

    public getTrack(): MidiTrack {
        return this.track;
    }

    public getEventIndexes(): ArrayList<number> {
        return this.eventIndexes;
    }

    public getTick(): number {
        return this.tick;
    }

    public setTick(value: number): void {
        this.tick = value;
    }

    public getDelay(): number {
        return this.delay;
    }

    public setDelay(value: number): void {
        this.delay = value;
    }

    public isEnded(): boolean {
        return this.ended;
    }

    public setEnded(value: boolean): void {
        this.ended = value;
    }

    public isValid(): boolean {
        return this.valid;
    }

    public setValid(value: boolean): void {
        this.valid = value;
    }

    /**
    Whether the lump has the next bytes of the score, which are then taken; without them it is not valid
    */
    public take(bytes: number): boolean {
        if (this.remaining < bytes) {
            this.valid = false;
            return false;
        }
        this.remaining -= bytes;
        return true;
    }

    /**
    The channel after the highest one given, but the percussion one
    */
    public allocateMidiChannel(): number {
        let highest = -1;
        for (let i = 0; i < MusPersistence.CHANNELS; i++) {
            highest = Math.max(highest, this.midiChannels[i]!);
        }
        const channel = highest + 1;
        return channel === GeneralMidi.PERCUSSION_CHANNEL ? channel + 1 : channel;
    }

    /**
    The first time that a channel is used, all its notes go off (the "D_DDTBLU disease")
    */
    public getMidiChannel(musChannel: number): number {
        if (musChannel === MusPersistence.MUS_PERCUSSION) {
            return GeneralMidi.PERCUSSION_CHANNEL;
        }
        if (this.midiChannels[musChannel]! < 0) {
            this.midiChannels[musChannel] = this.allocateMidiChannel();
            this.track.addEvent(
                MidiEvent.ofController(this.tick, this.midiChannels[musChannel]!, MidiEventController.ALL_NOTES_OFF, 0),
            );
        }
        return this.midiChannels[musChannel]!;
    }

    /**
    The event of the lump read now becomes an event of the track
    */
    public addEvent(event: MidiEvent): void {
        this.eventIndexes.add(this.track.getEventCount());
        this.track.addEvent(event);
    }

    /**
    Adds a message of a channel
    */
    public addMessage(command: MidiEventCommand, channel: number, first: number, second: number): void {
        this.addEvent(MidiEvent.ofChannel(this.tick, command, channel, first, second));
    }
}
