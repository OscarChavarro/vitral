import { ArrayList } from "../../../../../java/util/ArrayList.js";
import { DoomLumpBytes } from "../../image/doom/DoomLumpBytes.js";
import { FmInstrument } from "../../../media/music/synthesis/FmInstrument.js";
import { FmInstrumentBank } from "../../../media/music/synthesis/FmInstrumentBank.js";
import type { FmOperator } from "../../../media/music/synthesis/FmOperator.js";
import type { FmVoice } from "../../../media/music/synthesis/FmVoice.js";
import { GeneralMidi } from "../../../media/music/GeneralMidi.js";
import { OplRegisters } from "../../../media/music/synthesis/OplRegisters.js";
import type { PersistenceElement } from "../../PersistenceElement.js";

/**
Port of `vsdk.toolkit.io.music.doom.DmxInstrumentBankPersistence`.

Reads the instruments of the OPL music of DMX, the sound library of the Doom engine (the GENMIDI lump), as an
`FmInstrumentBank`: the header "#OPL_II#", the instruments of the 128 programs and of the 47 keys of the percussion, in
records of INSTRUMENT_SIZE bytes with little endian numbers, then their names, in records of NAME_SIZE characters.

What is of DMX stays here, and the bank has it already applied: DMX plays the notes an octave over MIDI, does not use
the level of the carriers, plays the key of PERCUSSION_NOTE in the percussion without a fixed note, and does not add
the offset of the voices to the fixed notes.
*/
export class DmxInstrumentBankPersistence {
    public static readonly HEADER_SIZE = 8;
    public static readonly INSTRUMENT_SIZE = 36;
    public static readonly NAME_SIZE = 32;
    public static readonly PERCUSSIONS = GeneralMidi.LAST_PERCUSSION_KEY - GeneralMidi.FIRST_PERCUSSION_KEY + 1;

    /// The semitones from a note of DMX to the key of MIDI that sounds
    public static readonly OCTAVE_OF_DMX = 12;

    /// The tuning of the second voice that is the same pitch as the first one, and its steps in a semitone
    public static readonly CENTERED_TUNING = 128;
    public static readonly TUNING_STEPS = 64.0;

    // The size of an operator and of a voice in the records
    private static readonly OPERATOR_SIZE = 6;
    private static readonly VOICE_SIZE = 16;

    // The flags of the instruments that always play the same note, and of the ones that play their two voices
    private static readonly FIXED_NOTE = 0x0001;
    private static readonly DOUBLE_VOICE = 0x0004;
    private static readonly PERCUSSION_NOTE = 60;

    /// The bits of the scaling of the level in the register that it shares with the level
    private static readonly SCALING_BITS = 0xc0;

    private constructor() {}

    /**
    An operator from its bytes: the register 0x20, the 0x60, the 0x80, the 0xE0, and the two parts of the 0x40, the
    scaling and the level
    @param hasLevel false for the carriers, whose level DMX does not use
    */
    private static readOperator(lump: DoomLumpBytes, position: number, hasLevel: boolean): FmOperator {
        const scaling = lump.readUnsignedByte(position + 4) & DmxInstrumentBankPersistence.SCALING_BITS;
        const level = hasLevel ? lump.readUnsignedByte(position + 5) & ~DmxInstrumentBankPersistence.SCALING_BITS : 0;
        return OplRegisters.operatorOf(
            lump.readUnsignedByte(position),
            scaling | level,
            lump.readUnsignedByte(position + 1),
            lump.readUnsignedByte(position + 2),
            lump.readUnsignedByte(position + 3),
        );
    }

