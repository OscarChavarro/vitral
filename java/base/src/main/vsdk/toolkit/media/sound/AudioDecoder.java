package vsdk.toolkit.media.sound;

import java.io.IOException;

/**
A decoder of compressed sounds, which each adapter gives with the library of
its platform (libvorbisfile, the Web Audio API...), so that `base` depends on
none. None is written yet (`doc/audio.md`, section 5).
*/
public interface AudioDecoder
{
    /**
    Whether it decodes a format (`AudioCompressed.COMPRESSION_OGG_VORBIS`...)
    */
    boolean accepts(int compressionFormat);

    /**
    The whole sound, with its samples in memory. Throws IOException when the
    bytes are wrong.
    */
    /// OWN (return): new object; the caller holds it.
    PcmSound decode(AudioCompressed audio) throws IOException;
}
