import { ArrayList } from "../../../../../java/util/ArrayList.js";
import { GeneralMidi } from "../../../media/music/GeneralMidi.js";
import { IOException } from "../../../../../java/io/IOException.js";
import { MidiEvent } from "../../../media/music/MidiEvent.js";
import { MidiEventCommand } from "../../../media/music/MidiEventCommand.js";
import { MidiEventMetaType } from "../../../media/music/MidiEventMetaType.js";
import { MidiSequence } from "../../../media/music/MidiSequence.js";
import type { MidiTrack } from "../../../media/music/MidiTrack.js";
import { MusHeader } from "./MusHeader.js";
import { MusScore } from "./MusScore.js";
import type { PersistenceElement } from "../../PersistenceElement.js";
import { PersistenceLabel } from "../../PersistenceLabel.js";
import { _MusPersistenceConversion } from "./_MusPersistenceConversion.js";

/**
Port of `vsdk.toolkit.io.music.doom.MusPersistence`.

Reads the music lumps of the WAD files of the Doom engine (D_*, in the MUS
format of the DMX sound library), and gives them as MIDI: whatever uses the
music knows only the events of `MidiSequence`.

A lump has a header (`MusHeader`) and a score: events of 16 channels, the last
one for the percussion. Each event is a descriptor byte (whether it is the
last one at its time, its kind and its channel), its data, and after the last
one of a time the ticks to the next ones, 140 in a second. Each event is read
inside a label named event whose text is the MIDI event that it becomes.

The events are converted as the mus2mid of Chocolate Doom does: 70 ticks per
quarter note, the MUS channels on the first free MIDI channels (but the
percussion on channel 9), an "all notes off" at the first use of a channel,
and the controller values over 127 made 127. As that converter, a reader keeps
the last velocity of each MIDI channel from one score to the next: the
velocities of a score that does not give them are the ones of the scores read
before.
*/
export class MusPersistence {
    public static readonly HEADER_SIZE = 16;
    public static readonly CHANNELS = 16;
    public static readonly DIVISION = 70;
    public static readonly MUS_PERCUSSION = 15;

    // The parts of the descriptor of an event
    private static readonly LAST_OF_ITS_TIME = 0x80;
    private static readonly KIND_MASK = 0x70;
    private static readonly CHANNEL_MASK = 0x0f;

    // The kinds of events of MUS
    private static readonly RELEASE_KEY = 0x00;
    private static readonly PRESS_KEY = 0x10;
    private static readonly PITCH_WHEEL = 0x20;
    private static readonly SYSTEM_EVENT = 0x30;
    private static readonly CHANGE_CONTROLLER = 0x40;
    private static readonly SCORE_END = 0x60;

    /// The bit of a key that says that its velocity follows, and of a delay that has more bytes
    private static readonly MORE = 0x80;

    // The controllers of MUS: the first one is the program, the next ones have a value, and the last ones do not
    private static readonly PROGRAM_CONTROLLER = 0;
    private static readonly LAST_VALUE_CONTROLLER = 9;
    private static readonly FIRST_SYSTEM_CONTROLLER = 10;
    private static readonly LAST_SYSTEM_CONTROLLER = 14;

    // The MIDI controllers of the MUS ones
    private static readonly CONTROLLERS: readonly number[] = [
        0x00, 0x20, 0x01, 0x07, 0x0a, 0x0b, 0x5b, 0x5d, 0x40, 0x43, 0x78, 0x7b, 0x7e, 0x7f, 0x79,
    ];

    /// The wheel of MIDI moves 64 for each step of the one of MUS
    private static readonly WHEEL_STEP = 64;

    private static readonly HEADER_TYPE = "vsdk.toolkit.io.music.doom.MusHeader";

    private static readonly INSTRUMENTS_TYPE = "int[]";

    private static readonly TRACK_TYPE = "vsdk.toolkit.media.music.MidiTrack";

    private static readonly EVENT_TYPE = "vsdk.toolkit.media.music.MidiEvent";

    /// The last velocity of each MIDI channel
    private readonly velocities: number[];

    public constructor() {
        this.velocities = new Array<number>(MusPersistence.CHANNELS).fill(0);
        for (let i = 0; i < MusPersistence.CHANNELS; i++) {
            this.velocities[i] = GeneralMidi.LAST_VALUE;
        }
    }

    /**
    The music of a lump, or null when it is not valid MUS data. Throws IOException
    when the lump can not be read.
    */
    /// OWN (return): new object; the caller owns it
    public importMus(input: PersistenceElement, length: number): MidiSequence | null {
        /// OWN: released at the end of this function
        const score = this.importScore(input, length);
        return score === null ? null : score.getSequence();
    }

