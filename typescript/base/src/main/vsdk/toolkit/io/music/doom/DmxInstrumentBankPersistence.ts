import { ArrayList } from "../../../../../java/util/ArrayList.js";
import { FmInstrument } from "../../../media/music/synthesis/FmInstrument.js";
import { FmInstrumentBank } from "../../../media/music/synthesis/FmInstrumentBank.js";
import type { FmOperator } from "../../../media/music/synthesis/FmOperator.js";
import type { FmVoice } from "../../../media/music/synthesis/FmVoice.js";
import { GeneralMidi } from "../../../media/music/GeneralMidi.js";
import { IOException } from "../../../../../java/io/IOException.js";
import { OplRegisterText } from "../../../media/music/synthesis/OplRegisterText.js";
import { OplRegisters } from "../../../media/music/synthesis/OplRegisters.js";
import type { PersistenceElement } from "../../PersistenceElement.js";

/**
Port of `vsdk.toolkit.io.music.doom.DmxInstrumentBankPersistence`.

Reads the instruments of the OPL music of DMX, the sound library of the Doom engine (the GENMIDI lump), as an
`FmInstrumentBank`: the header "#OPL_II#", the instruments of the 128 programs and of the 47 keys of the percussion, in
records of DmxInstrumentBankPersistence.INSTRUMENT_SIZE bytes with little endian numbers, then their names, in records of DmxInstrumentBankPersistence.NAME_SIZE characters.

What is of DMX stays here, and the bank has it already applied: DMX plays the notes an octave over MIDI, does not use
the level of the carriers, plays the key of DmxInstrumentBankPersistence.PERCUSSION_NOTE in the percussion without a fixed note, and does not add
the offset of the voices to the fixed notes.

Each field is read on its own, inside the labels of its instrument, its voice and its operator, whose texts tell what
the registers say (`OplRegisterText`).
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

    // The flags of the instruments that always play the same note, and of the ones that play their two voices
    private static readonly FIXED_NOTE = 0x0001;
    private static readonly DOUBLE_VOICE = 0x0004;
    private static readonly VOICES = 2;
    private static readonly PERCUSSION_NOTE = 60;
    /// The bits of the scaling of the level in the register that it shares with the level
    private static readonly SCALING_BITS = 0xc0;
    private static readonly HEADER = "#OPL_II#";
    private static readonly INSTRUMENTS = GeneralMidi.PROGRAMS + DmxInstrumentBankPersistence.PERCUSSIONS;
    private static readonly NAMES_POSITION =
        DmxInstrumentBankPersistence.HEADER_SIZE +
        DmxInstrumentBankPersistence.INSTRUMENTS * DmxInstrumentBankPersistence.INSTRUMENT_SIZE;

    private static readonly BANK_TYPE = "vsdk.toolkit.media.music.synthesis.FmInstrumentBank";
    private static readonly INSTRUMENTS_TYPE = "vsdk.toolkit.media.music.synthesis.FmInstrument[]";
    private static readonly INSTRUMENT_TYPE = "vsdk.toolkit.media.music.synthesis.FmInstrument";
    private static readonly VOICES_TYPE = "vsdk.toolkit.media.music.synthesis.FmVoice[]";
    private static readonly VOICE_TYPE = "vsdk.toolkit.media.music.synthesis.FmVoice";
    private static readonly OPERATOR_TYPE = "vsdk.toolkit.media.music.synthesis.FmOperator";
    private static readonly NAMES_TYPE = "java.lang.String[]";
    private static readonly REGISTER_TYPE = "oplRegister";
    private static readonly FIELD_TYPE = "instrumentField";

    private constructor() {}

    /**
    The instruments of a lump, or null when the lump does not start with the header. Throws
    IOException when the lump can not be read or is shorter than the instruments and their names.
    */
    /// OWN (return): new object; the caller owns it
    public static importInstrumentBank(input: PersistenceElement, length: number): FmInstrumentBank | null {
        if (length < DmxInstrumentBankPersistence.HEADER_SIZE) {
            return null;
        }
        const start = input.position();
        /// BORROW: label of the persistence element; valid until its `endLabel`
        const labelRef = input.startLabel(DmxInstrumentBankPersistence.BANK_TYPE, "instrumentBank");
        try {
            const header = input.readFixedSizeAsciiString(DmxInstrumentBankPersistence.HEADER_SIZE);
            if (header !== DmxInstrumentBankPersistence.HEADER) {
                return null;
            }
            if (
                length <
                DmxInstrumentBankPersistence.NAMES_POSITION +
                    DmxInstrumentBankPersistence.INSTRUMENTS * DmxInstrumentBankPersistence.NAME_SIZE
            ) {
                throw new IOException("DmxInstrumentBankPersistence: shorter than the instruments and their names");
            }
            // The names come last in the lump, and first here: the labels of the instruments have them
            input.seek(start + DmxInstrumentBankPersistence.NAMES_POSITION);
            const names = DmxInstrumentBankPersistence.importNames(input);
            input.seek(start + DmxInstrumentBankPersistence.HEADER_SIZE);
            return DmxInstrumentBankPersistence.importInstruments(input, names);
        } finally {
            input.endLabel(labelRef);
        }
    }

    private static importNames(input: PersistenceElement): ArrayList<string> {
        const names = new ArrayList<string>();
        /// BORROW: label of the persistence element; valid until its `endLabel`
        const namesLabelRef = input.startLabel(DmxInstrumentBankPersistence.NAMES_TYPE, "names");
        try {
            for (let i = 0; i < DmxInstrumentBankPersistence.INSTRUMENTS; i++) {
                const instrumentName = input.readFixedSizeAsciiString(DmxInstrumentBankPersistence.NAME_SIZE);
                names.add(instrumentName);
            }
        } finally {
            input.endLabel(namesLabelRef);
        }
        return names;
    }

    /// OWN (return): new object; the caller owns it
    private static importInstruments(input: PersistenceElement, names: ArrayList<string>): FmInstrumentBank {
        const programs = new ArrayList<FmInstrument>();
        const percussions = new ArrayList<FmInstrument>();
        /// BORROW: label of the persistence element; valid until its `endLabel`
        const instrumentsLabelRef = input.startLabel(DmxInstrumentBankPersistence.INSTRUMENTS_TYPE, "instruments");
        try {
            for (let i = 0; i < DmxInstrumentBankPersistence.INSTRUMENTS; i++) {
                const percussion = i >= GeneralMidi.PROGRAMS;
                const percussionKey = percussion ? GeneralMidi.FIRST_PERCUSSION_KEY + i - GeneralMidi.PROGRAMS : -1;
                const instrument = DmxInstrumentBankPersistence.importInstrument(input, names.get(i), percussionKey);
                (percussion ? percussions : programs).add(instrument);
            }
        } finally {
            input.endLabel(instrumentsLabelRef);
        }
        return new FmInstrumentBank(programs, percussions, GeneralMidi.FIRST_PERCUSSION_KEY);
    }

    /**
    The flags, the fine tuning, the fixed note and the two voices
    @param percussionKey the key that plays it in the channel of the percussion, or -1 for a program
    */
    private static importInstrument(input: PersistenceElement, name: string, percussionKey: number): FmInstrument {
        /// BORROW: label of the persistence element; valid until its `endLabel`
        const instrumentLabelRef = input.startLabel(DmxInstrumentBankPersistence.INSTRUMENT_TYPE, "instrument");
        try {
            instrumentLabelRef.setText(name + (percussionKey >= 0 ? ", percussion key " + percussionKey : ""));
            /// BORROW: result of `PersistenceElement.startLabel`; valid in this function
            const flagsLabelRef = input.startLabel(DmxInstrumentBankPersistence.FIELD_TYPE, "flags");
            const flags = input.readUInt16LE();
            flagsLabelRef.setText(DmxInstrumentBankPersistence.describeFlags(flags));
            input.endLabel(flagsLabelRef);
            const noteFixed = (flags & DmxInstrumentBankPersistence.FIXED_NOTE) !== 0;
            const doubleVoice = (flags & DmxInstrumentBankPersistence.DOUBLE_VOICE) !== 0;

            /// BORROW: result of `PersistenceElement.startLabel`; valid in this function
            const fineTuningLabelRef = input.startLabel(DmxInstrumentBankPersistence.FIELD_TYPE, "fineTuning");
            const fineTuning = input.readUInt8();
            const detune =
                (fineTuning - DmxInstrumentBankPersistence.CENTERED_TUNING) / DmxInstrumentBankPersistence.TUNING_STEPS;
            fineTuningLabelRef.setText(fineTuning + ": " + Math.round(100.0 * detune) + " cents in the second voice");
            input.endLabel(fineTuningLabelRef);

            /// BORROW: result of `PersistenceElement.startLabel`; valid in this function
            const fixedNoteLabelRef = input.startLabel(DmxInstrumentBankPersistence.FIELD_TYPE, "fixedNote");
            const fixedNote = input.readUInt8();
            fixedNoteLabelRef.setText(
                fixedNote + (noteFixed ? ": " + GeneralMidi.getNoteName(fixedNote) : ": not used"),
            );
            input.endLabel(fixedNoteLabelRef);

            const voices = new ArrayList<FmVoice>();
            /// BORROW: result of `PersistenceElement.startLabel`; valid in this function
            const voicesLabelRef = input.startLabel(DmxInstrumentBankPersistence.VOICES_TYPE, "voices");
            try {
                for (let i = 0; i < DmxInstrumentBankPersistence.VOICES; i++) {
                    const voice = DmxInstrumentBankPersistence.importVoice(input, noteFixed, i === 0 || doubleVoice);
                    voices.add(voice);
                }
            } finally {
                input.endLabel(voicesLabelRef);
            }
            return new FmInstrument(
                name,
                noteFixed
                    ? fixedNote
                    : percussionKey >= 0
                      ? DmxInstrumentBankPersistence.PERCUSSION_NOTE
                      : FmInstrument.NO_FIXED_KEY,
                voices.get(0),
                voices.get(1),
                doubleVoice,
                detune,
            );
        } finally {
            input.endLabel(instrumentLabelRef);
        }
    }

    private static describeFlags(flags: number): string {
        return (
            flags +
            ": " +
            ((flags & DmxInstrumentBankPersistence.DOUBLE_VOICE) !== 0 ? "two voices" : "one voice") +
            ((flags & DmxInstrumentBankPersistence.FIXED_NOTE) !== 0 ? ", fixed note" : "")
        );
    }

    /**
    The modulator, the register of the feedback, the carrier, a byte not used and the offset of the notes
    */
    private static importVoice(input: PersistenceElement, fixedNote: boolean, played: boolean): FmVoice {
        /// BORROW: label of the persistence element; valid until its `endLabel`
        const voiceLabelRef = input.startLabel(DmxInstrumentBankPersistence.VOICE_TYPE, "voice");
        try {
            voiceLabelRef.setText(played ? "played" : "not played");
            const modulator = DmxInstrumentBankPersistence.importOperator(input, "modulator", true);

            /// BORROW: result of `PersistenceElement.startLabel`; valid in this function
            const feedbackLabelRef = input.startLabel(DmxInstrumentBankPersistence.REGISTER_TYPE, "feedback");
            const feedback = input.readUInt8();
            feedbackLabelRef.setText(OplRegisterText.withByte(feedback, OplRegisterText.describeConnection(feedback)));
            input.endLabel(feedbackLabelRef);

            const carrier = DmxInstrumentBankPersistence.importOperator(input, "carrier", false);
            // A byte not used
            input.readUInt8();

            /// BORROW: result of `PersistenceElement.startLabel`; valid in this function
            const noteOffsetLabelRef = input.startLabel(DmxInstrumentBankPersistence.FIELD_TYPE, "noteOffset");
            const noteOffset = input.readInt16LE();
            noteOffsetLabelRef.setText(noteOffset + (fixedNote ? ": not used, the note is fixed" : " semitones"));
            input.endLabel(noteOffsetLabelRef);
            return OplRegisters.voiceOf(
                modulator,
                carrier,
                feedback,
                (fixedNote ? 0 : noteOffset) + DmxInstrumentBankPersistence.OCTAVE_OF_DMX,
            );
        } finally {
            input.endLabel(voiceLabelRef);
        }
    }

    /**
    An operator from its bytes: the register 0x20, the 0x60, the 0x80, the 0xE0, and the two parts of the 0x40, the
    scaling and the level
    @param hasLevel false for the carriers, whose level DMX does not use
    */
    private static importOperator(input: PersistenceElement, name: string, hasLevel: boolean): FmOperator {
        /// BORROW: label of the persistence element; valid until its `endLabel`
        const operatorLabelRef = input.startLabel(DmxInstrumentBankPersistence.OPERATOR_TYPE, name);
        try {
            /// BORROW: result of `PersistenceElement.startLabel`; valid in this function
            const flagsLabelRef = input.startLabel(DmxInstrumentBankPersistence.REGISTER_TYPE, "tremoloVibrato");
            const tremoloVibrato = input.readUInt8();
            flagsLabelRef.setText(
                OplRegisterText.withByte(tremoloVibrato, OplRegisterText.describeFlags(tremoloVibrato)),
            );
            input.endLabel(flagsLabelRef);

            /// BORROW: result of `PersistenceElement.startLabel`; valid in this function
            const attackLabelRef = input.startLabel(DmxInstrumentBankPersistence.REGISTER_TYPE, "attackDecay");
            const attackDecay = input.readUInt8();
            attackLabelRef.setText(
                OplRegisterText.withByte(attackDecay, OplRegisterText.describeAttackAndDecay(attackDecay)),
            );
            input.endLabel(attackLabelRef);

            /// BORROW: result of `PersistenceElement.startLabel`; valid in this function
            const sustainLabelRef = input.startLabel(DmxInstrumentBankPersistence.REGISTER_TYPE, "sustainRelease");
            const sustainRelease = input.readUInt8();
            sustainLabelRef.setText(
                OplRegisterText.withByte(sustainRelease, OplRegisterText.describeSustainAndRelease(sustainRelease)),
            );
            input.endLabel(sustainLabelRef);

            /// BORROW: result of `PersistenceElement.startLabel`; valid in this function
            const waveformLabelRef = input.startLabel(DmxInstrumentBankPersistence.REGISTER_TYPE, "waveform");
            const waveform = input.readUInt8();
            waveformLabelRef.setText(OplRegisterText.withByte(waveform, OplRegisterText.describeWaveform(waveform)));
            input.endLabel(waveformLabelRef);

            /// BORROW: result of `PersistenceElement.startLabel`; valid in this function
            const scaleLabelRef = input.startLabel(DmxInstrumentBankPersistence.REGISTER_TYPE, "scale");
            const scale = input.readUInt8();
            scaleLabelRef.setText(OplRegisterText.withByte(scale, OplRegisterText.describeScaling(scale)));
            input.endLabel(scaleLabelRef);

            /// BORROW: result of `PersistenceElement.startLabel`; valid in this function
            const levelLabelRef = input.startLabel(DmxInstrumentBankPersistence.REGISTER_TYPE, "level");
            const level = input.readUInt8();
            levelLabelRef.setText(
                OplRegisterText.withByte(level, OplRegisterText.describeLevel(level) + (hasLevel ? "" : ", not used")),
            );
            input.endLabel(levelLabelRef);
            return OplRegisters.operatorOf(
                tremoloVibrato,
                (scale & DmxInstrumentBankPersistence.SCALING_BITS) |
                    (hasLevel ? level & ~DmxInstrumentBankPersistence.SCALING_BITS : 0),
                attackDecay,
                sustainRelease,
                waveform,
            );
        } finally {
            input.endLabel(operatorLabelRef);
        }
    }
}
