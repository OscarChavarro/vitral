package vsdk.toolkit.io.music.doom;

import java.io.IOException;
import java.util.ArrayList;

import vsdk.toolkit.io.PersistenceElement;
import vsdk.toolkit.io.PersistenceLabel;
import vsdk.toolkit.media.music.GeneralMidi;
import vsdk.toolkit.media.music.synthesis.FmInstrument;
import vsdk.toolkit.media.music.synthesis.FmInstrumentBank;
import vsdk.toolkit.media.music.synthesis.FmOperator;
import vsdk.toolkit.media.music.synthesis.FmVoice;
import vsdk.toolkit.media.music.synthesis.OplRegisterText;
import vsdk.toolkit.media.music.synthesis.OplRegisters;

/**
Reads the instruments of the OPL music of DMX, the sound library of the Doom engine (the GENMIDI lump), as an
`FmInstrumentBank`: the header "#OPL_II#", the instruments of the 128 programs and of the 47 keys of the percussion, in
records of INSTRUMENT_SIZE bytes with little endian numbers, then their names, in records of NAME_SIZE characters.

What is of DMX stays here, and the bank has it already applied: DMX plays the notes an octave over MIDI, does not use
the level of the carriers, plays the key of PERCUSSION_NOTE in the percussion without a fixed note, and does not add
the offset of the voices to the fixed notes.

Each field is read on its own, inside the labels of its instrument, its voice and its operator, whose texts tell what
the registers say (`OplRegisterText`).
*/
public final class DmxInstrumentBankPersistence
{
    public static final int HEADER_SIZE = 8;
    public static final int INSTRUMENT_SIZE = 36;
    public static final int NAME_SIZE = 32;
    public static final int PERCUSSIONS = GeneralMidi.LAST_PERCUSSION_KEY - GeneralMidi.FIRST_PERCUSSION_KEY + 1;
    /// The semitones from a note of DMX to the key of MIDI that sounds
    public static final int OCTAVE_OF_DMX = 12;
    /// The tuning of the second voice that is the same pitch as the first one, and its steps in a semitone
    public static final int CENTERED_TUNING = 128;
    public static final double TUNING_STEPS = 64.0;

    // The flags of the instruments that always play the same note, and of the ones that play their two voices
    private static final int FIXED_NOTE = 0x0001;
    private static final int DOUBLE_VOICE = 0x0004;
    private static final int VOICES = 2;
    private static final int PERCUSSION_NOTE = 60;
    /// The bits of the scaling of the level in the register that it shares with the level
    private static final int SCALING_BITS = 0xC0;
    private static final String HEADER = "#OPL_II#";
    private static final int INSTRUMENTS = GeneralMidi.PROGRAMS + PERCUSSIONS;
    private static final int NAMES_POSITION = HEADER_SIZE + INSTRUMENTS * INSTRUMENT_SIZE;

    private static final String BANK_TYPE = "vsdk.toolkit.media.music.synthesis.FmInstrumentBank";
    private static final String INSTRUMENTS_TYPE = "vsdk.toolkit.media.music.synthesis.FmInstrument[]";
    private static final String INSTRUMENT_TYPE = "vsdk.toolkit.media.music.synthesis.FmInstrument";
    private static final String VOICES_TYPE = "vsdk.toolkit.media.music.synthesis.FmVoice[]";
    private static final String VOICE_TYPE = "vsdk.toolkit.media.music.synthesis.FmVoice";
    private static final String OPERATOR_TYPE = "vsdk.toolkit.media.music.synthesis.FmOperator";
    private static final String NAMES_TYPE = "java.lang.String[]";
    private static final String REGISTER_TYPE = "oplRegister";
    private static final String FIELD_TYPE = "instrumentField";

    private DmxInstrumentBankPersistence()
    {
    }

    /**
    The instruments of a lump, or null when the lump does not start with the header. Throws
    IOException when the lump can not be read or is shorter than the instruments and their names.
    */
    /// OWN (return): new object; the caller holds it.
    public static FmInstrumentBank importInstrumentBank(PersistenceElement in, int length) throws IOException
    {
        if ( length < HEADER_SIZE ) {
            return null;
        }
        final long start = in.position();
        /// BORROW: label owned by the persistence element `in`; valid until its `endLabel`.
        PersistenceLabel labelRef = in.startLabel(BANK_TYPE, "instrumentBank");
        try {
            final String header = in.readFixedSizeAsciiString(HEADER_SIZE);
            if ( !header.equals(HEADER) ) {
                return null;
            }
            if ( length < NAMES_POSITION + INSTRUMENTS * NAME_SIZE ) {
                throw new IOException(
                    "DmxInstrumentBankPersistence: shorter than the instruments and their names");
            }
            // The names come last in the lump, and first here: the labels of the instruments have them
            in.seek(start + NAMES_POSITION);
            final ArrayList<String> names = importNames(in);
            in.seek(start + HEADER_SIZE);
            return importInstruments(in, names);
        }
        finally {
            in.endLabel(labelRef);
        }
    }

