import { ArrayList } from "../../../../java/util/ArrayList.js";
import type { DoomLumpBytes } from "../image/doom/DoomLumpBytes.js";
import type { MusPersistence } from "./MusPersistence.js";

/**
The C++ nested class `MusPersistence::Conversion`.

The reading of one score: its bytes, where it goes, its MIDI channels and the track made

C++ reads and writes the delay not written yet of its reader, a private
attribute; TypeScript does it with the getter and the setter of the reader.
The events of MIDI, which only the conversion writes, are its constants.
*/
export class _MusPersistenceConversion {
    // The events of MIDI
    private static readonly MIDI_RELEASE_KEY = 0x80;
    private static readonly MIDI_PRESS_KEY = 0x90;
    private static readonly MIDI_CHANGE_CONTROLLER = 0xb0;
    private static readonly MIDI_CHANGE_PATCH = 0xc0;
    private static readonly MIDI_PITCH_WHEEL = 0xe0;
    private static readonly ALL_NOTES_OFF = 0x7b;
    // MusPersistence.CHANNELS, MusPersistence.MUS_PERCUSSION and MusPersistence.MIDI_PERCUSSION
    private static readonly CHANNELS = 16;
    private static readonly MUS_PERCUSSION = 15;
    private static readonly MIDI_PERCUSSION = 9;

    private readonly reader: MusPersistence;
    private readonly lump: DoomLumpBytes;
    private position: number;
    private readonly channelMap: Int32Array;
    private readonly track: ArrayList<number>;

    public constructor(inReader: MusPersistence, inLump: DoomLumpBytes, start: number) {
        this.reader = inReader;
        this.lump = inLump;
        this.position = start;
        this.track = new ArrayList<number>();
        this.channelMap = new Int32Array(_MusPersistenceConversion.CHANNELS);
        for (let i = 0; i < _MusPersistenceConversion.CHANNELS; i++) {
            this.channelMap[i] = -1;
        }
    }

    /**
    A byte of the score in value[0]; false at its end
    */
    public getByte(value: number[]): boolean {
        if (this.position >= this.lump.size()) {
            return false;
        }
        value[0] = this.lump.readUnsignedByte(this.position++);
        return true;
    }

    private put(value: number): void {
        this.track.add(value & 0xff);
    }

    /**
    The delay as a number of variable length, from its high 7 bits
    */
    private writeTime(): void {
        let time = this.reader.getQueuedTime() >>> 0;
        let buffer = time & 0x7f;
        while ((time >>>= 7) !== 0) {
            buffer = (buffer << 8) >>> 0;
            buffer = (buffer | ((time & 0x7f) | 0x80)) >>> 0;
        }
        for (;;) {
            this.put(buffer & 0xff);
            if ((buffer & 0x80) === 0) {
                break;
            }
            buffer >>>= 8;
        }
        this.reader.setQueuedTime(0);
    }

    /**
    C++ has two overloads, with one and with two data bytes
    */
    private writeEvent(status: number, first: number, second: number | null = null): void {
        this.writeTime();
        this.put(status);
        this.put(first);
        if (second !== null) {
            this.put(second);
        }
    }

    public writePressKey(channel: number, key: number, velocity: number): void {
        this.writeEvent(_MusPersistenceConversion.MIDI_PRESS_KEY | channel, key & 0x7f, velocity & 0x7f);
    }

    public writeReleaseKey(channel: number, key: number): void {
        this.writeEvent(_MusPersistenceConversion.MIDI_RELEASE_KEY | channel, key & 0x7f, 0);
    }

    public writePitchWheel(channel: number, wheel: number): void {
        this.writeEvent(_MusPersistenceConversion.MIDI_PITCH_WHEEL | channel, wheel & 0x7f, (wheel >> 7) & 0x7f);
    }

    public writeChangePatch(channel: number, patch: number): void {
        this.writeEvent(_MusPersistenceConversion.MIDI_CHANGE_PATCH | channel, patch & 0x7f);
    }

    /**
    The values of MUS have 8 bits, but MIDI ones have 7
    */
    private writeController(channel: number, control: number, value: number): void {
        this.writeEvent(
            _MusPersistenceConversion.MIDI_CHANGE_CONTROLLER | channel,
            control & 0x7f,
            (value & 0x80) !== 0 ? 0x7f : value,
        );
    }

    public writeChangeController(channel: number, control: number, value: number): void {
        this.writeController(channel, control, value);
    }

    public writeEndTrack(): void {
        this.writeTime();
        this.put(0xff);
        this.put(0x2f);
        this.put(0x00);
    }

    /**
    The channel after the highest one given, but the percussion one
    */
    private allocateMidiChannel(): number {
        let highest = -1;
        for (let i = 0; i < _MusPersistenceConversion.CHANNELS; i++) {
            highest = this.channelMap[i]! > highest ? this.channelMap[i]! : highest;
        }
        const channel = highest + 1;
        return channel === _MusPersistenceConversion.MIDI_PERCUSSION ? channel + 1 : channel;
    }

    /**
    The first time that a channel is used, all its notes go off (the "D_DDTBLU disease")
    */
    public getMidiChannel(musChannel: number): number {
        if (musChannel === _MusPersistenceConversion.MUS_PERCUSSION) {
            return _MusPersistenceConversion.MIDI_PERCUSSION;
        }
        if (this.channelMap[musChannel] === -1) {
            this.channelMap[musChannel] = this.allocateMidiChannel();
            this.writeController(this.channelMap[musChannel]!, _MusPersistenceConversion.ALL_NOTES_OFF, 0);
        }
        return this.channelMap[musChannel]!;
    }

    public getTrack(): ArrayList<number> {
        return this.track;
    }
}
