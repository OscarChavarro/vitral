package vsdk.toolkit.io.music.doom;

import java.io.IOException;
import java.util.ArrayList;

import vsdk.toolkit.io.PersistenceElement;
import vsdk.toolkit.io.image.doom.DoomLumpBytes;
import vsdk.toolkit.media.music.GeneralMidi;
import vsdk.toolkit.media.music.synthesis.FmInstrument;
import vsdk.toolkit.media.music.synthesis.FmInstrumentBank;
import vsdk.toolkit.media.music.synthesis.FmOperator;
import vsdk.toolkit.media.music.synthesis.FmVoice;
import vsdk.toolkit.media.music.synthesis.OplRegisters;

/**
Reads the instruments of the OPL music of DMX, the sound library of the Doom engine (the GENMIDI lump), as an
`FmInstrumentBank`: the header "#OPL_II#", the instruments of the 128 programs and of the 47 keys of the percussion, in
records of INSTRUMENT_SIZE bytes with little endian numbers, then their names, in records of NAME_SIZE characters.

What is of DMX stays here, and the bank has it already applied: DMX plays the notes an octave over MIDI, does not use
the level of the carriers, plays the key of PERCUSSION_NOTE in the percussion without a fixed note, and does not add
the offset of the voices to the fixed notes.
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

    // The size of an operator and of a voice in the records
    private static final int OPERATOR_SIZE = 6;
    private static final int VOICE_SIZE = 16;
    // The flags of the instruments that always play the same note, and of the ones that play their two voices
    private static final int FIXED_NOTE = 0x0001;
    private static final int DOUBLE_VOICE = 0x0004;
    private static final int PERCUSSION_NOTE = 60;
    /// The bits of the scaling of the level in the register that it shares with the level
    private static final int SCALING_BITS = 0xC0;

    private DmxInstrumentBankPersistence()
    {
    }

    /**
    An operator from its bytes: the register 0x20, the 0x60, the 0x80, the 0xE0, and the two parts of the 0x40, the
    scaling and the level
    @param hasLevel false for the carriers, whose level DMX does not use
    */
    private static FmOperator readOperator(DoomLumpBytes lump, int position, boolean hasLevel) throws IOException
    {
        final int scaling = lump.readUnsignedByte(position + 4) & SCALING_BITS;
        final int level = hasLevel ? lump.readUnsignedByte(position + 5) & ~SCALING_BITS : 0;
        return OplRegisters.operatorOf(lump.readUnsignedByte(position), scaling | level,
            lump.readUnsignedByte(position + 1), lump.readUnsignedByte(position + 2),
            lump.readUnsignedByte(position + 3));
    }

    /**
    The modulator, the feedback, the carrier, a byte not used and the offset of the notes (16 bits, signed)
    */
    private static FmVoice readVoice(DoomLumpBytes lump, int position, boolean fixedNote) throws IOException
    {
        final FmOperator modulator = readOperator(lump, position, true);
        final FmOperator carrier = readOperator(lump, position + OPERATOR_SIZE + 1, false);
        final int noteOffset = fixedNote ? 0 : lump.readShort(position + VOICE_SIZE - 2);
        return OplRegisters.voiceOf(modulator, carrier, lump.readUnsignedByte(position + OPERATOR_SIZE),
            noteOffset + OCTAVE_OF_DMX);
    }

    /**
    An instrument: its flags (16 bits), the fine tuning, the fixed note, and its two voices
    */
    private static FmInstrument readInstrument(DoomLumpBytes lump, int position, String name, boolean percussion)
        throws IOException
    {
        final int flags = lump.readShort(position);
        final boolean fixedNote = (flags & FIXED_NOTE) != 0;
        int fixedKey = percussion ? PERCUSSION_NOTE : FmInstrument.NO_FIXED_KEY;
        if ( fixedNote ) {
            fixedKey = lump.readUnsignedByte(position + 3);
        }
        return new FmInstrument(name, fixedKey, readVoice(lump, position + 4, fixedNote),
            readVoice(lump, position + 4 + VOICE_SIZE, fixedNote), (flags & DOUBLE_VOICE) != 0,
            (lump.readUnsignedByte(position + 2) - CENTERED_TUNING) / TUNING_STEPS);
    }

    /**
    The instruments of a lump, or null when the lump does not start with the header. Throws
    IOException when the lump can not be read or is shorter than the instruments and their names.
    */
    public static FmInstrumentBank importInstrumentBank(PersistenceElement in, int length) throws IOException
    {
        final DoomLumpBytes lump = new DoomLumpBytes(in, length, "DmxInstrumentBankPersistence",
            "vsdk.toolkit.media.music.synthesis.FmInstrumentBank", "instruments");
        final int count = GeneralMidi.PROGRAMS + PERCUSSIONS;
        if ( lump.size() < HEADER_SIZE || !lump.readText(0, HEADER_SIZE).equals("#OPL_II#") ) {
            return null;
        }
        final int names = HEADER_SIZE + count * INSTRUMENT_SIZE;
        if ( lump.size() < names + count * NAME_SIZE ) {
            lump.fail("shorter than the instruments and their names");
        }
        ArrayList<FmInstrument> programs = new ArrayList<FmInstrument>();
        ArrayList<FmInstrument> percussions = new ArrayList<FmInstrument>();
        for ( int i = 0; i < count; i++ ) {
            final String name = lump.readText(names + i * NAME_SIZE, NAME_SIZE);
            final int position = HEADER_SIZE + i * INSTRUMENT_SIZE;
            if ( i < GeneralMidi.PROGRAMS ) {
                programs.add(readInstrument(lump, position, name, false));
            }
            else {
                percussions.add(readInstrument(lump, position, name, true));
            }
        }
        return new FmInstrumentBank(programs, percussions, GeneralMidi.FIRST_PERCUSSION_KEY);
    }
}