    private static ArrayList<String> importNames(PersistenceElement in) throws IOException
    {
        ArrayList<String> names = new ArrayList<String>();
        /// BORROW: label owned by the persistence element `in`; valid until its `endLabel`.
        PersistenceLabel namesLabelRef = in.startLabel(NAMES_TYPE, "names");
        try {
            for ( int i = 0; i < INSTRUMENTS; i++ ) {
                final String instrumentName = in.readFixedSizeAsciiString(NAME_SIZE);
                names.add(instrumentName);
            }
        }
        finally {
            in.endLabel(namesLabelRef);
        }
        return names;
    }

    /// OWN (return): new object; the caller holds it.
    private static FmInstrumentBank importInstruments(PersistenceElement in, ArrayList<String> names)
        throws IOException
    {
        ArrayList<FmInstrument> programs = new ArrayList<FmInstrument>();
        ArrayList<FmInstrument> percussions = new ArrayList<FmInstrument>();
        /// BORROW: label owned by the persistence element `in`; valid until its `endLabel`.
        PersistenceLabel instrumentsLabelRef = in.startLabel(INSTRUMENTS_TYPE, "instruments");
        try {
            for ( int i = 0; i < INSTRUMENTS; i++ ) {
                final boolean percussion = i >= GeneralMidi.PROGRAMS;
                final int percussionKey = percussion ? GeneralMidi.FIRST_PERCUSSION_KEY + i - GeneralMidi.PROGRAMS : -1;
                final FmInstrument instrument = importInstrument(in, names.get(i), percussionKey);
                (percussion ? percussions : programs).add(instrument);
            }
        }
        finally {
            in.endLabel(instrumentsLabelRef);
        }
        return new FmInstrumentBank(programs, percussions, GeneralMidi.FIRST_PERCUSSION_KEY);
    }

    /**
    The flags, the fine tuning, the fixed note and the two voices
    @param percussionKey the key that plays it in the channel of the percussion, or -1 for a program
    */
    private static FmInstrument importInstrument(PersistenceElement in, String name, int percussionKey)
        throws IOException
    {
        /// BORROW: label owned by the persistence element `in`; valid until its `endLabel`.
        PersistenceLabel instrumentLabelRef = in.startLabel(INSTRUMENT_TYPE, "instrument");
        try {
            instrumentLabelRef.setText(name + (percussionKey >= 0 ? ", percussion key " + percussionKey : ""));
            /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
            PersistenceLabel flagsLabelRef = in.startLabel(FIELD_TYPE, "flags");
            final int flags = in.readUInt16LE();
            flagsLabelRef.setText(describeFlags(flags));
            in.endLabel(flagsLabelRef);
            final boolean noteFixed = (flags & FIXED_NOTE) != 0;
            final boolean doubleVoice = (flags & DOUBLE_VOICE) != 0;

            /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
            PersistenceLabel fineTuningLabelRef = in.startLabel(FIELD_TYPE, "fineTuning");
            final int fineTuning = in.readUInt8();
            final double detune = (fineTuning - CENTERED_TUNING) / TUNING_STEPS;
            fineTuningLabelRef.setText(fineTuning + ": " + Math.round(100.0 * detune) + " cents in the second voice");
            in.endLabel(fineTuningLabelRef);

            /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
            PersistenceLabel fixedNoteLabelRef = in.startLabel(FIELD_TYPE, "fixedNote");
            final int fixedNote = in.readUInt8();
            fixedNoteLabelRef.setText(fixedNote + (noteFixed ? ": " + GeneralMidi.getNoteName(fixedNote) : ": not used"));
            in.endLabel(fixedNoteLabelRef);

            ArrayList<FmVoice> voices = new ArrayList<FmVoice>();
            /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
            PersistenceLabel voicesLabelRef = in.startLabel(VOICES_TYPE, "voices");
            try {
                for ( int i = 0; i < VOICES; i++ ) {
                    final FmVoice voice = importVoice(in, noteFixed, i == 0 || doubleVoice);
                    voices.add(voice);
                }
            }
            finally {
                in.endLabel(voicesLabelRef);
            }
            return new FmInstrument(name,
                noteFixed ? fixedNote : percussionKey >= 0 ? PERCUSSION_NOTE : FmInstrument.NO_FIXED_KEY,
                voices.get(0), voices.get(1), doubleVoice, detune);
        }
        finally {
            in.endLabel(instrumentLabelRef);
        }
    }

