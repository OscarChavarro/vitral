#ifndef __VSDK_AUDIO_STREAM_SOURCE__
#define __VSDK_AUDIO_STREAM_SOURCE__

#include "vsdk/toolkit/media/sound/SoundSource.h"

class AudioCompressed;
class AudioStreamDecoder;

/**
A compressed sound that is decoded while it is heard, once: a long one, as a
piece of music, starts at once and its samples are never whole in memory. The
`AudioStreamDecoder` knows its format, so this class is the same for all.

It is a music or an effect of a `SoundMixer`: it gives two channels (a mono
sound is heard at both sides), at the sample rate of `setDeviceRate`. While the
mixer plays it, its other methods are called with the mixer locked.
*/
class AudioStreamSource : public SoundSource
{
  private:
    static constexpr int STEREO = 2;
    static constexpr int BLOCK_FRAMES = 1024;
    static constexpr int BYTES_AT_ONCE = 4096;

    /// OWN: deleted in the destructor.
    AudioStreamDecoder *decoder;
    /// OWN: deleted in the destructor.
    const AudioCompressed *audio;
    /// The bytes that the decoder was given
    long int bytesGiven;
    int sampleRate;
    /// What is decoded and not heard yet, in stereo: from `nextFrame` to `frameCount`
    short block[BLOCK_FRAMES * STEREO];
    int frameCount;
    int nextFrame;
    /// The frame before the next one, for a device of another rate
    short before[STEREO];
    /// Which part of the way from it to the next one, from 0 to 1
    double part;
    /// The frames of the sound for each one of the device
    double step;
    bool playing;
    bool paused;
    bool muted;

    AudioStreamSource(const AudioStreamSource &other);
    AudioStreamSource &operator=(const AudioStreamSource &other);

    int decode();
    /// False at the end of the sound
    bool readBlock();
    bool hasFrame();
    /// BORROW: `samplesRef`: valid during the call; never deleted here.
    int copy(short *samplesRef, int frames);
    /// BORROW: `samplesRef`: valid during the call; never deleted here.
    int interpolate(short *samplesRef, int frames);

  public:
    /**
    Decodes the first frames, so that the format is known. The sound waits for
    `start`.
    */
    /// OWN: `inDecoder`, `inAudio`: ownership passes to this object; deleted in the destructor.
    AudioStreamSource(AudioStreamDecoder *inDecoder, const AudioCompressed *inAudio);
    ~AudioStreamSource() override;

    /**
    The frames of a second of the sound, or 0 when the decoder finds no sound
    in the bytes, and then there is only silence
    */
    int getSampleRate() const;

    /**
    The sample rate of what `fill` gives, the one of the mixer; the one of the
    sound without it
    */
    void setDeviceRate(int deviceRate);
    void start();

    /**
    True from `start` to the end of the sound, also while it is paused. Wrong
    bytes are an end too.
    */
    bool isPlaying() const;

    /**
    A paused sound is silent, and goes on from the same place
    */
    void setPaused(bool inPaused);

    /**
    A muted sound goes on in silence
    */
    void setMuted(bool inMuted);

    /// BORROW: `samplesRef`: valid during the call; never deleted here.
    void fill(short *samplesRef, int frames) override;
};

#endif
