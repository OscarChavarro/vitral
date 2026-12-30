#ifndef __VSDK_SOUND_SINK__
#define __VSDK_SOUND_SINK__

class SoundTimestamp;

/**
What takes the samples that a `SoundCaptureDevice` records, the counterpart of
`SoundSource`
*/
class SoundSink
{
  public:
    virtual ~SoundSink();

    /**
    Takes the next frames, of signed samples of 16 bits, one for each channel
    of the device, one after the other. It is called from the thread of the
    device and must not wait: what is recorded meanwhile would be lost.

    `firstFrame` is the place of the first one, counted from the opening of the
    device. It follows the last one of the call before, or is after it when
    frames were lost. `captured` tells when a frame of the stream was recorded.
    */
    /// BORROW: `samplesRef`: valid during the call; never deleted here.
    virtual void take(const short *samplesRef, int frames, long long firstFrame, const SoundTimestamp &captured) = 0;
};

#endif
