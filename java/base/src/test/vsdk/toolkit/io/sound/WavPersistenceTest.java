package vsdk.toolkit.io.sound;

import java.io.ByteArrayOutputStream;
import java.io.IOException;
import java.nio.charset.StandardCharsets;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.io.FilePersistenceElement;
import vsdk.toolkit.media.sound.PcmSound;

import static org.junit.jupiter.api.Assertions.assertArrayEquals;
import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectNe;
import static vsdk.toolkit.GTestAssertions.expectThrow;

/**
The tests of WavPersistence, with their helpers.
*/
class WavPersistenceTest
{
    static PcmSound soundOf(int sampleRate, int channels, int bitsPerSample, int... bytes)
    {
        final byte[] data = new byte[bytes.length];
        for ( int i = 0; i < bytes.length; i++ ) {
            data[i] = (byte)bytes[i];
        }
        return new PcmSound(sampleRate, channels, bitsPerSample, data);
    }

    static byte[] export(PcmSound sound) throws IOException
    {
        ByteArrayOutputStream bytes = new ByteArrayOutputStream();
        FilePersistenceElement out = new FilePersistenceElement(bytes);
        WavPersistence.exportWav(out, sound);
        return bytes.toByteArray();
    }

    static int[] unsignedBytesOf(byte[] bytes)
    {
        int[] values = new int[bytes.length];
        for ( int i = 0; i < bytes.length; i++ ) {
            values[i] = bytes[i] & 0xFF;
        }
        return values;
    }

    static void writeTag(FilePersistenceElement out, String tag) throws IOException
    {
        final byte[] bytes = tag.getBytes(StandardCharsets.ISO_8859_1);
        out.writeBytes(bytes, 0, bytes.length);
    }

    /**
    A wave file with a format, a `fmt ` chunk of 18 bytes, a `LIST` chunk of 3 bytes and its padding, a `data`
    chunk of two bytes, and 4 bytes after the RIFF file
    */
    static byte[] waveWithOtherChunks(int format) throws IOException
    {
        ByteArrayOutputStream bytes = new ByteArrayOutputStream();
        FilePersistenceElement out = new FilePersistenceElement(bytes);
        writeTag(out, "RIFF");
        out.writeInt32LE(4 + 8 + 18 + 8 + 4 + 8 + 2);
        writeTag(out, "WAVE");
        writeTag(out, "fmt ");
        out.writeInt32LE(18);
        out.writeInt16LE(format);
        out.writeInt16LE(1);
        out.writeInt32LE(8000);
        out.writeInt32LE(8000);
        out.writeInt16LE(1);
        out.writeInt16LE(8);
        out.writeInt16LE(0);
        writeTag(out, "LIST");
        out.writeInt32LE(3);
        writeTag(out, "abc");
        out.writeInt8(0);
        writeTag(out, "data");
        out.writeInt32LE(2);
        out.writeInt8(0x10);
        out.writeInt8(0xF0);
        writeTag(out, "junk");
        return bytes.toByteArray();
    }

    @Test
    void writesTheHeaderAndTheSamples() throws IOException
    {
        // Arrange: two frames of stereo samples of 16 bits
        final PcmSound sound = soundOf(44100, 2, 16, 1, 2, 3, 4, 0xFD, 0xFE, 0xFF, 0x80);

        // Action
        final int[] bytes = unsignedBytesOf(export(sound));

        // Assert: the RIFF header, the fmt chunk (44100 * 4 bytes per second) and the data chunk
        final int[] expected = {
            'R', 'I', 'F', 'F', 44, 0, 0, 0, 'W', 'A', 'V', 'E',
            'f', 'm', 't', ' ', 16, 0, 0, 0, 1, 0, 2, 0, 0x44, 0xAC, 0, 0, 0x10, 0xB1, 0x02, 0, 4, 0, 16, 0,
            'd', 'a', 't', 'a', 8, 0, 0, 0, 1, 2, 3, 4, 0xFD, 0xFE, 0xFF, 0x80
        };
        expectEq(expected.length, bytes.length);
        for ( int i = 0; i < expected.length; i++ ) {
            expectEq(expected[i], bytes[i], "byte " + i);
        }
    }

