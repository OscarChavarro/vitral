package vsdk.toolkit.io.sound;

import java.io.IOException;
import java.util.ArrayList;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.io.FilePersistenceElement;
import vsdk.toolkit.media.sound.PcSpeakerSound;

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
}
