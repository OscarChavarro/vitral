package vsdk.toolkit.io.sound;

import java.io.ByteArrayOutputStream;
import java.io.File;
import java.io.IOException;
import java.util.ArrayList;
import java.util.HashMap;
import java.util.List;
import java.util.Map;

import org.junit.jupiter.api.Assumptions;
import org.junit.jupiter.api.Test;

import vsdk.toolkit.io.FilePersistenceElement;
import vsdk.toolkit.io.MonitoredPersistenceElement;
import vsdk.toolkit.io.PersistenceOperation;
import vsdk.toolkit.io.geometry.doom.wad.DoomTestWads;
import vsdk.toolkit.io.geometry.doom.wad.WadArchivePersistence;
import vsdk.toolkit.io.geometry.doom.wad.WadDirectory;
import vsdk.toolkit.io.geometry.doom.wad.WadLump;
import vsdk.toolkit.media.sound.PcmSound;

import static org.assertj.core.api.Assertions.assertThat;
import static org.junit.jupiter.api.Assertions.assertArrayEquals;
import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectNe;

/**
The tests of DmxSoundPersistence, with their helpers.
*/
class DmxSoundPersistenceTest
{
    /**
    A DMX lump of a format, a rate and a number of samples (the sample i is i), with extra bytes after them
    */
    static ArrayList<Integer> lumpOf(int format, int rate, int samples, int declared, int extra)
    {
        ArrayList<Integer> bytes = new ArrayList<Integer>();
        bytes.add(format & 0xFF);
        bytes.add(0);
        bytes.add(rate & 0xFF);
        bytes.add((rate >> 8) & 0xFF);
        for ( int i = 0; i < 4; i++ ) {
            bytes.add((declared >> (8 * i)) & 0xFF);
        }
        for ( int i = 0; i < samples + extra; i++ ) {
            bytes.add(i & 0xFF);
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

    static PcmSound read(ArrayList<Integer> bytes) throws IOException
    {
        FilePersistenceElement in = FilePersistenceElement.ofBytes(toArray(bytes));
        return DmxSoundPersistence.importSound(in, bytes.size());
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
        DmxSoundPersistence.importSound(in, bytes.size());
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
        DmxSoundPersistence.importSound(in, bytes.size());
        return labels;
    }

    @Test
    void readsTheSamplesBetweenThePaddings() throws IOException
    {
        // Arrange
        final ArrayList<Integer> bytes = lumpOf(3, 11025, 100, 100, 4);

        // Action
        PcmSound sound = read(bytes);

        // Assert: the 16 samples at each end are not played, nor the bytes after the samples
        expectNe(null, sound);
        expectEq(11025, sound.getSampleRate());
        expectEq(1, sound.getChannels());
        expectEq(8, sound.getBitsPerSample());
        expectEq(68, sound.getFrameCount());
        expectEq(16, sound.getData()[0] & 0xFF);
        expectEq(83, sound.getData()[67] & 0xFF);
    }

    @Test
    void doesNotReadWhatDmxDoesNotPlay() throws IOException
    {
        // Arrange: another format, more samples than the lump has, too few samples, and the shortest sound played
        final ArrayList<Integer> speaker = lumpOf(0, 140, 100, 100, 0);
        final ArrayList<Integer> cut = lumpOf(3, 11025, 100, 101, 0);
        final ArrayList<Integer> shortest = lumpOf(3, 11025, 48, 48, 0);
        final ArrayList<Integer> played = lumpOf(3, 11025, 49, 49, 0);

        // Action
        PcmSound fromSpeaker = read(speaker);
        PcmSound fromCut = read(cut);
        PcmSound fromShortest = read(shortest);
        PcmSound fromPlayed = read(played);

        // Assert
        expectEq(null, fromSpeaker);
        expectEq(null, fromCut);
        expectEq(null, fromShortest);
        expectNe(null, fromPlayed);
        expectEq(17, fromPlayed.getFrameCount());
    }

    @Test
    void doesNotReadALumpShorterThanTheHeader() throws IOException
    {
        // Arrange: the format and the rate, without the number of samples
        final ArrayList<Integer> bytes = new ArrayList<Integer>(lumpOf(3, 11025, 0, 0, 0).subList(0, 4));

        // Action
        PcmSound sound = read(bytes);

        // Assert
        expectEq(null, sound);
    }

    @Test
    void readsEveryByteOfTheLumpAndNoneAfterIt() throws IOException
    {
        // Arrange: a sound with extra bytes, one cut, one of another format, and a lump shorter than the header
        final ArrayList<Integer> extra = lumpOf(3, 11025, 100, 100, 5);
        final ArrayList<Integer> cut = lumpOf(3, 11025, 100, 101, 0);
        final ArrayList<Integer> speaker = lumpOf(0, 140, 10, 10, 0);
        final ArrayList<Integer> tiny = new ArrayList<Integer>(speaker.subList(0, 5));

        // Action
        final long afterExtra = positionAfter(extra);
        final long afterCut = positionAfter(cut);
        final long afterSpeaker = positionAfter(speaker);
        final long afterTiny = positionAfter(tiny);

        // Assert
        expectEq((long)extra.size(), afterExtra);
        expectEq((long)cut.size(), afterCut);
        expectEq((long)speaker.size(), afterSpeaker);
        expectEq((long)tiny.size(), afterTiny);
    }

    @Test
    void readsTheSoundOfThePistolOfDoom() throws IOException
    {
        // Arrange
        final String path = DoomTestWads.pathOf("doom.wad");
        if ( !new File(path).isFile() ) {
            Assumptions.abort(DoomTestWads.notFound("doom.wad"));
        }
        FilePersistenceElement in = new FilePersistenceElement(new File(path));
        final WadDirectory directory = WadArchivePersistence.importDirectory(in);
        final WadLump pistol = directory.getLump(directory.findLump("DSPISTOL"));
        in.seek(pistol.getPosition());

        // Action
        PcmSound sound = DmxSoundPersistence.importSound(in, pistol.getSize());
        in.close();

        // Assert: the header, then the samples but the paddings
        expectNe(null, sound);
        expectEq(11025, sound.getSampleRate());
        expectEq(pistol.getSize() - DmxSoundPersistence.HEADER_SIZE - 2 * DmxSoundPersistence.PADDING,
            sound.getFrameCount());
    }

    @Test
    void labelsEachFieldOfTheSound() throws IOException
    {
        // Arrange
        final ArrayList<Integer> bytes = lumpOf(3, 11025, 100, 100, 4);

        // Action
        List<String> labels = labelsOf(bytes);

        // Assert: the header is read field by field, then the samples in three runs
        assertThat(labels).containsExactly(
            "sound:vsdk.toolkit.media.sound.PcmSound@0",
            "  leadingPadding:byte[]@8",
            "  samples:byte[]@24",
            "  trailingPadding:byte[]@92");
    }

    @Test
    void writesTheSoundOfThePistolOfDoomAsAWave() throws IOException
    {
        // Arrange
        final String path = DoomTestWads.pathOf("doom.wad");
        if ( !new File(path).isFile() ) {
            Assumptions.abort(DoomTestWads.notFound("doom.wad"));
        }
        FilePersistenceElement in = new FilePersistenceElement(new File(path));
        final WadDirectory directory = WadArchivePersistence.importDirectory(in);
        final WadLump pistol = directory.getLump(directory.findLump("DSPISTOL"));
        in.seek(pistol.getPosition());
        final PcmSound sound = DmxSoundPersistence.importSound(in, pistol.getSize());
        in.close();
        ByteArrayOutputStream bytes = new ByteArrayOutputStream();

        // Action
        WavPersistence.exportWav(new FilePersistenceElement(bytes), sound);
        PcmSound wave = WavPersistence.importWav(FilePersistenceElement.ofBytes(bytes.toByteArray()), bytes.size());

        // Assert: a header of 44 bytes, the samples and the padding of an odd number of them
        expectEq(44 + sound.getFrameCount() + sound.getFrameCount() % 2, bytes.size());
        expectNe(null, wave);
        expectEq(11025, wave.getSampleRate());
        assertArrayEquals(sound.getData(), wave.getData());
    }
}
