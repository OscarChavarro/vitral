package vsdk.toolkit.io.music;

import java.io.ByteArrayOutputStream;
import java.io.IOException;
import java.util.ArrayList;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.io.FilePersistenceElement;
import vsdk.toolkit.media.music.MidiSequence;

import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectNe;
import static vsdk.toolkit.GTestAssertions.expectThrow;

/**
The tests of MidiPersistence, with their helpers.
*/
class MidiPersistenceTest
{
    static ArrayList<Integer> bytesOf(int[] data, int length)
    {
        ArrayList<Integer> bytes = new ArrayList<Integer>();
        for ( int i = 0; i < length; i++ ) {
            bytes.add(data[i] & 0xFF);
        }
        return bytes;
    }

    static ArrayList<Integer> bytesOf(byte[] data, int length)
    {
        ArrayList<Integer> bytes = new ArrayList<Integer>();
        for ( int i = 0; i < length; i++ ) {
            bytes.add(data[i] & 0xFF);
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

    static MidiSequence read(ArrayList<Integer> bytes) throws IOException
    {
        FilePersistenceElement in = FilePersistenceElement.ofBytes(toArray(bytes));
        return MidiPersistence.importMidi(in, bytes.size());
    }

    @Test
    void writesAndReadsTheTracks() throws IOException
    {
        // Arrange
        ArrayList<ArrayList<Integer>> tracks = new ArrayList<ArrayList<Integer>>();
        final int[] first = { 0x00, 0x90, 0x3C, 0x64, 0x00, 0xFF, 0x2F, 0x00 };
        final int[] second = { 0x00, 0xFF, 0x2F, 0x00 };
        tracks.add(bytesOf(first, first.length));
        tracks.add(bytesOf(second, second.length));
        final MidiSequence sequence = new MidiSequence(MidiSequence.SIMULTANEOUS_TRACKS, 96, tracks);
        ByteArrayOutputStream bytes = new ByteArrayOutputStream();
        FilePersistenceElement out = new FilePersistenceElement(bytes);

        // Action
        MidiPersistence.exportMidi(sequence, out);
        final ArrayList<Integer> written = bytesOf(bytes.toByteArray(), bytes.size());
        MidiSequence read = read(written);

        // Assert: the header and two chunks, and the same sequence back
        expectEq(14 + 8 + 8 + 8 + 4, written.size());
        expectEq((int)'M', written.get(0));
        expectEq((int)'d', written.get(3));
        expectEq(1, written.get(9));
        expectEq(2, written.get(11));
        expectEq(96, written.get(13));
        expectNe(null, read);
        expectEq(MidiSequence.SIMULTANEOUS_TRACKS, read.getFormat());
        expectEq(96, read.getDivision());
        expectEq(2, read.getTrackCount());
        expectEq(8, read.getTrack(0).size());
        expectEq(0x64, read.getTrack(0).get(3));
        expectEq(4, read.getTrack(1).size());
    }

    @Test
    void skipsALongerHeaderAndTheChunksOfOtherTypes() throws IOException
    {
        // Arrange: a header of 8 bytes, a chunk of another type, and a track
        final int[] data = { 'M', 'T', 'h', 'd', 0, 0, 0, 8, 0, 0, 0, 1, 0, 70, 0xAA, 0xBB,
                             'X', 'Y', 'Z', 'W', 0, 0, 0, 2, 1, 2,
                             'M', 'T', 'r', 'k', 0, 0, 0, 4, 0x00, 0xFF, 0x2F, 0x00 };

        // Action
        MidiSequence sequence = read(bytesOf(data, data.length));

        // Assert
        expectNe(null, sequence);
        expectEq(MidiSequence.ONE_TRACK, sequence.getFormat());
        expectEq(70, sequence.getDivision());
        expectEq(1, sequence.getTrackCount());
        expectEq(0xFF, sequence.getTrack(0).get(1));
    }

    @Test
    void rejectsWhatIsNotAMidiFileAndATrackPastTheEnd()
    {
        // Arrange
        final int[] mus = { 'M', 'U', 'S', 0x1A, 0, 0, 16, 0, 1, 0, 0, 0, 0, 0, 0x60, 0 };
        final int[] cut = { 'M', 'T', 'h', 'd', 0, 0, 0, 6, 0, 0, 0, 1, 0, 70,
                            'M', 'T', 'r', 'k', 0, 0, 0, 9, 0x00, 0xFF, 0x2F, 0x00 };

        // Action and assert
        expectThrow(IOException.class, () -> read(bytesOf(mus, mus.length)));
        expectThrow(IOException.class, () -> read(bytesOf(cut, cut.length)));
    }
}
