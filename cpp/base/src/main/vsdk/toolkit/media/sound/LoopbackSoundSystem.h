#ifndef __VSDK_LOOPBACK_SOUND_SYSTEM__
#define __VSDK_LOOPBACK_SOUND_SYSTEM__

#include "java/util/ArrayList.txx"
#include "java/util/concurrent/locks/ReentrantLock.h"
#include "vsdk/toolkit/media/sound/SoundSystem.h"

/**
A sound system without hardware: what its output plays arrives at its input after
a known delay and with a known gain, as if a loudspeaker and a microphone were in
the same room. It works at the pace of the clock, so what measures times can be
tested where there is no sound card, against values that are known.

It has one output and one input, both with the id `loopback`, in one channel at
SAMPLE_RATE. The system must live longer than its devices.
*/
class LoopbackSoundSystem : public SoundSystem
{
  public:
    static constexpr int SAMPLE_RATE = 48000;

  private:
    static constexpr double NANOSECONDS_OF_SECOND = 1.0e9;
    /// The frames that are remembered: more than the delay and the buffers
    static constexpr int CABLE_FRAMES = 4 * SAMPLE_RATE;

    class Output;
    class Input;

    long long delay;
    double gain;
    java::ArrayList<short> cable;
    java::ReentrantLock mutex;
    // Protected by the lock
    long long outputStart;
    long long writtenFrames;

    /// BORROW: `samplesRef`: valid during the call; never deleted here.
    void write(const short *samplesRef, int frames);
    void startOutput(long long nanoTime);
    short sampleAt(long long nanoTime);
    static void waitUntil(long long nanoTime);
    static java::ArrayList<SoundDeviceDescription> describe();

  public:
    /**
    @param inDelay nanoseconds from the output to the input, less than two
    seconds
    */
    LoopbackSoundSystem(long long inDelay, double inGain);
    java::String getName() const override;
    java::ArrayList<SoundDeviceDescription> getOutputs() const override;
    java::ArrayList<SoundDeviceDescription> getInputs() const override;
    /// OWN (return): new object; the caller deletes it.
    SoundDevice *createOutput(const java::String &deviceId) override;
    /// OWN (return): new object; the caller deletes it.
    SoundCaptureDevice *createInput(const java::String &deviceId) override;
};

#endif