    /**
    The modulator, the feedback, the carrier, a byte not used and the offset of the notes (16 bits, signed)
    */
    private static readVoice(lump: DoomLumpBytes, position: number, fixedNote: boolean): FmVoice {
        const modulator = DmxInstrumentBankPersistence.readOperator(lump, position, true);
        const carrier = DmxInstrumentBankPersistence.readOperator(
            lump,
            position + DmxInstrumentBankPersistence.OPERATOR_SIZE + 1,
            false,
        );
        const noteOffset = fixedNote ? 0 : lump.readShort(position + DmxInstrumentBankPersistence.VOICE_SIZE - 2);
        return OplRegisters.voiceOf(
            modulator,
            carrier,
            lump.readUnsignedByte(position + DmxInstrumentBankPersistence.OPERATOR_SIZE),
            noteOffset + DmxInstrumentBankPersistence.OCTAVE_OF_DMX,
        );
    }

    /**
    An instrument: its flags (16 bits), the fine tuning, the fixed note, and its two voices
    */
    private static readInstrument(
        lump: DoomLumpBytes,
        position: number,
        name: string,
        percussion: boolean,
    ): FmInstrument {
        const flags = lump.readShort(position);
        const fixedNote = (flags & DmxInstrumentBankPersistence.FIXED_NOTE) !== 0;
        let fixedKey = percussion ? DmxInstrumentBankPersistence.PERCUSSION_NOTE : FmInstrument.NO_FIXED_KEY;
        if (fixedNote) {
            fixedKey = lump.readUnsignedByte(position + 3);
        }
        return new FmInstrument(
            name,
            fixedKey,
            DmxInstrumentBankPersistence.readVoice(lump, position + 4, fixedNote),
            DmxInstrumentBankPersistence.readVoice(
                lump,
                position + 4 + DmxInstrumentBankPersistence.VOICE_SIZE,
                fixedNote,
            ),
            (flags & DmxInstrumentBankPersistence.DOUBLE_VOICE) !== 0,
            (lump.readUnsignedByte(position + 2) - DmxInstrumentBankPersistence.CENTERED_TUNING) /
                DmxInstrumentBankPersistence.TUNING_STEPS,
        );
    }

    /**
    The instruments of a lump, or null when the lump does not start with the header. Throws
    IOException when the lump can not be read or is shorter than the instruments and their names.
    */
    public static importInstrumentBank(input: PersistenceElement, length: number): FmInstrumentBank | null {
        const lump = new DoomLumpBytes(
            input,
            length,
            "DmxInstrumentBankPersistence",
            "vsdk.toolkit.media.music.synthesis.FmInstrumentBank",
            "instruments",
        );
        const count = GeneralMidi.PROGRAMS + DmxInstrumentBankPersistence.PERCUSSIONS;
        if (
            lump.size() < DmxInstrumentBankPersistence.HEADER_SIZE ||
            lump.readText(0, DmxInstrumentBankPersistence.HEADER_SIZE) !== "#OPL_II#"
        ) {
            return null;
        }
        const names = DmxInstrumentBankPersistence.HEADER_SIZE + count * DmxInstrumentBankPersistence.INSTRUMENT_SIZE;
        if (lump.size() < names + count * DmxInstrumentBankPersistence.NAME_SIZE) {
            lump.fail("shorter than the instruments and their names");
        }
        const programs = new ArrayList<FmInstrument>();
        const percussions = new ArrayList<FmInstrument>();
        for (let i = 0; i < count; i++) {
            const name = lump.readText(
                names + i * DmxInstrumentBankPersistence.NAME_SIZE,
                DmxInstrumentBankPersistence.NAME_SIZE,
            );
            const position =
                DmxInstrumentBankPersistence.HEADER_SIZE + i * DmxInstrumentBankPersistence.INSTRUMENT_SIZE;
            if (i < GeneralMidi.PROGRAMS) {
                programs.add(DmxInstrumentBankPersistence.readInstrument(lump, position, name, false));
            } else {
                percussions.add(DmxInstrumentBankPersistence.readInstrument(lump, position, name, true));
            }
        }
        return new FmInstrumentBank(programs, percussions, GeneralMidi.FIRST_PERCUSSION_KEY);
    }
}
