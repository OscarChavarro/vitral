#ifndef __VSDK_BLOCKING_SOUND_DEVICE__
#define __VSDK_BLOCKING_SOUND_DEVICE__

#include "java/lang/Runnable.h"
#include "java/util/ArrayList.txx"
#include "java/util/concurrent/atomic/AtomicLong.h"
#include "java/util/concurrent/locks/ReentrantLock.h"
#include "vsdk/toolkit/media/sound/SoundDevice.h"
#include "vsdk/toolkit/media/sound/SoundTimestamp.h"

namespace java
{
class Thread;
}

/**
A `SoundDevice` over a platform that takes the samples with a call that waits
while its buffer is full (`snd_pcm_writei` of ALSA): a thread asks the source
for each period and writes it. The adapter only opens the line, writes a
period and closes the line, and calls `close` in its destructor, while its
methods can still be called.
*/
class BlockingSoundDevice : public SoundDevice, public java::Runnable
{
  public:
    /// The periods that the buffer of the platform holds
    static constexpr int BUFFERED_PERIODS = 2;

  private:
    static constexpr long long NANOSECONDS = 1000000000LL;
    static constexpr long long NANOSECONDS_OF_MILLISECOND = 1000000LL;
    static constexpr long long MOST_NANOSECONDS_AHEAD = NANOSECONDS;

    int sampleRate;
    int channels;
    int framesPerPeriod;
    java::ArrayList<short> period;
    /// BORROW: source of the caller; must live until `close`; null when closed; never deleted here.
    SoundSource *sourceRef;
    /// 1 while the thread must go on
    java::AtomicLong running;
    java::AtomicLong underrunCount;
    mutable java::ReentrantLock timestampLock;
    // Protected by the lock
    SoundTimestamp lastTimestamp;
    bool hasTimestamp;
    /// OWN: joined and deleted in `close`, which each subclass calls in its destructor.
    java::Thread *thread;

    BlockingSoundDevice(const BlockingSoundDevice &other);
    BlockingSoundDevice &operator=(const BlockingSoundDevice &other);

  protected:
    BlockingSoundDevice();

    /**
    Opens the line near a format, with a buffer of BUFFERED_PERIODS periods,
    and tells the one it has with `setFormat`. False when it can not.
    */
    virtual bool openLine(int nearSampleRate, int nearChannels, int nearFramesPerPeriod) = 0;

    /**
    Writes frames to the line, waiting while its buffer is full; it gives up
    when `isOpen` is false. False when the line failed and can not go on.
    */
    /// BORROW: `samplesRef`: valid during the call; never deleted here.
    virtual bool writeToLine(const short *samplesRef, int frames) = 0;

    virtual void closeLine() = 0;

    /**
    False for a line that takes the samples without ever waiting, as the null
    device of ALSA: the thread keeps the pace of the clock by itself
    */
    virtual bool waitsWhenFull() const;

    /**
    When the frame `framesWritten`, the next one to write, will be heard. It is
    asked after each period, in the thread of the device. False, as here, when
    the platform does not tell.
    */
    virtual bool readLineTime(long long &nanoTime);

    /**
    For `writeToLine`: the line was left without samples
    */
    void countUnderrun();

    void setFormat(int inSampleRate, int inChannels, int inFramesPerPeriod);

  public:
    ~BlockingSoundDevice() override;

    /// BORROW: `inSourceRef`: source of the caller; must live until `close`; never deleted here.
    bool open(int inSampleRate, int inChannels, int inFramesPerPeriod, SoundSource *inSourceRef) override;
    void close() override;
    bool isOpen() const override;
    int getSampleRate() const override;
    int getChannels() const override;
    int getFramesPerPeriod() const override;
    bool getTimestamp(SoundTimestamp &timestamp) const override;
    long long getUnderrunCount() const override;

    /**
    The loop of the thread. The pace is the one of `writeToLine`, which waits
    while the line is full: the line may take much more than its buffer when it
    starts, as the sound servers do, and it must be given without a pause. The
    thread sleeps when it is ahead of the clock by more than the buffer and
    MOST_NANOSECONDS_AHEAD, or only the buffer when the line does not wait or
    the source is live: what a sound server takes before it waits is then heard
    later.
    */
    void run() override;
};

#endif
