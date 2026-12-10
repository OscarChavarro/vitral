package vsdk.toolkit.io.music;

import java.io.IOException;
import java.util.ArrayList;

import vsdk.toolkit.io.PersistenceElement;
import vsdk.toolkit.io.image.doom.DoomLumpBytes;
import vsdk.toolkit.media.music.DmxInstrument;
import vsdk.toolkit.media.music.DmxInstrumentBank;
import vsdk.toolkit.media.music.DmxOplOperator;
import vsdk.toolkit.media.music.DmxOplVoice;

/**
Reads the instruments of the OPL music of DMX (the GENMIDI lump): the header "#OPL_II#", the 175 instruments
(DmxInstrumentBank), in records of INSTRUMENT_SIZE bytes with little endian numbers, then their names, in records of
NAME_SIZE characters
*/
public final class DmxInstrumentBankPersistence
{
    public static final int HEADER_SIZE = 8;
    public static final int INSTRUMENT_SIZE = 36;
    public static final int NAME_SIZE = 32;

    // The size of an operator and of a voice in the records
    private static final int OPERATOR_SIZE = 6;
    private static final int VOICE_SIZE = 16;

    private DmxInstrumentBankPersistence()
    {
    }

    /**
    The registers of an operator, a byte each: tremolo, attack, sustain, waveform, scale and level
    */
    private static DmxOplOperator readOperator(DoomLumpBytes lump, int position) throws IOException
    {
        return new DmxOplOperator(lump.readUnsignedByte(position), lump.readUnsignedByte(position + 1),
            lump.readUnsignedByte(position + 2), lump.readUnsignedByte(position + 3),
            lump.readUnsignedByte(position + 4), lump.readUnsignedByte(position + 5));
    }

    /**
    The modulator, the feedback, the carrier, a byte not used and the offset of the notes (16 bits, signed)
    */
    private static DmxOplVoice readVoice(DoomLumpBytes lump, int position) throws IOException
    {
        return new DmxOplVoice(readOperator(lump, position), lump.readUnsignedByte(position + OPERATOR_SIZE),
            readOperator(lump, position + OPERATOR_SIZE + 1), lump.readShort(position + VOICE_SIZE - 2));
    }

    /**
    The instruments of a lump, or null when the lump does not start with the header. Throws
    IOException when the lump can not be read or is shorter than the instruments and their names.
    Each instrument has its flags (16 bits), the fine tuning, the fixed note, and its two voices
    */
    public static DmxInstrumentBank importInstrumentBank(PersistenceElement in, int length) throws IOException
    {
        final DoomLumpBytes lump = new DoomLumpBytes(in, length, "DmxInstrumentBankPersistence",
            "vsdk.toolkit.media.music.DmxInstrumentBank", "instruments");
        final int count = DmxInstrumentBank.PROGRAMS + DmxInstrumentBank.PERCUSSIONS;
        if ( lump.size() < HEADER_SIZE || !lump.readText(0, HEADER_SIZE).equals("#OPL_II#") ) {
            return null;
        }
        final int names = HEADER_SIZE + count * INSTRUMENT_SIZE;
        if ( lump.size() < names + count * NAME_SIZE ) {
            lump.fail("shorter than the instruments and their names");
        }
        ArrayList<DmxInstrument> instruments = new ArrayList<DmxInstrument>();
        for ( int i = 0; i < count; i++ ) {
            final int position = HEADER_SIZE + i * INSTRUMENT_SIZE;
            instruments.add(new DmxInstrument(lump.readShort(position) & 0xFFFF, lump.readUnsignedByte(position + 2),
                lump.readUnsignedByte(position + 3), readVoice(lump, position + 4),
                readVoice(lump, position + 4 + VOICE_SIZE), lump.readText(names + i * NAME_SIZE, NAME_SIZE)));
        }
        return new DmxInstrumentBank(instruments);
    }
}
