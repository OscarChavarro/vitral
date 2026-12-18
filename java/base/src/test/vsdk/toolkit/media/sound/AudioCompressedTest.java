package vsdk.toolkit.media.sound;

import java.io.IOException;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.io.FilePersistenceElement;
import vsdk.toolkit.io.sound.AudioCompressedPersistence;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.assertThatThrownBy;

/**
The format of a compressed sound, and how a decoder is asked for its samples.
*/
class AudioCompressedTest
{
    private static final byte[] OGG = {'O', 'g', 'g', 'S', 0, 2};

    /**
    A decoder of Ogg Vorbis that always gives two samples
    */
    private static final class FakeDecoder implements AudioDecoder
    {
        @Override
        public boolean accepts(int compressionFormat)
        {
            return compressionFormat == AudioCompressed.COMPRESSION_OGG_VORBIS;
        }

        @Override
        public PcmSound decode(AudioCompressed audio)
        {
            return new PcmSound(8000, 1, 8, new byte[2]);
        }
    }

    @Test
    void tellsTheFormatFromTheFirstBytes()
    {
        assertThat(AudioCompressed.formatOf(OGG)).isEqualTo(AudioCompressed.COMPRESSION_OGG_VORBIS);
        assertThat(AudioCompressed.formatOf(new byte[] {'I', 'D', '3', 4})).isEqualTo(AudioCompressed.COMPRESSION_MP3);
        assertThat(AudioCompressed.formatOf(new byte[] {(byte)0xFF, (byte)0xFB}))
            .isEqualTo(AudioCompressed.COMPRESSION_MP3);
        assertThat(AudioCompressed.formatOf(new byte[] {(byte)0xFF, (byte)0xD8}))
            .isEqualTo(AudioCompressed.COMPRESSION_UNKNOWN);
        assertThat(AudioCompressed.formatOf(new byte[] {'R', 'I', 'F', 'F'}))
            .isEqualTo(AudioCompressed.COMPRESSION_UNKNOWN);
        assertThat(AudioCompressed.formatOf(new byte[0])).isEqualTo(AudioCompressed.COMPRESSION_UNKNOWN);
    }

    @Test
    void isReadWholeAndDecodedByADecoderOfItsFormat() throws IOException
    {
        AudioCompressed audio = AudioCompressedPersistence.importAudio(FilePersistenceElement.ofBytes(OGG), OGG.length);

        assertThat(audio.getData()).isEqualTo(OGG);
        assertThat(audio.getFrameCount()).isZero();
        assertThat(audio.getDuration()).isZero();
        assertThat(audio.decompress(new FakeDecoder()).getFrameCount()).isEqualTo(2);
    }

    @Test
    void isRejectedWhenNobodyKnowsItsFormat()
    {
        final byte[] wave = {'R', 'I', 'F', 'F'};
        AudioCompressed mp3 = new AudioCompressed(AudioCompressed.COMPRESSION_MP3, 44100, 2, 88200, new byte[4]);

        assertThat(mp3.getDuration()).isEqualTo(2.0);
        assertThatThrownBy(() -> mp3.decompress(new FakeDecoder())).isInstanceOf(IOException.class);
        assertThatThrownBy(() -> AudioCompressedPersistence.importAudio(FilePersistenceElement.ofBytes(wave),
            wave.length)).isInstanceOf(IOException.class);
        assertThatThrownBy(() -> AudioCompressedPersistence.importAudio(FilePersistenceElement.ofBytes(wave), -1))
            .isInstanceOf(IOException.class);
    }
}
