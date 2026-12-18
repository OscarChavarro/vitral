package vsdk.toolkit.io.sound;

import java.io.IOException;
import java.util.ArrayList;
import java.util.HashMap;
import java.util.List;
import java.util.Map;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.io.FilePersistenceElement;
import vsdk.toolkit.io.MonitoredPersistenceElement;
import vsdk.toolkit.io.PersistenceOperation;
import vsdk.toolkit.media.sound.PcSpeakerSound;

import static org.assertj.core.api.Assertions.assertThat;
import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectNe;

/**
The tests of DmxPcSpeakerPersistence, with their helpers.
*/
class DmxPcSpeakerPersistenceTest
{
    /**
    A PC speaker lump of a format and a declared number of tones, with tones tones (the tone i is i + 1)
    */
    static ArrayList<Integer> lumpOf(int format, int declared, int tones)
    {
        ArrayList<Integer> bytes = new ArrayList<Integer>();
        bytes.add(format & 0xFF);
        bytes.add(0);
        bytes.add(declared & 0xFF);
        bytes.add((declared >> 8) & 0xFF);
        for ( int i = 0; i < tones; i++ ) {
            bytes.add((i + 1) & 0xFF);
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

    static PcSpeakerSound read(ArrayList<Integer> bytes) throws IOException
    {
        FilePersistenceElement in = FilePersistenceElement.ofBytes(toArray(bytes));
        return DmxPcSpeakerPersistence.importSound(in, bytes.size());
    }

    /**
    The position after reading the lump, followed by bytes of another lump
    */
    static long positionAfter(ArrayList<Integer> bytes) throws IOException
    {
        ArrayList<Integer> file = new ArrayList<Integer>(bytes);
        for ( int i = 0; i < 8; i++ ) {
            file.add(0xEE);
        }
        FilePersistenceElement in = FilePersistenceElement.ofBytes(toArray(file));
        DmxPcSpeakerPersistence.importSound(in, bytes.size());
        return in.position();
    }

    /**
    The labels started while reading the lump, indented by their depth, with their types and offsets
    */
    static List<String> labelsOf(ArrayList<Integer> bytes) throws IOException
    {
        List<String> labels = new ArrayList<String>();
        Map<Integer, Integer> depths = new HashMap<Integer, Integer>();
        MonitoredPersistenceElement in = new MonitoredPersistenceElement(
            FilePersistenceElement.ofBytes(toArray(bytes)), e -> {
                if ( e.operation() == PersistenceOperation.LABEL_START ) {
                    final int depth = e.parentLabelId() < 0 ? 0 : depths.get(e.parentLabelId()) + 1;
                    depths.put(e.labelId(), depth);
                    labels.add("  ".repeat(depth) + e.labelName() + ":" + e.labelType() + "@" + e.offset());
                }
            });
        DmxPcSpeakerPersistence.importSound(in, bytes.size());
        return labels;
    }

    @Test
    void readsTheDeclaredTones() throws IOException
    {
        // Arrange: 3 tones declared, 5 in the lump
        final ArrayList<Integer> bytes = lumpOf(0, 3, 5);

        // Action
        PcSpeakerSound sound = read(bytes);

        // Assert
        expectNe(null, sound);
        expectEq(3, sound.getLength());
        expectEq(1, sound.getTone(0));
        expectEq(3, sound.getTone(2));
    }

    @Test
    void doesNotReadWhatDmxDoesNotPlay() throws IOException
    {
        // Arrange: a digitized sound, and more tones declared than the lump has
        final ArrayList<Integer> digitized = lumpOf(3, 3, 5);
        final ArrayList<Integer> cut = lumpOf(0, 6, 5);

        // Action
        PcSpeakerSound fromDigitized = read(digitized);
        PcSpeakerSound fromCut = read(cut);

        // Assert
        expectEq(null, fromDigitized);
        expectEq(null, fromCut);
    }

    @Test
    void doesNotReadALumpShorterThanTheHeader() throws IOException
    {
        // Arrange: the format, without the number of tones
        final ArrayList<Integer> bytes = new ArrayList<Integer>(lumpOf(0, 0, 0).subList(0, 2));

        // Action
        PcSpeakerSound sound = read(bytes);

        // Assert
        expectEq(null, sound);
    }

    @Test
    void readsEveryByteOfTheLumpAndNoneAfterIt() throws IOException
    {
        // Arrange: a sound with extra bytes, one cut, one of another format, and a lump shorter than the header
        final ArrayList<Integer> extra = lumpOf(0, 3, 5);
        final ArrayList<Integer> cut = lumpOf(0, 6, 5);
        final ArrayList<Integer> digitized = lumpOf(3, 3, 5);
        final ArrayList<Integer> tiny = new ArrayList<Integer>(extra.subList(0, 3));

        // Action
        final long afterExtra = positionAfter(extra);
        final long afterCut = positionAfter(cut);
        final long afterDigitized = positionAfter(digitized);
        final long afterTiny = positionAfter(tiny);

        // Assert
        expectEq((long)extra.size(), afterExtra);
        expectEq((long)cut.size(), afterCut);
        expectEq((long)digitized.size(), afterDigitized);
        expectEq((long)tiny.size(), afterTiny);
    }

    @Test
    void labelsEachFieldOfTheSound() throws IOException
    {
        // Arrange
        final ArrayList<Integer> bytes = lumpOf(0, 3, 5);

        // Action
        List<String> labels = labelsOf(bytes);

        // Assert: the header is read field by field, then the tones in one run
        assertThat(labels).containsExactly(
            "sound:vsdk.toolkit.media.sound.PcSpeakerSound@0",
            "  tones:byte[]@4");
    }
}
