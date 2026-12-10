package vsdk.toolkit.io.sound;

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
import vsdk.toolkit.media.sound.PcmSound;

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
        expectEq(16, sound.getData().get(0));
        expectEq(83, sound.getData().get(67));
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
}