    private static String describeFlags(int flags)
    {
        return flags + ": " + ((flags & DOUBLE_VOICE) != 0 ? "two voices" : "one voice") +
            ((flags & FIXED_NOTE) != 0 ? ", fixed note" : "");
    }

    /**
    The modulator, the register of the feedback, the carrier, a byte not used and the offset of the notes
    */
    private static FmVoice importVoice(PersistenceElement in, boolean fixedNote, boolean played) throws IOException
    {
        /// BORROW: label owned by the persistence element `in`; valid until its `endLabel`.
        PersistenceLabel voiceLabelRef = in.startLabel(VOICE_TYPE, "voice");
        try {
            voiceLabelRef.setText(played ? "played" : "not played");
            final FmOperator modulator = importOperator(in, "modulator", true);

            /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
            PersistenceLabel feedbackLabelRef = in.startLabel(REGISTER_TYPE, "feedback");
            final int feedback = in.readUInt8();
            feedbackLabelRef.setText(OplRegisterText.withByte(feedback, OplRegisterText.describeConnection(feedback)));
            in.endLabel(feedbackLabelRef);

            final FmOperator carrier = importOperator(in, "carrier", false);
            final int unused = in.readUInt8();

            /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
            PersistenceLabel noteOffsetLabelRef = in.startLabel(FIELD_TYPE, "noteOffset");
            final int noteOffset = in.readInt16LE();
            noteOffsetLabelRef.setText(noteOffset + (fixedNote ? ": not used, the note is fixed" : " semitones"));
            in.endLabel(noteOffsetLabelRef);
            return OplRegisters.voiceOf(modulator, carrier, feedback, (fixedNote ? 0 : noteOffset) + OCTAVE_OF_DMX);
        }
        finally {
            in.endLabel(voiceLabelRef);
        }
    }

    /**
    An operator from its bytes: the register 0x20, the 0x60, the 0x80, the 0xE0, and the two parts of the 0x40, the
    scaling and the level
    @param hasLevel false for the carriers, whose level DMX does not use
    */
    private static FmOperator importOperator(PersistenceElement in, String name, boolean hasLevel) throws IOException
    {
        /// BORROW: label owned by the persistence element `in`; valid until its `endLabel`.
        PersistenceLabel operatorLabelRef = in.startLabel(OPERATOR_TYPE, name);
        try {
            /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
            PersistenceLabel flagsLabelRef = in.startLabel(REGISTER_TYPE, "tremoloVibrato");
            final int tremoloVibrato = in.readUInt8();
            flagsLabelRef.setText(
                OplRegisterText.withByte(tremoloVibrato, OplRegisterText.describeFlags(tremoloVibrato)));
            in.endLabel(flagsLabelRef);

            /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
            PersistenceLabel attackLabelRef = in.startLabel(REGISTER_TYPE, "attackDecay");
            final int attackDecay = in.readUInt8();
            attackLabelRef.setText(
                OplRegisterText.withByte(attackDecay, OplRegisterText.describeAttackAndDecay(attackDecay)));
            in.endLabel(attackLabelRef);

            /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
            PersistenceLabel sustainLabelRef = in.startLabel(REGISTER_TYPE, "sustainRelease");
            final int sustainRelease = in.readUInt8();
            sustainLabelRef.setText(
                OplRegisterText.withByte(sustainRelease, OplRegisterText.describeSustainAndRelease(sustainRelease)));
            in.endLabel(sustainLabelRef);

            /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
            PersistenceLabel waveformLabelRef = in.startLabel(REGISTER_TYPE, "waveform");
            final int waveform = in.readUInt8();
            waveformLabelRef.setText(OplRegisterText.withByte(waveform, OplRegisterText.describeWaveform(waveform)));
            in.endLabel(waveformLabelRef);

            /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
            PersistenceLabel scaleLabelRef = in.startLabel(REGISTER_TYPE, "scale");
            final int scale = in.readUInt8();
            scaleLabelRef.setText(OplRegisterText.withByte(scale, OplRegisterText.describeScaling(scale)));
            in.endLabel(scaleLabelRef);

            /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
            PersistenceLabel levelLabelRef = in.startLabel(REGISTER_TYPE, "level");
            final int level = in.readUInt8();
            levelLabelRef.setText(OplRegisterText.withByte(level, OplRegisterText.describeLevel(level) +
                (hasLevel ? "" : ", not used")));
            in.endLabel(levelLabelRef);
            return OplRegisters.operatorOf(tremoloVibrato,
                (scale & SCALING_BITS) | (hasLevel ? level & ~SCALING_BITS : 0), attackDecay, sustainRelease,
                waveform);
        }
        finally {
            in.endLabel(operatorLabelRef);
        }
    }
}
