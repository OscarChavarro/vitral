package vsdk.toolkit.io.music.doom;

import java.io.ByteArrayOutputStream;
import java.io.File;
import java.io.IOException;
import java.util.ArrayList;
import java.util.Arrays;

import org.junit.jupiter.api.Assumptions;
import org.junit.jupiter.api.Test;

import vsdk.toolkit.io.FilePersistenceElement;
import vsdk.toolkit.io.MonitoredPersistenceElement;
import vsdk.toolkit.io.PersistenceOperation;
import vsdk.toolkit.io.geometry.doom.wad.DoomTestWads;
import vsdk.toolkit.io.geometry.doom.wad.WadArchivePersistence;
import vsdk.toolkit.io.geometry.doom.wad.WadDirectory;
import vsdk.toolkit.io.geometry.doom.wad.WadLump;
import vsdk.toolkit.io.music.MidiPersistence;
import vsdk.toolkit.media.music.MidiEvent;
import vsdk.toolkit.media.music.MidiEventCommand;
import vsdk.toolkit.media.music.MidiSequence;
import vsdk.toolkit.media.music.MidiTrack;

import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectGt;
import static vsdk.toolkit.GTestAssertions.expectNe;
import static vsdk.toolkit.GTestAssertions.expectThrow;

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

    static void expectTrack(MidiSequence sequence, int[] expected, int length) throws IOException
    {
        // The track as the bytes of its chunk in a MIDI file: after the header and the one of the chunk
        final int start = 22;
        ByteArrayOutputStream bytes = new ByteArrayOutputStream();
        expectEq(1, sequence.getTrackCount());
        MidiPersistence.exportMidi(sequence, new FilePersistenceElement(bytes));
        final byte[] file = bytes.toByteArray();
        expectEq(start + length, file.length);
        for ( int i = 0; i < length; i++ ) {
            expectEq(expected[i], file[start + i] & 0xFF, "byte " + i);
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
        expectEq(100, second.getTrack(0).getEvent(1).getData(1));
        expectEq(127, alone.getTrack(0).getEvent(1).getData(1));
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
    void readsTheHeaderAndFindsTheEventsOfTheLump() throws IOException
    {
        // Arrange: two instruments, and two keys of two channels with a program before
        final int[] data = { 'M', 'U', 'S', 0x1A, 11, 0, 20, 0, 2, 0, 1, 0, 2, 0, 0, 0, 30, 0, 135, 0,
                             0x40, 0, 30, 0x10, 40, 0x9F, 35, 0x05, 0x81, 40, 0x03, 0x60 };
        ArrayList<Integer> bytes = new ArrayList<Integer>();
        for ( int i = 0; i < data.length; i++ ) {
            bytes.add(data[i]);
        }

        // Action
        final MusScore score = new MusPersistence().importScore(FilePersistenceElement.ofBytes(toArray(bytes)),
            bytes.size());

        // Assert: the conversion adds an event at the first use of the channels 0 and 1
        expectNe(null, score);
        expectEq(11, score.getHeader().getScoreLength());
        expectEq(20, score.getHeader().getScoreStart());
        expectEq(2, score.getHeader().getPrimaryChannels());
        expectEq(1, score.getHeader().getSecondaryChannels());
        expectEq(2, score.getHeader().getInstrumentCount());
        expectEq(135, score.getHeader().getInstrument(1));
        final MidiTrack track = score.getSequence().getTrack(0);
        expectEq(5, score.getEventCount());
        expectEq(7, track.getEventCount());
        expectEq(1, score.getMidiEventOf(0));
        expectEq(MidiEventCommand.PROGRAM_CHANGE, track.getEvent(1).getCommand());
        expectEq(3, score.getMidiEventOf(2));
        expectEq(9, track.getEvent(3).getChannel());
        expectEq(5, score.getMidiEventOf(3));
        expectEq(5, track.getEvent(5).getTick());
        expectEq(8, track.getEvent(6).getTick());
        expectEq(4, score.findEventOf(6));
        expectEq(-1, score.findEventOf(0));
        expectEq(-1, score.findEventOf(4));
    }

    @Test
    void labelsEachEventWithWhatItIs() throws IOException
    {
        // Arrange
        final int[] events = { 0x90, 0x80 | 52, 100, 0x81, 0x00, 0x60 };
        ArrayList<String> texts = new ArrayList<String>();
        final ArrayList<Integer> bytes = musOf(events, events.length);

        // Action
        try ( MonitoredPersistenceElement in = new MonitoredPersistenceElement(
                  FilePersistenceElement.ofBytes(toArray(bytes)), event -> {
                      if ( event.operation() == PersistenceOperation.LABEL_END && event.value() != null ) {
                          texts.add(event.labelName() + ": " + event.value());
                      }
                  }) ) {
            new MusPersistence().importMus(in, bytes.size());
        }

        // Assert
        expectEq(2, texts.size());
        expectEq("event: channel 1: note on E3, velocity 100, then 128 ticks", texts.get(0));
        expectEq("event: end of track", texts.get(1));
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
            if ( sequence != null && sequence.getTrackCount() == 1 && sequence.getTrack(0).getEventCount() > 1 ) {
                converted++;
            }
        }
        in.close();

        // Assert
        expectGt(music, 0);
        expectEq(music, converted);
    }

    @Test
    void convertsTheControllersAndTheWheel() throws IOException
    {
        // Arrange: the wheel at its center, all the sounds off (10), the controllers reset (14), the volume (3) with
        // 8 bits and the program (0)
        final int[] events = { 0x20, 128, 0x30, 10, 0x30, 14, 0x40, 3, 200, 0x40, 0, 25, 0x60 };

        // Action
        MidiSequence sequence = read(new MusPersistence(), musOf(events, events.length));

        // Assert: after all the notes off of the first use of the channel; the controllers 120, 121 and 7 of MIDI
        expectNe(null, sequence);
        final int[] expected = { 0x00, 0xB0, 0x7B, 0x00, 0x00, 0xE0, 0x00, 0x40, 0x00, 0xB0, 0x78, 0x00,
                                 0x00, 0xB0, 0x79, 0x00, 0x00, 0xB0, 0x07, 0x7F, 0x00, 0xC0, 25,
                                 0x00, 0xFF, 0x2F, 0x00 };
        expectTrack(sequence, expected, expected.length);
    }

    @Test
    void rejectsWrongControllersAndEventsCutAtTheEnd() throws IOException
    {
        // Arrange: system controllers out of 10 to 14, a controller with a value over 9, then a velocity, a delay, its
        // second byte and the value of a controller that are missing
        final int[][] scores = { { 0x30, 9, 0x60 }, { 0x30, 15, 0x60 }, { 0x40, 10, 0 }, { 0x10, 0x80 | 60 },
                                 { 0x90, 60 }, { 0x90, 60, 0x81 }, { 0x40, 3 } };
        MusPersistence reader = new MusPersistence();

        for ( int i = 0; i < scores.length; i++ ) {
            // Action
            MidiSequence sequence = read(reader, musOf(scores[i], scores[i].length));

            // Assert
            expectEq(null, sequence, "score " + i);
        }
    }

    /**
    Reads the lump from its first size bytes, checking that every label that starts ends too
    @return true if the reader reports that the lump ends before its length
    */
    private static boolean isCutReported(byte[] data, int size) throws IOException
    {
        final int[] labels = new int[2];
        final MonitoredPersistenceElement in = new MonitoredPersistenceElement(
            FilePersistenceElement.ofBytes(Arrays.copyOf(data, size)), e -> {
                labels[0] += e.operation() == PersistenceOperation.LABEL_START ? 1 : 0;
                labels[1] += e.operation() == PersistenceOperation.LABEL_END ? 1 : 0;
            });
        boolean reported = false;
        try {
            expectNe(null, new MusPersistence().importMus(in, data.length));
        }
        catch ( IOException e ) {
            reported = true;
        }
        expectGt(labels[0], 0, "size " + size);
        expectEq(labels[0], labels[1], "size " + size);
        return reported;
    }

    @Test
    void aLumpThatEndsBeforeItsLengthIsReported() throws IOException
    {
        // Arrange: 2 instruments and a key with its velocity and a delay of two bytes
        final byte[] data = { 'M', 'U', 'S', 0x1A, 6, 0, 20, 0, 1, 0, 0, 0, 2, 0, 0, 0, 30, 0, (byte)135, 0,
                              (byte)0x90, (byte)(0x80 | 60), 100, (byte)0x81, 0x00, 0x60 };

        for ( int size = 1; size <= data.length; size++ ) {
            // Action
            final boolean reported = isCutReported(data, size);

            // Assert
            expectEq(size < data.length, reported, "size " + size);
        }
    }

    @Test
    void aNegativeLengthIsReported()
    {
        // Arrange
        final FilePersistenceElement in = FilePersistenceElement.ofBytes(new byte[] { 'M' });

        // Action and assert
        expectThrow(IOException.class, () -> new MusPersistence().importMus(in, -1));
    }
}
