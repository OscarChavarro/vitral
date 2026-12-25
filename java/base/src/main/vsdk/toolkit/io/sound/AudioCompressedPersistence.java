package vsdk.toolkit.io.sound;

import java.io.IOException;

import vsdk.toolkit.io.PersistenceElement;
import vsdk.toolkit.io.PersistenceLabel;
import vsdk.toolkit.media.sound.AudioCompressed;

/**
Reads the files of compressed sound (`.ogg`, `.mp3`) into memory, as they
are, and tells their format. The skeleton of their readers: the headers of
each format (the pages of Ogg, the frames of MP3) are not read yet
(`doc/audio.md`, section 5).
*/
public final class AudioCompressedPersistence
{
    private static final String AUDIO_TYPE = "vsdk.toolkit.media.sound.AudioCompressed";

    private AudioCompressedPersistence()
    {
    }

    /**
    The sound of the next length bytes. Throws IOException when they can not be
    read or are of no known format.
    */
    /// OWN (return): new object; the caller holds it.
    public static AudioCompressed importAudio(PersistenceElement in, int length) throws IOException
    {
        if ( length < 0 ) {
            throw new IOException("AudioCompressedPersistence: negative length");
        }
        final byte[] bytes = new byte[length];
        /// BORROW: label owned by the persistence element `in`; valid until its `endLabel`.
        PersistenceLabel labelRef = in.startLabel(AUDIO_TYPE, "audio");
        try {
            in.readBytes(bytes, 0, length);
        }
        finally {
            in.endLabel(labelRef);
        }
        /// OWN: returned to the caller.
        final AudioCompressed audio = new AudioCompressed(bytes);
        if ( audio.getCompressionFormat() == AudioCompressed.COMPRESSION_UNKNOWN ) {
            throw new IOException("AudioCompressedPersistence: neither Ogg Vorbis nor MP3");
        }
        return audio;
    }
}
