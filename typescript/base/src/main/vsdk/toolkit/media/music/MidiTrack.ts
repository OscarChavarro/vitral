import { ArrayList } from "../../../../java/util/ArrayList.js";
import type { MidiEvent } from "./MidiEvent.js";
import { MidiEventMetaType } from "./MidiEventMetaType.js";

/**
Port of `vsdk.toolkit.media.music.MidiTrack`.

A track of a `MidiSequence`: its events, in the order in which they happen
*/
export class MidiTrack {
    private readonly events: ArrayList<MidiEvent>;

    public constructor() {
        this.events = new ArrayList<MidiEvent>();
    }

    public addEvent(event: MidiEvent): void {
        this.events.add(event);
    }

    public getEventCount(): number {
        return this.events.size();
    }

    public getEvent(index: number): MidiEvent {
        return this.events.get(index);
    }

    /**
    The tick of the last event, where the track ends; 0 for an empty one
    */
    public getLastTick(): number {
        return this.events.isEmpty() ? 0 : this.events.get(this.events.size() - 1).getTick();
    }

    /**
    The name that a meta event gives to the track, or an empty one
    */
    public getName(): string {
        for (let i = 0; i < this.events.size(); i++) {
            if (this.events.get(i).getMetaType() === MidiEventMetaType.TRACK_NAME) {
                return this.events.get(i).getText();
            }
        }
        return "";
    }
}
