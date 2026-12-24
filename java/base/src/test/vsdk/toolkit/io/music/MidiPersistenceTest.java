package vsdk.toolkit.io.music;

import java.io.ByteArrayOutputStream;
import java.io.IOException;
import java.util.ArrayList;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.io.FilePersistenceElement;
import vsdk.toolkit.media.music.MidiEvent;
import vsdk.toolkit.media.music.MidiEventCommand;
import vsdk.toolkit.media.music.MidiEventMetaType;
import vsdk.toolkit.media.music.MidiSequence;
import vsdk.toolkit.media.music.MidiTrack;

import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectNe;
import static vsdk.toolkit.GTestAssertions.expectThrow;
import static vsdk.toolkit.GTestAssertions.expectTrue;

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
        ArrayList<MidiTrack> tracks = new ArrayList<MidiTrack>();
        final MidiTrack first = new MidiTrack();
        first.addEvent(MidiEvent.ofChannel(0, MidiEventCommand.NOTE_ON, 2, 0x3C, 0x64));
        first.addEvent(MidiEvent.ofMeta(300, MidiEventMetaType.END_OF_TRACK, new int[0]));
        final MidiTrack second = new MidiTrack();
        second.addEvent(MidiEvent.ofMeta(0, MidiEventMetaType.END_OF_TRACK, new int[0]));
        tracks.add(first);
        tracks.add(second);
        final MidiSequence sequence = new MidiSequence(MidiSequence.SIMULTANEOUS_TRACKS, 96, tracks);
        ByteArrayOutputStream bytes = new ByteArrayOutputStream();
        FilePersistenceElement out = new FilePersistenceElement(bytes);

        // Action
        MidiPersistence.exportMidi(sequence, out);
        final ArrayList<Integer> written = bytesOf(bytes.toByteArray(), bytes.size());
        MidiSequence read = read(written);

        // Assert: the header and two chunks, and the same sequence back
        expectEq(14 + 8 + 9 + 8 + 4, written.size());
        expectEq((int)'M', written.get(0));
        expectEq((int)'d', written.get(3));
        expectEq(1, written.get(9));
        expectEq(2, written.get(11));
        expectEq(96, written.get(13));
        expectNe(null, read);
        expectEq(MidiSequence.SIMULTANEOUS_TRACKS, read.getFormat());
        expectEq(96, read.getDivision());
        expectEq(2, read.getTrackCount());
        expectEq(2, read.getTrack(0).getEventCount());
        expectEq(2, read.getTrack(0).getEvent(0).getChannel());
        expectEq(0x64, read.getTrack(0).getEvent(0).getData(1));
        expectEq(300, read.getTrack(0).getLastTick());
        expectEq(1, read.getTrack(1).getEventCount());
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
        expectEq(MidiEventCommand.META, sequence.getTrack(0).getEvent(0).getCommand());
    }

    @Test
    void readsTheRunningStatusTheMetaEventsAndTheExclusiveOnes() throws IOException
    {
        // Arrange: a name, a tempo, an exclusive message, two notes with one status, a program and the end
        final int[] data = { 'M', 'T', 'h', 'd', 0, 0, 0, 6, 0, 0, 0, 1, 0, 96,
                             'M', 'T', 'r', 'k', 0, 0, 0, 34,
                             0, 0xFF, 0x03, 2, 'H', 'i', 0, 0xFF, 0x51, 3, 0x07, 0xA1, 0x20,
                             0, 0xF0, 2, 0x43, 0xF7, 0, 0x91, 60, 100, 0x60, 60, 0,
                             0, 0xC1, 30, 0, 0xFF, 0x2F, 0, 9, 9 };

        // Action
        final MidiTrack track = read(bytesOf(data, data.length)).getTrack(0);

        // Assert
        expectEq(7, track.getEventCount());
        expectEq("Hi", track.getName());
        expectEq(500000, track.getEvent(1).getTempo());
        expectEq(MidiEventCommand.SYSTEM_EXCLUSIVE, track.getEvent(2).getCommand());
        expectEq(2, track.getEvent(2).getDataCount());
        expectTrue(track.getEvent(3).isKeyPress());
        expectTrue(track.getEvent(4).isKeyRelease());
        expectEq(96, track.getEvent(4).getTick());
        expectEq(1, track.getEvent(5).getDataCount());
        expectEq("channel 2: program 30 Distortion Guitar", track.getEvent(5).describe());
    }

    @Test
    void rejectsWhatIsNotAMidiFileAndATrackCutInsideAnEvent()
    {
        // Arrange
        final int[] mus = { 'M', 'U', 'S', 0x1A, 0, 0, 16, 0, 1, 0, 0, 0, 0, 0, 0x60, 0 };
        final int[] cut = { 'M', 'T', 'h', 'd', 0, 0, 0, 6, 0, 0, 0, 1, 0, 70,
                            'M', 'T', 'r', 'k', 0, 0, 0, 9, 0x00, 0x91, 60 };

        // Action and assert
        expectThrow(IOException.class, () -> read(bytesOf(mus, mus.length)));
        expectThrow(IOException.class, () -> read(bytesOf(cut, cut.length)));
    }

    @Test
    void takesATrackWhoseLengthGoesPastTheEndOfTheFile() throws IOException
    {
        // Arrange: a length of 9 for the 4 bytes of the end event
        final int[] data = { 'M', 'T', 'h', 'd', 0, 0, 0, 6, 0, 0, 0, 1, 0, 70,
                             'M', 'T', 'r', 'k', 0, 0, 0, 9, 0x00, 0xFF, 0x2F, 0x00 };

        // Action
        final MidiSequence sequence = read(bytesOf(data, data.length));

        // Assert
        expectEq(1, sequence.getTrackCount());
        expectEq(1, sequence.getTrack(0).getEventCount());
        expectTrue(sequence.getTrack(0).getEvent(0).getCommand() == MidiEventCommand.META);
    }

    @Test
    void takesATrackWhoseLengthEndsInsideAnEvent() throws IOException
    {
        // Arrange: a length of 2 for a note and the end event, and then a second track
        final int[] data = { 'M', 'T', 'h', 'd', 0, 0, 0, 6, 0, 1, 0, 2, 0, 70,
                             'M', 'T', 'r', 'k', 0, 0, 0, 2, 0x00, 0x91, 60, 100, 0x10, 0xFF, 0x2F, 0x00,
                             'M', 'T', 'r', 'k', 0, 0, 0, 4, 0x00, 0xFF, 0x2F, 0x00 };

        // Action
        final MidiSequence sequence = read(bytesOf(data, data.length));

        // Assert: the events say where the first track ends
        expectEq(2, sequence.getTrackCount());
        expectEq(2, sequence.getTrack(0).getEventCount());
        expectTrue(sequence.getTrack(0).getEvent(0).isKeyPress());
        expectEq(16, sequence.getTrack(0).getLastTick());
        expectEq(1, sequence.getTrack(1).getEventCount());
    }
}
