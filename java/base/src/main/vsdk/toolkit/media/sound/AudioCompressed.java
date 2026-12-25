package vsdk.toolkit.media.sound;

import java.io.IOException;
import java.io.Serial;

/**
A compressed sound, the counterpart of `RGBAImageCompressed` for the
`Audio`: it keeps the bytes of the file in memory, as they are, and the
format that compresses them. There is no access to its samples; an
`AudioDecoder` of its format gives them, as a `PcmSound` (`decompress`).

The sample rate, the channels and the frames are the ones that whoever makes
it knows: 0 until the headers of the format are read or the sound is decoded.

This class is the place prepared for the compressed formats: no decoder is
written yet (`doc/audio.md`, section 5).
*/
public class AudioCompressed extends Audio
{
    @SuppressWarnings("FieldNameHidesFieldInSuperclass")
    @Serial private static final long serialVersionUID = 20261218L;

    public static final int COMPRESSION_UNKNOWN = 0;
    public static final int COMPRESSION_OGG_VORBIS = 1;
    public static final int COMPRESSION_MP3 = 2;

    private final int compressionFormat;
    private final int sampleRate;
    private final int channels;
    private final int frameCount;
    private final byte[] data;

    /**
    A sound of which only the bytes are known, of the format that they tell
    (`formatOf`). It keeps the array, without a copy.
    */
    public AudioCompressed(byte[] inData)
    {
        this(formatOf(inData), 0, 0, 0, inData);
    }

    public AudioCompressed(int inCompressionFormat, int inSampleRate, int inChannels, int inFrameCount,
                           byte[] inData)
    {
        compressionFormat = inCompressionFormat;
        sampleRate = inSampleRate;
        channels = inChannels;
        frameCount = inFrameCount;
        data = inData;
    }

    /**
    The format of some bytes, from their first ones: an Ogg page starts with
    `OggS`, and an MP3 file with an `ID3` tag or with the header of a frame
    (11 bits in 1, the synchronism, and the layer III)
    */
    public static int formatOf(byte[] bytes)
    {
        if ( startsWith(bytes, "OggS") ) {
            return COMPRESSION_OGG_VORBIS;
        }
        if ( startsWith(bytes, "ID3") ||
             (bytes.length >= 2 && (bytes[0] & 0xFF) == 0xFF && (bytes[1] & 0xE6) == 0xE2) ) {
            return COMPRESSION_MP3;
        }
        return COMPRESSION_UNKNOWN;
    }

    private static boolean startsWith(byte[] bytes, String text)
    {
        if ( bytes.length < text.length() ) {
            return false;
        }
        for ( int i = 0; i < text.length(); i++ ) {
            if ( (bytes[i] & 0xFF) != text.charAt(i) ) {
                return false;
            }
        }
        return true;
    }

    public int getCompressionFormat()
    {
        return compressionFormat;
    }

    @Override
    public int getSampleRate()
    {
        return sampleRate;
    }

    @Override
    public int getChannels()
    {
        return channels;
    }

    @Override
    public int getFrameCount()
    {
        return frameCount;
    }

    /**
    The compressed bytes, the array of the sound itself
    */
    public byte[] getData()
    {
        return data;
    }

    @Override
    public int getSizeInBytes()
    {
        return data.length + 4 * INT_SIZE_IN_BYTES + POINTER_SIZE_IN_BYTES;
    }

    /**
    The sound with its samples in memory. Throws IOException when the decoder
    does not take this format or the bytes are wrong.
    */
    /// OWN (return): new sound of the decoder; the caller holds it.
    public PcmSound decompress(AudioDecoder decoder) throws IOException
    {
        if ( !decoder.accepts(compressionFormat) ) {
            throw new IOException("AudioCompressed: the decoder does not take the format " + compressionFormat);
        }
        return decoder.decode(this);
    }
}
