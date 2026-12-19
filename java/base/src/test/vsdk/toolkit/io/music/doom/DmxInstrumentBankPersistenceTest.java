package vsdk.toolkit.io.music.doom;

import java.io.IOException;
import java.util.ArrayList;
import java.util.List;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.io.FilePersistenceElement;
import vsdk.toolkit.io.MonitoredPersistenceElement;
import vsdk.toolkit.io.PersistenceOperation;
import vsdk.toolkit.media.music.GeneralMidi;
import vsdk.toolkit.media.music.synthesis.FmInstrument;
import vsdk.toolkit.media.music.synthesis.FmInstrumentBank;
import vsdk.toolkit.media.music.synthesis.FmVoice;
import vsdk.toolkit.media.music.synthesis.OplRegisters;

import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectFalse;
import static vsdk.toolkit.GTestAssertions.expectNe;
import static vsdk.toolkit.GTestAssertions.expectNear;
import static vsdk.toolkit.GTestAssertions.expectTrue;

/**
The tests of DmxInstrumentBankPersistence, with their helpers.
*/
class DmxInstrumentBankPersistenceTest
{
    static final int COUNT = GeneralMidi.PROGRAMS + DmxInstrumentBankPersistence.PERCUSSIONS;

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

    static FmInstrumentBank read(ArrayList<Integer> bytes)
    {
        FilePersistenceElement in = FilePersistenceElement.ofBytes(toArray(bytes));
        FmInstrumentBank bank = null;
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
        FmInstrumentBank bank = read(bytes);

        // Assert: the program 5, with a fixed note, the program 2, without it, and the percussion of the key 37 (the
        // instrument 130), which has none either
        expectNe(null, bank);
        expectEq(GeneralMidi.PROGRAMS, bank.getProgramCount());
        expectEq(DmxInstrumentBankPersistence.PERCUSSIONS, bank.getPercussionCount());
        final FmInstrument program = bank.getProgram(5);
        final FmVoice voice = program.getFirstVoice();
        expectTrue(program.hasFixedKey());
        expectTrue(program.isDoubleVoice());
        expectEq(5, program.getFixedKey());
        expectNear((5 - 128) / 64.0, program.getDetune(), 1.0e-9);
        expectEq(5, OplRegisters.flagsOf(voice.getModulator()));
        expectEq(6, OplRegisters.attackAndDecayOf(voice.getModulator()));
        expectEq(7, OplRegisters.sustainAndReleaseOf(voice.getModulator()));
        expectEq(0, OplRegisters.waveformOf(voice.getModulator()));
        expectEq(10, OplRegisters.levelsOf(voice.getModulator()));
        expectEq(11, OplRegisters.connectionOf(voice));
        expectEq(0, OplRegisters.levelsOf(voice.getCarrier()));
        expectEq(12, voice.getKeyOffset());
        expectTrue(program.getName().equals("I5"));
        expectFalse(bank.getProgram(2).hasFixedKey());
        expectFalse(bank.getProgram(2).isDoubleVoice());
        expectEq(10, bank.getProgram(2).getFirstVoice().getKeyOffset());
        expectEq(12, bank.getProgram(2).getSecondVoice().getKeyOffset());
        expectTrue(bank.hasPercussion(36));
        expectFalse(bank.hasPercussion(34));
        expectFalse(bank.hasPercussion(82));
        expectTrue(bank.getPercussion(37).getName().equals("I130"));
        expectEq(60, bank.getPercussion(37).getFixedKey());
        expectEq(12 - 130, bank.getPercussion(37).getFirstVoice().getKeyOffset());
    }

    @Test
    void doesNotReadAnotherHeaderNorACutLump()
    {
        // Arrange
        final ArrayList<Integer> other = lumpOf("#OPL_I#!", -1);
        final ArrayList<Integer> cut = lumpOf("#OPL_II#", lumpOf("#OPL_II#", -1).size() - 1);

        // Action
        FmInstrumentBank fromOther = read(other);
        FmInstrumentBank fromCut = read(cut);

        // Assert
        expectEq(null, fromOther);
        expectEq(null, fromCut);
    }

    @Test
    void tellsWhatEachFieldIs() throws IOException
    {
        // Arrange
        final ArrayList<Integer> bytes = lumpOf("#OPL_II#", -1);
        final List<String> texts = new ArrayList<String>();
        final MonitoredPersistenceElement in = new MonitoredPersistenceElement(
            FilePersistenceElement.ofBytes(toArray(bytes)), e -> {
                if ( e.operation() == PersistenceOperation.LABEL_END && e.value() != null ) {
                    texts.add(e.labelName() + "=" + e.value());
                }
            });

        // Action
        DmxInstrumentBankPersistence.importInstrumentBank(in, bytes.size());

        // Assert: the instrument 0 has three fields, two voices of two operators of six registers with the feedback
        // and the offset, and the label of each voice and its own one
        final int count = 3 + 2 * (2 * 6 + 2) + 2 + 1;
        expectEq(COUNT * count, texts.size());
        expectEq("flags=0: one voice", texts.get(0));
        expectEq("fineTuning=0: -200 cents in the second voice", texts.get(1));
        expectEq("fixedNote=0: not used", texts.get(2));
        expectEq("tremoloVibrato=0x00: factor 0.5, not held", texts.get(3));
        expectEq("level=0x05: -3.75 dB", texts.get(8));
        expectEq("feedback=0x06: the modulator moves the carrier, feedback 3", texts.get(9));
        expectEq("level=0x0C: -9 dB, not used", texts.get(15));
        expectEq("noteOffset=0 semitones", texts.get(16));
        expectEq("voice=played", texts.get(17));
        expectEq("voice=not played", texts.get(32));
        expectEq("instrument=I0", texts.get(33));
        expectEq("flags=5: two voices, fixed note", texts.get(5 * count));
        expectEq("instrument=I130, percussion key 37", texts.get(131 * count - 1));
    }
}
