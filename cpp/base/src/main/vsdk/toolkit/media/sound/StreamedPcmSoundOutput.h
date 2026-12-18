#ifndef __VSDK_STREAMED_PCM_SOUND_OUTPUT__
#define __VSDK_STREAMED_PCM_SOUND_OUTPUT__

#include "java/util/concurrent/atomic/AtomicLong.h"
#include "vsdk/toolkit/media/sound/PcmSoundOutput.h"
#include "vsdk/toolkit/media/sound/SoundSource.h"

class PcmSound;
class SoundDevice;

/**
Plays one `PcmSound` on a `SoundDevice`: the device is opened near the format
of the sound when it starts, and asks this source for the samples, which are
converted to the real format of the device.

- The bits: the device takes 16 bits; a sample of 8 or 16 bits is exact.
- The sample rate: when the device has another one, each sample is
  interpolated between the two nearest ones of the sound.
- The channels: a mono sound goes to every channel of the device, a mono
  device has the mean of the channels of the sound, and otherwise each channel
  goes to its own, the ones that the sound does not have being silent.

After the sound there is silence, until the device is closed with `stop`: it
is heard whole because it ends PERIODS_OF_SILENCE periods after its last
sample, when the buffers between the device and the speakers have played it.

The sound and the device are not owned: they must live as long as the output,
which closes the device when it is destroyed.
*/
class StreamedPcmSoundOutput : public PcmSoundOutput, public SoundSource
{
  public:
    /// The periods of a second: how often the device asks for samples
    static constexpr int PERIODS_PER_SECOND = 50;
    /// The periods given to the device that are not heard yet
    static constexpr int PERIODS_AHEAD = 2;
    /// The periods of silence after the sound, before it ends
    static constexpr int PERIODS_OF_SILENCE = 5;

  private:
    static constexpr double SAMPLE_RANGE = 32768.0;

    const PcmSound &sound;
    SoundDevice &device;
    bool started;
    /// Where it started, in frames of the sound
    double firstFrame;
    /// The frames of the device given to it since it started
    java::AtomicLong framesGiven;

    static short toInt16(double value);

    /**
    The sample of a channel of the device at a frame of the sound, maybe
    between two of them; 0 after the end
    */
    double sampleAt(double frame, int channel, int deviceChannels) const;
    double channelSample(int frame, int channel, int deviceChannels) const;

    StreamedPcmSoundOutput(const StreamedPcmSoundOutput &other);
    StreamedPcmSoundOutput &operator=(const StreamedPcmSoundOutput &other);

  public:
    StreamedPcmSoundOutput(const PcmSound &inSound, SoundDevice &inDevice);
    ~StreamedPcmSoundOutput() override;

    bool start(double seconds) override;
    void stop() override;
    bool isPlaying() const override;
    double getPosition() const override;
    void dispose() override;
    void fill(short *samples, int frames) override;
};

#endif