    /**
    The music of a lump with its header, or null when it is not valid MUS data:
    the bytes after what was read of it are then skipped. Throws IOException when
    the lump can not be read.
    */
    /// OWN (return): new object; the caller owns it
    public importScore(input: PersistenceElement, length: number): MusScore | null {
        if (length < 0) {
            throw new IOException("MusPersistence: negative length");
        }
        if (length < MusPersistence.HEADER_SIZE) {
            MusPersistence.skipTheRest(input, length);
            return null;
        }
        const header = MusPersistence.importHeader(input, length);
        const read = MusPersistence.HEADER_SIZE + 2 * header.getInstrumentCount();
        if (header.getScoreStart() < read || header.getScoreStart() >= length) {
            MusPersistence.skipTheRest(input, length - read);
            return null;
        }
        MusPersistence.skipTheRest(input, header.getScoreStart() - read);
        const conversion = new _MusPersistenceConversion(length - header.getScoreStart());
        this.importTrack(input, conversion);
        MusPersistence.skipTheRest(input, conversion.getRemaining());
        if (!conversion.isValid()) {
            return null;
        }
        const tracks = new ArrayList<MidiTrack>();
        tracks.add(conversion.getTrack());
        return new MusScore(
            header,
            new MidiSequence(MidiSequence.ONE_TRACK, MusPersistence.DIVISION, tracks),
            conversion.getEventIndexes(),
        );
    }

    private static importHeader(input: PersistenceElement, length: number): MusHeader {
        /// BORROW: label of the persistence element; valid until its `endLabel`
        const labelRef = input.startLabel(MusPersistence.HEADER_TYPE, "header");
        try {
            input.readFixedSizeAsciiString(4); // id
            const scoreLength = input.readUInt16LE();
            const scoreStart = input.readUInt16LE();
            const primaryChannels = input.readUInt16LE();
            const secondaryChannels = input.readUInt16LE();
            const instrumentCount = input.readUInt16LE();
            input.readUInt16LE(); // reserved
            const instruments = MusPersistence.importInstruments(
                input,
                Math.min(instrumentCount, Math.trunc((Math.min(scoreStart, length) - MusPersistence.HEADER_SIZE) / 2)),
            );
            return new MusHeader(scoreLength, scoreStart, primaryChannels, secondaryChannels, instruments);
        } finally {
            input.endLabel(labelRef);
        }
    }

    private static importInstruments(input: PersistenceElement, count: number): ArrayList<number> {
        const instruments = new ArrayList<number>();
        if (count <= 0) {
            return instruments;
        }
        /// BORROW: label of the persistence element; valid until its `endLabel`
        const labelRef = input.startLabel(MusPersistence.INSTRUMENTS_TYPE, "instruments");
        try {
            for (let i = 0; i < count; i++) {
                const instrument = input.readUInt16LE();
                instruments.add(instrument);
            }
        } finally {
            input.endLabel(labelRef);
        }
        return instruments;
    }

    /**
    The events of the score, up to its end or to one that is not valid
    */
    private importTrack(input: PersistenceElement, conversion: _MusPersistenceConversion): void {
        /// BORROW: label of the persistence element; valid until its `endLabel`
        const trackLabelRef = input.startLabel(MusPersistence.TRACK_TYPE, "track");
        try {
            while (conversion.isValid() && !conversion.isEnded()) {
                this.importEvent(input, conversion);
            }
        } finally {
            input.endLabel(trackLabelRef);
        }
    }

    /**
    The label of an event says what the event is and what time goes after it; an element that ignores the labels needs
    no text
    */
    /// BORROW: `labelRef`: valid during the call
    private static describe(labelRef: PersistenceLabel, conversion: _MusPersistenceConversion): void {
        if (labelRef === PersistenceLabel.NONE) {
            return;
        }
        const track = conversion.getTrack();
        let text = track.getEvent(track.getEventCount() - 1).describe();
        if (conversion.getDelay() > 0) {
            text += ", then " + conversion.getDelay() + " ticks";
        }
        labelRef.setText(text);
    }

