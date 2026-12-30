#ifndef __VSDK_SOUND_RECORDER__
#define __VSDK_SOUND_RECORDER__

#include "java/util/ArrayList.txx"
#include "java/util/concurrent/locks/ReentrantLock.h"
#include "vsdk/toolkit/media/sound/SoundClock.h"
#include "vsdk/toolkit/media/sound/SoundSink.h"

class SoundCaptureDevice;

/**
Keeps the last seconds of what a `SoundCaptureDevice` records, as one channel
(the mean of the ones of the device), and knows of each frame when it was
recorded and when the program had it. The frames that were lost are silence.

It can also watch for a loud sound while it records (`arm`), which is the fastest
answer that the program can give.

The thread of the device calls `take`; the other methods may be called from any
thread.
*/
class SoundRecorder : public SoundSink
{
  private:
    static constexpr int REMEMBERED_BLOCKS = 8192;
    static constexpr double SAMPLE_RANGE = 32768.0;

    /// OWN: deleted in the destructor.
    SoundCaptureDevice *device;
    mutable java::ReentrantLock mutex;
    // Protected by the lock
    java::ArrayList<float> samples;
    /// For each one of the last blocks, its end and when the program had it
    java::ArrayList<SoundTimestamp> deliveries;
    SoundClock clock;
    long long nextFrame;
    long long blockCount;
    double triggerLevel;
    bool isArmed;
    bool isTriggered;
    SoundTimestamp trigger;

    void put(float sample);

    SoundRecorder(const SoundRecorder &other);
    SoundRecorder &operator=(const SoundRecorder &other);

  public:
    /// OWN: `inDevice`: ownership passes to this recorder; deleted in the destructor.
    explicit SoundRecorder(SoundCaptureDevice *inDevice);
    ~SoundRecorder() override;

    /**
    Opens the device near a format and keeps its last `seconds`; false when it
    does not open
    */
    bool open(int sampleRate, int channels, int framesPerPeriod, double seconds);
    void close();

    /**
    The device, for its format and its state
    */
    /// BORROW (return): device of this recorder; never deleted by the caller.
    const SoundCaptureDevice *getDevice() const;

    /**
    The place of the next frame that will be recorded
    */
    long long getNextFrame() const;

    /**
    Some frames, from -1 to 1. False when some of them are not recorded yet or
    are no longer kept.
    */
    bool copy(long long firstFrame, long frames, java::ArrayList<float> &result) const;

    /**
    When a frame was recorded, which may be between two; 0 while it is not known
    */
    long long getNanoTimeOf(double frame) const;
    double getFrameAt(long long nanoTime) const;

    /**
    When the program had a frame; 0 when it is not remembered
    */
    long long getDeliveryNanoTimeOf(long long frame) const;

    /**
    A copy of the clock of the card
    */
    SoundClock getClock() const;

    /**
    Watches for the first sample from now whose absolute value reaches a level,
    from 0 to 1
    */
    void arm(double level);

    /**
    The sample found after `arm`: its frame, and the time at which it was found.
    False while there is none.
    */
    bool getTrigger(SoundTimestamp &found) const;

    /// BORROW: `samplesRef`: valid during the call; never deleted here.
    void take(const short *samplesRef, int frames, long long firstFrame, const SoundTimestamp &captured) override;
};

#endif
