#ifndef __VSDK_AUDIO_STREAM_DECODER__
#define __VSDK_AUDIO_STREAM_DECODER__

/**
A decoder of a compressed sound that is heard while it is decoded, such as the
music of a game: it takes the bytes little by little and gives the samples that
they have. An `AudioDecoder` decodes a whole sound at once. `AudioStreamSource`
plays it in a `SoundMixer`.

Each adapter gives it with the library of its platform, so that `base` depends
on none.
*/
class AudioStreamDecoder
{
  public:
    virtual ~AudioStreamDecoder();

    /**
    Gives the next bytes of the sound. They are copied.
    */
    /// BORROW: `bytesRef`: valid during the call; never deleted here.
    virtual void feed(const unsigned char *bytesRef, int count) = 0;

    /**
    Writes the next frames, of signed samples of 16 bits, one for each channel,
    and gives how many they are: 0 when more bytes are needed. Throws
    java::IOException when the bytes are wrong.
    */
    /// BORROW: `samplesRef`: valid during the call; never deleted here.
    virtual int read(short *samplesRef, int maximumFrames) = 0;

    /**
    Frames per second, 0 until the first ones are read
    */
    virtual int getSampleRate() const = 0;

    /**
    0 until the first frames are read
    */
    virtual int getChannels() const = 0;

    /**
    Forgets the bytes that it was given, to start with another sound
    */
    virtual void reset() = 0;
};

#endif
