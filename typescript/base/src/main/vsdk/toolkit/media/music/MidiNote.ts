import { ArrayList } from "../../../../java/util/ArrayList.js";
import { GeneralMidi } from "./GeneralMidi.js";
import type { MidiEvent } from "./MidiEvent.js";
import { MidiEventController } from "./MidiEventController.js";
import type { MidiTrack } from "./MidiTrack.js";

/**
Port of `vsdk.toolkit.media.music.MidiNote`.

A note of a `MidiTrack`: a key of a channel from the event that presses it to
the one that releases it, presses it again or silences its channel, or to the
end of the track
*/
export class MidiNote {
    private readonly channel: number;
    private readonly key: number;
    private readonly velocity: number;
    private readonly startTick: number;
    private readonly endTick: number;
    private readonly eventIndex: number;

    public constructor(
        inChannel: number,
        inKey: number,
        inVelocity: number,
        inStartTick: number,
        inEndTick: number,
        inEventIndex: number,
    ) {
        this.channel = inChannel;
        this.key = inKey;
        this.velocity = inVelocity;
        this.startTick = inStartTick;
        this.endTick = inEndTick;
        this.eventIndex = inEventIndex;
    }

    /**
    The notes of a track, in the order in which they start
    */
    public static notesOf(track: MidiTrack): ArrayList<MidiNote> {
        // The tick where the note of each event ends, for the events that press a key
        const endTicks: number[] = new Array<number>(track.getEventCount()).fill(0);
        // The event that pressed each key of each channel and was not released yet
        const pressedBy: number[] = new Array<number>(GeneralMidi.CHANNELS * GeneralMidi.KEYS).fill(0);
        for (let at = 0; at < pressedBy.length; at++) {
            pressedBy[at] = -1;
        }
        for (let i = 0; i < track.getEventCount(); i++) {
            const event = track.getEvent(i);
            const firstKey = event.getChannel() * GeneralMidi.KEYS;
            endTicks[i] = track.getLastTick();
            if (event.isKeyPress() || event.isKeyRelease()) {
                MidiNote.release(pressedBy, firstKey + event.getData(0), endTicks, event.getTick());
                pressedBy[firstKey + event.getData(0)] = event.isKeyPress() ? i : -1;
            } else if (MidiNote.silencesItsChannel(event)) {
                for (let key = 0; key < GeneralMidi.KEYS; key++) {
                    MidiNote.release(pressedBy, firstKey + key, endTicks, event.getTick());
                }
            }
        }
        const notes = new ArrayList<MidiNote>();
        for (let i = 0; i < track.getEventCount(); i++) {
            const event = track.getEvent(i);
            if (event.isKeyPress()) {
                notes.add(
                    new MidiNote(
                        event.getChannel(),
                        event.getData(0),
                        event.getData(1),
                        event.getTick(),
                        endTicks[i]!,
                        i,
                    ),
                );
            }
        }
        return notes;
    }

    /// BORROW: `pressedByRef`: valid during the call
    private static release(pressedByRef: number[], at: number, endTicks: number[], tick: number): void {
        if (pressedByRef[at]! >= 0) {
            endTicks[pressedByRef[at]!] = tick;
            pressedByRef[at] = -1;
        }
    }

    private static silencesItsChannel(event: MidiEvent): boolean {
        return (
            event.getController() === MidiEventController.ALL_NOTES_OFF ||
            event.getController() === MidiEventController.ALL_SOUNDS_OFF
        );
    }

    public getChannel(): number {
        return this.channel;
    }

    public getKey(): number {
        return this.key;
    }

    public getVelocity(): number {
        return this.velocity;
    }

    public getStartTick(): number {
        return this.startTick;
    }

    public getEndTick(): number {
        return this.endTick;
    }

    /**
    The index in its track of the event that presses the key
    */
    public getEventIndex(): number {
        return this.eventIndex;
    }
}
