#ifndef __VSDK_CORE_AUDIO_SOUND_DEVICE__
#define __VSDK_CORE_AUDIO_SOUND_DEVICE__

#include <AudioToolbox/AudioToolbox.h>

#include "java/util/concurrent/atomic/AtomicLong.h"
#include "vsdk/toolkit/media/sound/SoundDevice.h"

/**
The sound card of macOS through Core Audio: an `AudioQueue` of AudioToolbox,
which converts the format of the source to the one of the card and asks for
each buffer, of one period, from a thread of its own. A `SoundDevice` as such,
without the thread of `BlockingSoundDevice`.
*/
class CoreAudioSoundDevice : public SoundDevice
{
  private:
    static constexpr int BUFFER_COUNT = 3;

    AudioQueueRef queue;
    SoundSource *source;
    /// 1 while the source is asked
    java::AtomicLong running;
    int sampleRate;
    int channels;
    int framesPerPeriod;

    /**
    Fills a buffer from the source and gives it to the queue; false when the
    queue does not take it
    */
    bool enqueue(AudioQueueBufferRef buffer);
    static void bufferPlayed(void *device, AudioQueueRef queue, AudioQueueBufferRef buffer);

    CoreAudioSoundDevice(const CoreAudioSoundDevice &other);
    CoreAudioSoundDevice &operator=(const CoreAudioSoundDevice &other);

  public:
    CoreAudioSoundDevice();
    ~CoreAudioSoundDevice() override;

    bool open(int inSampleRate, int inChannels, int inFramesPerPeriod, SoundSource *inSource) override;
    void close() override;
    bool isOpen() const override;
    int getSampleRate() const override;
    int getChannels() const override;
    int getFramesPerPeriod() const override;
};

#endif
