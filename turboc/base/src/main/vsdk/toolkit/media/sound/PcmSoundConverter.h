#ifndef __VSDK_PCM_SOUND_CONVERTER__
#define __VSDK_PCM_SOUND_CONVERTER__

#include "vsdk/toolkit/common/VSDK.h"

class PcmSound;

/**
Converts a `PcmSound` to the format that a `SoundDevice` or a `SoundMixer`
takes: 16 bits, and the sample rate and the channels of the device.

- The bits: a sample of 8 or 16 bits is exact.
- The sample rate: each sample is interpolated between the two nearest ones
  of the sound.
- The channels: a mono sound goes to every channel, a mono device has the
  mean of the channels of the sound, and otherwise each channel goes to its
  own, the ones that the sound does not have being silent.

C++ port of Java's `vsdk.toolkit.media.sound.PcmSoundConverter`.
*/
class PcmSoundConverter
{
  private:
    static const double SAMPLE_RANGE;

    static double channelSample(const PcmSound &sound, long frame, long channel, long deviceChannels);

  public:
    /**
    The sample of 16 bits of a channel of a device with some channels, at a
    frame of the sound that may be between two of them; 0 after the end
    */
    static short sampleAt(const PcmSound &sound, double frame, long channel, long deviceChannels);

    /**
    The whole sound in another format, of 16 bits, owned by the caller; without
    samples when a sample rate is not positive
    */
    /// OWN (return): new object; the caller deletes it.
    static PcmSound *convert(const PcmSound &sound, long sampleRate, long channels);
};

#endif
