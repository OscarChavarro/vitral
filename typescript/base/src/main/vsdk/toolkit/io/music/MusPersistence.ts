import { ArrayList } from "../../../../java/util/ArrayList.js";
import { MidiSequence } from "../../media/music/MidiSequence.js";
import { DoomLumpBytes } from "../image/doom/DoomLumpBytes.js";
import type { PersistenceElement } from "../PersistenceElement.js";
import { _MusPersistenceConversion } from "./_MusPersistenceConversion.js";

/**
Reads the music of the DMX sound library of the Doom engine (MUS: a header
with the start of the score, and events of 16 channels, the last one for the
percussion) as a MIDI sequence of one track, as the mus2mid of Chocolate Doom
converts it: 70 ticks per quarter note, the MUS channels on the first free
MIDI channels (but the percussion on channel 9), an "all notes off" at the
first use of a channel, and the controller values over 127 made 127.

As that converter, a reader keeps the last velocity of each MIDI channel and
the delay not written yet from one score to the next: the velocities of a
score that does not give them are the ones of the scores read before.

The C++ nested class `Conversion` is `_MusPersistenceConversion`, which reads
and writes the delay not written yet with `getQueuedTime` and `setQueuedTime`.
*/
export class MusPersistence {
    private static readonly HEADER_SIZE = 14;
    // The events of MUS
    private static readonly RELEASE_KEY = 0x00;
    private static readonly PRESS_KEY = 0x10;
    private static readonly PITCH_WHEEL = 0x20;
    private static readonly SYSTEM_EVENT = 0x30;
    private static readonly CHANGE_CONTROLLER = 0x40;
    private static readonly SCORE_END = 0x60;
    // The MIDI controllers of the MUS controllers
    private static readonly CONTROLLERS: readonly number[] = [
        0x00, 0x20, 0x01, 0x07, 0x0a, 0x0b, 0x5b, 0x5d, 0x40, 0x43, 0x78, 0x7b, 0x7e, 0x7f, 0x79,
    ];

    public static readonly CHANNELS = 16;
    public static readonly DIVISION = 70;
    public static readonly MUS_PERCUSSION = 15;
    public static readonly MIDI_PERCUSSION = 9;

    private readonly velocities: Uint8Array;
    private queuedTime: number;

    public constructor() {
        this.queuedTime = 0;
        this.velocities = new Uint8Array(MusPersistence.CHANNELS);
        for (let i = 0; i < MusPersistence.CHANNELS; i++) {
            this.velocities[i] = 127;
        }
    }

    /**
    The delay not written yet, an unsigned number of 32 bits
    */
    public getQueuedTime(): number {
        return this.queuedTime;
    }

    public setQueuedTime(inQueuedTime: number): void {
        this.queuedTime = inQueuedTime >>> 0;
    }

    /**
    Reads the events of the score; false when they are not valid
    */
    private convert(conversion: _MusPersistenceConversion): boolean {
        let scoreEnd = false;
        while (!scoreEnd) {
            // A block of events, up to the one with its high bit set
            for (;;) {
                const descriptorHolder = [0];
                if (!conversion.getByte(descriptorHolder)) {
                    return false;
                }
                const descriptor = descriptorHolder[0]!;
                const channel = conversion.getMidiChannel(descriptor & 0x0f);
                const first = [0];
                const second = [0];
                switch (descriptor & 0x70) {
                    case MusPersistence.RELEASE_KEY:
                        if (!conversion.getByte(first)) {
                            return false;
                        }
                        conversion.writeReleaseKey(channel, first[0]!);
                        break;
                    case MusPersistence.PRESS_KEY:
                        if (!conversion.getByte(first)) {
                            return false;
                        }
                        if ((first[0]! & 0x80) !== 0) {
                            if (!conversion.getByte(second)) {
                                return false;
                            }
                            this.velocities[channel] = second[0]! & 0x7f;
                        }
                        conversion.writePressKey(channel, first[0]!, this.velocities[channel]!);
                        break;
                    case MusPersistence.PITCH_WHEEL:
                        // A pitch wheel at the end of the score is not written
                        if (conversion.getByte(first)) {
                            conversion.writePitchWheel(channel, first[0]! * 64);
                        }
                        break;
                    case MusPersistence.SYSTEM_EVENT:
                        if (!conversion.getByte(first) || first[0]! < 10 || first[0]! > 14) {
                            return false;
                        }
                        conversion.writeChangeController(channel, MusPersistence.CONTROLLERS[first[0]!]!, 0);
                        break;
                    case MusPersistence.CHANGE_CONTROLLER:
                        if (!conversion.getByte(first) || !conversion.getByte(second)) {
                            return false;
                        }
                        if (first[0] === 0) {
                            conversion.writeChangePatch(channel, second[0]!);
                        } else if (first[0]! > 9) {
                            return false;
                        } else {
                            conversion.writeChangeController(
                                channel,
                                MusPersistence.CONTROLLERS[first[0]!]!,
                                second[0]!,
                            );
                        }
                        break;
                    case MusPersistence.SCORE_END:
                        scoreEnd = true;
                        break;
                    default:
                        return false;
                }
                if ((descriptor & 0x80) !== 0) {
                    break;
                }
                if (scoreEnd) {
                    break;
                }
            }
            // The delay after the block
            if (!scoreEnd) {
                let delay = 0;
                const value = [0x80];
                while ((value[0]! & 0x80) !== 0) {
                    if (!conversion.getByte(value)) {
                        return false;
                    }
                    delay = (Math.imul(delay, 128) + (value[0]! & 0x7f)) >>> 0;
                }
                this.queuedTime = (this.queuedTime + delay) >>> 0;
            }
        }
        conversion.writeEndTrack();
        return true;
    }

    /**
    The music of a lump, or null when it is not valid MUS data. Throws IOException
    when the lump can not be read.
    */
    public importMus(input: PersistenceElement, length: number): MidiSequence | null {
        const lump = new DoomLumpBytes(
            input,
            length,
            "MusPersistence",
            "vsdk.toolkit.media.music.MidiSequence",
            "sequence",
        );
        if (lump.size() < MusPersistence.HEADER_SIZE) {
            return null;
        }
        const scoreStart = lump.readUnsignedByte(6) | (lump.readUnsignedByte(7) << 8);
        if (scoreStart >= lump.size()) {
            return null;
        }
        const conversion = new _MusPersistenceConversion(this, lump, scoreStart);
        if (!this.convert(conversion)) {
            return null;
        }
        const tracks = new ArrayList<ArrayList<number>>();
        tracks.add(conversion.getTrack());
        return new MidiSequence(MidiSequence.ONE_TRACK, MusPersistence.DIVISION, tracks);
    }
}
