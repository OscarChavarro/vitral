package vsdk.toolkit.io.music;

import java.io.File;
import java.io.IOException;
import java.util.ArrayList;

import org.junit.jupiter.api.Assumptions;
import org.junit.jupiter.api.Test;

import vsdk.toolkit.io.FilePersistenceElement;
import vsdk.toolkit.io.geometry.doom.wad.DoomTestWads;
import vsdk.toolkit.io.geometry.doom.wad.WadArchivePersistence;
import vsdk.toolkit.io.geometry.doom.wad.WadDirectory;
import vsdk.toolkit.io.geometry.doom.wad.WadLump;
import vsdk.toolkit.media.music.MidiSequence;

import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectGt;
import static vsdk.toolkit.GTestAssertions.expectNe;

/**
The tests of MusPersistence, with their helpers.
*/
class MusPersistenceTest
{
    /**
    A MUS lump: the header (the score starts at 16) and the events
    */
    static ArrayList<Integer> musOf(int[] events, int length)
    {
        final int[] header = { 'M', 'U', 'S', 0x1A, length & 0xFF, 0, 16, 0, 1, 0, 0, 0, 0, 0, 0, 0 };
        ArrayList<Integer> bytes = new ArrayList<Integer>();
        for ( int i = 0; i < header.length; i++ ) {
            bytes.add(header[i]);
        }
        for ( int i = 0; i < length; i++ ) {
            bytes.add(events[i] & 0xFF);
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

    static MidiSequence read(MusPersistence reader, ArrayList<Integer> bytes) throws IOException
    {
        FilePersistenceElement in = FilePersistenceElement.ofBytes(toArray(bytes));
        return reader.importMus(in, bytes.size());
    }

    static void expectTrack(MidiSequence sequence, int[] expected, int length)
    {
        expectEq(1, sequence.getTrackCount());
        final ArrayList<Integer> track = sequence.getTrack(0);
        expectEq(length, track.size());
        for ( int i = 0; i < length; i++ ) {
            expectEq(expected[i], track.get(i), "byte " + i);
        }
    }

    @Test
    void convertsTheEventsAndTheDelays() throws IOException
    {
        // Arrange: a key pressed with a velocity, the key released and 128 ticks, and the end of the score
        final int[] events = { 0x10, 0x80 | 60, 100, 0x80, 60, 0x81, 0x00, 0x60 };
        MusPersistence reader = new MusPersistence();

        // Action
        MidiSequence sequence = read(reader, musOf(events, events.length));

        // Assert: all the notes off at the first use of the channel, then the events, the delay and the end
        expectNe(null, sequence);
        expectEq(MidiSequence.ONE_TRACK, sequence.getFormat());
        expectEq(MusPersistence.DIVISION, sequence.getDivision());
        final int[] expected = { 0x00, 0xB0, 0x7B, 0x00, 0x00, 0x90, 60, 100, 0x00, 0x80, 60, 0x00,
                                 0x81, 0x00, 0xFF, 0x2F, 0x00 };
        expectTrack(sequence, expected, expected.length);
    }

    @Test
    void keepsTheVelocitiesFromOneScoreToTheNext() throws IOException
    {
        // Arrange: a score that gives a velocity, and one that does not
        final int[] loud = { 0x10, 0x80 | 60, 100, 0x60 };
        final int[] plain = { 0x10, 62, 0x60 };
        MusPersistence reader = new MusPersistence();
        MusPersistence fresh = new MusPersistence();

        // Action
        MidiSequence first = read(reader, musOf(loud, loud.length));
        MidiSequence second = read(reader, musOf(plain, plain.length));
        MidiSequence alone = read(fresh, musOf(plain, plain.length));

        // Assert: the second score has the velocity of the first; a new reader starts at 127
        expectNe(null, first);
        expectNe(null, second);
        expectNe(null, alone);
        expectEq(100, second.getTrack(0).get(7));
        expectEq(127, alone.getTrack(0).get(7));
    }

    @Test
    void rejectsAScoreWithoutItsEndOrWithAnUnknownEvent() throws IOException
    {
        // Arrange
        final int[] unfinished = { 0x10, 60 };
        final int[] unknown = { 0x50, 0x60 };
        MusPersistence reader = new MusPersistence();

        // Action and assert
        expectEq(null, read(reader, musOf(unfinished, unfinished.length)));
        expectEq(null, read(reader, musOf(unknown, unknown.length)));
    }

    @Test
    void rejectsACutHeaderAndAScoreThatStartsAtTheEnd() throws IOException
    {
        // Arrange
        final int[] events = { 0x90, 60, 0x05, 0x60 };
        final ArrayList<Integer> whole = musOf(events, events.length);
        ArrayList<Integer> cut = new ArrayList<Integer>();
        for ( int i = 0; i < 10; i++ ) {
            cut.add(whole.get(i));
        }
        ArrayList<Integer> late = new ArrayList<Integer>(whole);
        late.set(6, whole.size() & 0xFF);
        MusPersistence reader = new MusPersistence();

        // Action
        MidiSequence fromWhole = read(reader, whole);

        // Assert: the whole score is read, with the delay of 5 before the end
        expectNe(null, fromWhole);
        final int[] expected = { 0x00, 0xB0, 0x7B, 0x00, 0x00, 0x90, 60, 127, 0x05, 0xFF, 0x2F, 0x00 };
        expectTrack(fromWhole, expected, expected.length);
        expectEq(null, read(reader, cut));
        expectEq(null, read(reader, late));
    }

    @Test
    void convertsTheMusicOfDoom() throws IOException
    {
        // Arrange
        final String path = DoomTestWads.pathOf("doom.wad");
        if ( !new File(path).isFile() ) {
            Assumptions.abort(DoomTestWads.notFound("doom.wad"));
        }
        FilePersistenceElement in = new FilePersistenceElement(new File(path));
        final WadDirectory directory = WadArchivePersistence.importDirectory(in);
        MusPersistence reader = new MusPersistence();
        int converted = 0;
        int music = 0;

        // Action: every lump of music (D_*)
        for ( int i = 0; i < directory.getLumpCount(); i++ ) {
            final WadLump lump = directory.getLump(i);
            if ( !lump.getName().startsWith("D_") ) {
                continue;
            }
            music++;
            in.seek(lump.getPosition());
            MidiSequence sequence = reader.importMus(in, lump.getSize());
            if ( sequence != null && sequence.getTrackCount() == 1 && sequence.getTrack(0).size() > 4 ) {
                converted++;
            }
        }
        in.close();

        // Assert
        expectGt(music, 0);
        expectEq(music, converted);
    }
}