    @Test
    void padsTheDataOfAnOddSize() throws IOException
    {
        // Arrange: three samples of 8 bits
        final PcmSound sound = soundOf(11025, 1, 8, 128, 255, 0);

        // Action
        final int[] bytes = unsignedBytesOf(export(sound));

        // Assert: the data chunk keeps its size, and the RIFF file counts the padding
        expectEq(44 + 4, bytes.length);
        expectEq(36 + 4, bytes[4]);
        expectEq(11025 & 0xFF, bytes[28]);
        expectEq(1, bytes[32]);
        expectEq(8, bytes[34]);
        expectEq(3, bytes[40]);
        expectEq(0, bytes[47]);
    }

    @Test
    void readsBackWhatItWrites() throws IOException
    {
        // Arrange: a stereo sound of 16 bits, and a mono one of 8 bits with an odd size
        final PcmSound stereo = soundOf(44100, 2, 16, 1, 2, 3, 4, 0xFD, 0xFE, 0xFF, 0x80);
        final PcmSound odd = soundOf(11025, 1, 8, 128, 255, 0);
        final byte[] stereoFile = export(stereo);
        final byte[] oddFile = export(odd);

        // Action
        FilePersistenceElement stereoIn = FilePersistenceElement.ofBytes(stereoFile);
        PcmSound fromStereo = WavPersistence.importWav(stereoIn, stereoFile.length);
        FilePersistenceElement oddIn = FilePersistenceElement.ofBytes(oddFile);
        PcmSound fromOdd = WavPersistence.importWav(oddIn, oddFile.length);

        // Assert
        expectNe(null, fromStereo);
        expectEq(44100, fromStereo.getSampleRate());
        expectEq(2, fromStereo.getChannels());
        expectEq(16, fromStereo.getBitsPerSample());
        assertArrayEquals(stereo.toByteArray(), fromStereo.toByteArray());
        expectEq((long)stereoFile.length, stereoIn.position());
        expectNe(null, fromOdd);
        expectEq(11025, fromOdd.getSampleRate());
        expectEq(1, fromOdd.getChannels());
        expectEq(8, fromOdd.getBitsPerSample());
        assertArrayEquals(odd.toByteArray(), fromOdd.toByteArray());
        expectEq((long)oddFile.length, oddIn.position());
    }

    @Test
    void skipsTheChunksItDoesNotKnow() throws IOException
    {
        // Arrange
        final byte[] file = waveWithOtherChunks(WavPersistence.PCM);

        // Action
        FilePersistenceElement in = FilePersistenceElement.ofBytes(file);
        PcmSound sound = WavPersistence.importWav(in, file.length);

        // Assert: the samples of the data chunk, and every byte read
        expectNe(null, sound);
        expectEq(8000, sound.getSampleRate());
        expectEq(2, sound.getFrameCount());
        expectEq(0x10, sound.toByteArray()[0] & 0xFF);
        expectEq(0xF0, sound.toByteArray()[1] & 0xFF);
        expectEq((long)file.length, in.position());
    }

    @Test
    void doesNotReadWhatIsNotAWaveOfPcm() throws IOException
    {
        // Arrange: samples of floating point, a file of another form, a cut file and a file without samples
        final byte[] floating = waveWithOtherChunks(3);
        final byte[] other = waveWithOtherChunks(WavPersistence.PCM);
        other[8] = 'A';
        final byte[] cut = export(soundOf(11025, 1, 8, 1, 2, 3, 4));
        final byte[] empty = waveWithOtherChunks(WavPersistence.PCM);
        empty[50] = 'D';

        // Action
        PcmSound fromFloating = WavPersistence.importWav(FilePersistenceElement.ofBytes(floating), floating.length);

        // Assert
        expectEq(null, fromFloating);
        expectThrow(IOException.class,
            () -> WavPersistence.importWav(FilePersistenceElement.ofBytes(other), other.length));
        expectThrow(IOException.class,
            () -> WavPersistence.importWav(FilePersistenceElement.ofBytes(cut), cut.length - 1));
        expectThrow(IOException.class,
            () -> WavPersistence.importWav(FilePersistenceElement.ofBytes(empty), empty.length));
    }
}
