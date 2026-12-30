#ifndef __VSDK_BLOCKING_SOUND_CAPTURE_DEVICE__
#define __VSDK_BLOCKING_SOUND_CAPTURE_DEVICE__

#include "java/lang/Runnable.h"
#include "java/util/ArrayList.txx"
#include "java/util/concurrent/atomic/AtomicLong.h"
#include "vsdk/toolkit/media/sound/SoundCaptureDevice.h"
#include "vsdk/toolkit/media/sound/SoundTimestamp.h"

namespace java
{
class Thread;
}

/**
A `SoundCaptureDevice` over a platform that gives the samples with a call that
waits until there are some (`snd_pcm_readi` of ALSA): a thread reads each period
and gives it to the sink. The adapter only opens the line, reads a period and
closes the line, and calls `close` in its destructor, while its methods can
still be called.
*/
class BlockingSoundCaptureDevice : public SoundCaptureDevice, public java::Runnable
{
  public:
    /// The periods that the buffer of the platform holds
    static constexpr int BUFFERED_PERIODS = 8;

  private:
    int sampleRate;
    int channels;
    int framesPerPeriod;
    java::ArrayList<short> period;
    /// BORROW: sink of the caller; must live until `close`; null when closed; never deleted here.
    SoundSink *sinkRef;
    /// 1 while the thread must go on
    java::AtomicLong running;
    java::AtomicLong lostFrameCount;
    /// OWN: joined and deleted in `close`, which each subclass calls in its destructor.
    java::Thread *thread;

    BlockingSoundCaptureDevice(const BlockingSoundCaptureDevice &other);
    BlockingSoundCaptureDevice &operator=(const BlockingSoundCaptureDevice &other);

  protected:
    BlockingSoundCaptureDevice();

    /**
    Opens the line near a format, with a buffer of BUFFERED_PERIODS periods,
    and tells the one it has with `setFormat`. False when it can not.
    */
    virtual bool openLine(int nearSampleRate, int nearChannels, int nearFramesPerPeriod) = 0;

    /**
    Reads frames of the line, waiting until there are some; it gives up when
    `isOpen` is false. It gives how many it read, or a negative number when the
    line failed and can not go on.

    `nextFrame` is the place of the next frame of the line: the method adds to it
    the ones that were lost before the ones that it reads. `captured` is when a
    frame of the line was recorded.
    */
    /// BORROW: `samplesRef`: valid during the call; never deleted here.
    virtual int readFromLine(short *samplesRef, int frames, long long &nextFrame, SoundTimestamp &captured) = 0;
    virtual void closeLine() = 0;
    void setFormat(int inSampleRate, int inChannels, int inFramesPerPeriod);

  public:
    ~BlockingSoundCaptureDevice() override;

    /// BORROW: `inSinkRef`: sink of the caller; must live until `close`; never deleted here.
    bool open(int inSampleRate, int inChannels, int inFramesPerPeriod, SoundSink *inSinkRef) override;
    void close() override;
    bool isOpen() const override;
    int getSampleRate() const override;
    int getChannels() const override;
    int getFramesPerPeriod() const override;
    long long getLostFrameCount() const override;

    /**
    The loop of the thread, at the pace of `readFromLine`
    */
    void run() override;
};

#endif
