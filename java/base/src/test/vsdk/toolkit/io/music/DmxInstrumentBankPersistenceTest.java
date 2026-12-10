package vsdk.toolkit.io.music;

import java.io.IOException;
import java.util.ArrayList;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.io.FilePersistenceElement;
import vsdk.toolkit.media.music.DmxInstrument;
import vsdk.toolkit.media.music.DmxInstrumentBank;

import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectFalse;
import static vsdk.toolkit.GTestAssertions.expectNe;
import static vsdk.toolkit.GTestAssertions.expectTrue;

/**
The tests of DmxInstrumentBankPersistence, with their helpers.
*/
class DmxInstrumentBankPersistenceTest
{
    static final int COUNT = DmxInstrumentBank.PROGRAMS + DmxInstrumentBank.PERCUSSIONS;

    /**
    A GENMIDI lump with a header: the instrument i has the flags i % 8, its fine tuning and its fixed note are i,
    the bytes of its voices count from i, the offset of the notes of its first voice is -i and its name is "I" and
    i; the lump has size bytes, or all of them when size is negative
    */
    static ArrayList<Integer> lumpOf(String header, int size)
    {
        ArrayList<Integer> bytes = new ArrayList<Integer>();
        for ( int i = 0; i < DmxInstrumentBankPersistence.HEADER_SIZE; i++ ) {
            bytes.add(header.charAt(i) & 0xFF);
        }
        for ( int i = 0; i < COUNT; i++ ) {
            bytes.add(i % 8);
            bytes.add(0);
            bytes.add(i & 0xFF);
            bytes.add(i & 0xFF);
            for ( int voice = 0; voice < 2; voice++ ) {
                for ( int k = 0; k < 14; k++ ) {
                    bytes.add((i + k) & 0xFF);
                }
                final int offset = voice == 0 ? -i : 0;
                bytes.add(offset & 0xFF);
                bytes.add((offset >> 8) & 0xFF);
            }
        }
        for ( int i = 0; i < COUNT; i++ ) {
            final String name = "I" + String.format("%d", i);
            for ( int k = 0; k < DmxInstrumentBankPersistence.NAME_SIZE; k++ ) {
                bytes.add(k < name.length() ? name.charAt(k) & 0xFF : 0);
            }
        }
        while ( size >= 0 && bytes.size() > size ) {
            bytes.remove(bytes.size() - 1);
        }
        return bytes;
    }

    private static byte[] toArray(ArrayList<Integer> bytes)
    {
        byte[] array = new byte[bytes.size()];
        for ( int i = 0; i < array.length; i++ ) {
            array[i] = (byte)(int)bytes.get(i);
        }
        return array;
    }

    static DmxInstrumentBank read(ArrayList<Integer> bytes)
    {
        FilePersistenceElement in = FilePersistenceElement.ofBytes(toArray(bytes));
        DmxInstrumentBank bank = null;
        try {
            bank = DmxInstrumentBankPersistence.importInstrumentBank(in, bytes.size());
        }
        catch ( IOException e ) {
            bank = null;
        }
        return bank;
    }

    @Test
    void readsTheInstrumentsTheirVoicesAndTheirNames()
    {
        // Arrange
        final ArrayList<Integer> bytes = lumpOf("#OPL_II#", -1);

        // Action
        DmxInstrumentBank bank = read(bytes);

        // Assert: the program 5 and the percussion of the note 36 (the instrument 129)
        expectNe(null, bank);
        expectEq(COUNT, bank.getCount());
        final DmxInstrument program = bank.getProgram(5);
        expectEq(5, program.getFlags());
        expectTrue(program.isFixedNote());
        expectTrue(program.isDoubleVoice());
        expectEq(5, program.getFineTuning());
        expectEq(5, program.getFixedNote());
        expectEq(5, program.getFirstVoice().getModulator().getTremolo());
        expectEq(10, program.getFirstVoice().getModulator().getLevel());
        expectEq(11, program.getFirstVoice().getFeedback());
        expectEq(12, program.getFirstVoice().getCarrier().getTremolo());
        expectEq(-5, program.getFirstVoice().getBaseNoteOffset());
        expectEq(0, program.getSecondVoice().getBaseNoteOffset());
        expectTrue(program.getName().equals("I5"));
        expectTrue(bank.hasPercussion(36));
        expectFalse(bank.hasPercussion(34));
        expectFalse(bank.hasPercussion(82));
        expectTrue(bank.getPercussion(36).getName().equals("I129"));
    }

    @Test
    void doesNotReadAnotherHeaderNorACutLump()
    {
        // Arrange
        final ArrayList<Integer> other = lumpOf("#OPL_I#!", -1);
        final ArrayList<Integer> cut = lumpOf("#OPL_II#", lumpOf("#OPL_II#", -1).size() - 1);

        // Action
        DmxInstrumentBank fromOther = read(other);
        DmxInstrumentBank fromCut = read(cut);

        // Assert
        expectEq(null, fromOther);
        expectEq(null, fromCut);
    }
}