    /**
    The next event, with the delay after it when it is the last one of its time
    */
    private importEvent(input: PersistenceElement, conversion: _MusPersistenceConversion): void {
        /// BORROW: label of the persistence element; valid until its `endLabel`
        const labelRef = input.startLabel(MusPersistence.EVENT_TYPE, "event");
        try {
            conversion.setDelay(0);
            if (!conversion.take(1)) {
                return;
            }
            const descriptor = input.readUInt8();
            const channel = conversion.getMidiChannel(descriptor & MusPersistence.CHANNEL_MASK);
            const kind = descriptor & MusPersistence.KIND_MASK;
            if (kind === MusPersistence.SCORE_END) {
                conversion.addEvent(
                    MidiEvent.ofMeta(
                        conversion.getTick(),
                        MidiEventMetaType.END_OF_TRACK,
                        new Array<number>(0).fill(0),
                    ),
                );
                conversion.setEnded(true);
            } else if (kind > MusPersistence.CHANGE_CONTROLLER) {
                conversion.setValid(false);
                return;
            } else if (!conversion.take(kind === MusPersistence.CHANGE_CONTROLLER ? 2 : 1)) {
                return;
            }
            switch (kind) {
                case MusPersistence.RELEASE_KEY: {
                    const key = input.readUInt8();
                    conversion.addMessage(MidiEventCommand.NOTE_OFF, channel, key & GeneralMidi.LAST_VALUE, 0);
                    break;
                }
                case MusPersistence.PRESS_KEY: {
                    const key = input.readUInt8();
                    if ((key & MusPersistence.MORE) !== 0) {
                        if (!conversion.take(1)) {
                            return;
                        }
                        const velocity = input.readUInt8();
                        this.velocities[channel] = velocity & GeneralMidi.LAST_VALUE;
                    }
                    conversion.addMessage(
                        MidiEventCommand.NOTE_ON,
                        channel,
                        key & GeneralMidi.LAST_VALUE,
                        this.velocities[channel]!,
                    );
                    break;
                }
                case MusPersistence.PITCH_WHEEL: {
                    const wheel = input.readUInt8();
                    conversion.addMessage(
                        MidiEventCommand.PITCH_BEND,
                        channel,
                        (wheel * MusPersistence.WHEEL_STEP) & GeneralMidi.LAST_VALUE,
                        (wheel * MusPersistence.WHEEL_STEP) >> 7,
                    );
                    break;
                }
                case MusPersistence.SYSTEM_EVENT: {
                    const controller = input.readUInt8();
                    MusPersistence.addSystemMessage(conversion, channel, controller);
                    break;
                }
                case MusPersistence.CHANGE_CONTROLLER: {
                    const controller = input.readUInt8();
                    const value = input.readUInt8();
                    MusPersistence.addControllerMessage(conversion, channel, controller, value);
                    break;
                }
                default:
                    // The end of the score has no data
                    break;
            }
            if (conversion.isValid() && !conversion.isEnded() && (descriptor & MusPersistence.LAST_OF_ITS_TIME) !== 0) {
                // The ticks up to the next events, 7 bits in each byte from the high ones
                if (!conversion.take(1)) {
                    return;
                }
                const delay = input.readUInt8();
                conversion.setDelay(delay & GeneralMidi.LAST_VALUE);
                let more = (delay & MusPersistence.MORE) !== 0;
                while (more) {
                    if (!conversion.take(1)) {
                        return;
                    }
                    const delayLowBits = input.readUInt8();
                    conversion.setDelay((conversion.getDelay() << 7) | (delayLowBits & GeneralMidi.LAST_VALUE));
                    more = (delayLowBits & MusPersistence.MORE) !== 0;
                }
                conversion.setTick(conversion.getTick() + conversion.getDelay());
            }
            if (conversion.isValid()) {
                MusPersistence.describe(labelRef, conversion);
            }
        } finally {
            input.endLabel(labelRef);
        }
    }

    private static addSystemMessage(conversion: _MusPersistenceConversion, channel: number, controller: number): void {
        if (controller < MusPersistence.FIRST_SYSTEM_CONTROLLER || controller > MusPersistence.LAST_SYSTEM_CONTROLLER) {
            conversion.setValid(false);
            return;
        }
        conversion.addMessage(MidiEventCommand.CONTROL_CHANGE, channel, MusPersistence.CONTROLLERS[controller]!, 0);
    }

    private static addControllerMessage(
        conversion: _MusPersistenceConversion,
        channel: number,
        controller: number,
        value: number,
    ): void {
        if (controller > MusPersistence.LAST_VALUE_CONTROLLER) {
            conversion.setValid(false);
            return;
        }
        if (controller === MusPersistence.PROGRAM_CONTROLLER) {
            conversion.addMessage(MidiEventCommand.PROGRAM_CHANGE, channel, value & GeneralMidi.LAST_VALUE, 0);
        } else {
            // The values of MUS have 8 bits, but the ones of MIDI have 7
            conversion.addMessage(
                MidiEventCommand.CONTROL_CHANGE,
                channel,
                MusPersistence.CONTROLLERS[controller]!,
                Math.min(value, GeneralMidi.LAST_VALUE),
            );
        }
    }

    private static skipTheRest(input: PersistenceElement, count: number): void {
        if (count > 0) {
            input.skip(count);
        }
    }
}
