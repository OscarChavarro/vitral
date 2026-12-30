#include "java/lang/Math.h"
#include "java/lang/System.h"
#include "java/lang/Thread.h"
#include "vsdk/toolkit/media/sound/BlockingSoundCaptureDevice.h"
#include "vsdk/toolkit/media/sound/BlockingSoundDevice.h"
#include "vsdk/toolkit/media/sound/LoopbackSoundSystem.h"

constexpr int LoopbackSoundSystem::SAMPLE_RATE;
constexpr double LoopbackSoundSystem::NANOSECONDS_OF_SECOND;
constexpr int LoopbackSoundSystem::CABLE_FRAMES;

/**
The output: its line takes frames until its buffer is full, and hears them at
the pace of the clock
*/
class LoopbackSoundSystem::Output : public BlockingSoundDevice
{
  private:
    /// BORROW: system that made this device; must outlive this object; never deleted here.
    LoopbackSoundSystem &system;
    long long start;
    long long framesWritten;

    long long nanoTimeOf(long long frame) const
    {
        return start + static_cast<long long>(static_cast<double>(frame) * NANOSECONDS_OF_SECOND / SAMPLE_RATE);
    }

  protected:
    bool openLine(int, int, int nearFramesPerPeriod) override
    {
        setFormat(SAMPLE_RATE, 1, nearFramesPerPeriod);
        framesWritten = 0;
        start = java::System::nanoTime();
        system.startOutput(start);
        return true;
    }

    bool writeToLine(const short *samplesRef, int frames) override
    {
        const long long buffer = static_cast<long long>(BUFFERED_PERIODS) * getFramesPerPeriod();
        waitUntil(nanoTimeOf(framesWritten + frames - buffer));
        system.write(samplesRef, frames);
        framesWritten += frames;
        return true;
    }

    bool readLineTime(long long &nanoTime) override
    {
        nanoTime = nanoTimeOf(framesWritten);
        return true;
    }

    void closeLine() override
    {
    }

  public:
    explicit Output(LoopbackSoundSystem &inSystem) : system(inSystem), start(0), framesWritten(0)
    {
    }

    ~Output() override
    {
        close();
    }
};

class LoopbackSoundSystem::Input : public BlockingSoundCaptureDevice
{
  private:
    /// BORROW: system that made this device; must outlive this object; never deleted here.
    LoopbackSoundSystem &system;
    long long start;

    long long nanoTimeOf(long long frame) const
    {
        return start + static_cast<long long>(static_cast<double>(frame) * NANOSECONDS_OF_SECOND / SAMPLE_RATE);
    }

  protected:
    bool openLine(int, int, int nearFramesPerPeriod) override
    {
        setFormat(SAMPLE_RATE, 1, nearFramesPerPeriod);
        start = java::System::nanoTime();
        return true;
    }

    int readFromLine(short *samplesRef, int frames, long long &nextFrame, SoundTimestamp &captured) override
    {
        waitUntil(nanoTimeOf(nextFrame + frames));
        for (int i = 0; i < frames; i++)
        {
            samplesRef[i] = system.sampleAt(nanoTimeOf(nextFrame + i));
        }
        captured = SoundTimestamp(nextFrame, nanoTimeOf(nextFrame));
        return frames;
    }

    void closeLine() override
    {
    }

  public:
    explicit Input(LoopbackSoundSystem &inSystem) : system(inSystem), start(0)
    {
    }

    ~Input() override
    {
        close();
    }
};

LoopbackSoundSystem::LoopbackSoundSystem(long long inDelay, double inGain)
    : delay(inDelay), gain(inGain), cable(), mutex(), outputStart(0), writtenFrames(0)
{
    for (int i = 0; i < CABLE_FRAMES; i++)
    {
        cable.add(0);
    }
}

java::String LoopbackSoundSystem::getName() const
{
    return "loopback";
}

java::ArrayList<SoundDeviceDescription> LoopbackSoundSystem::describe()
{
    java::ArrayList<SoundDeviceDescription> devices;
    devices.add(SoundDeviceDescription("loopback", "What the output plays, heard by the input"));
    return devices;
}

java::ArrayList<SoundDeviceDescription> LoopbackSoundSystem::getOutputs() const
{
    return describe();
}

java::ArrayList<SoundDeviceDescription> LoopbackSoundSystem::getInputs() const
{
    return describe();
}

SoundDevice *LoopbackSoundSystem::createOutput(const java::String &)
{
    return new Output(*this);
}

SoundCaptureDevice *LoopbackSoundSystem::createInput(const java::String &)
{
    return new Input(*this);
}

void LoopbackSoundSystem::waitUntil(long long nanoTime)
{
    const long long wait = nanoTime - java::System::nanoTime();
    if (wait > 0)
    {
        java::Thread::sleep(wait / 1000000, static_cast<int>(wait % 1000000));
    }
}

void LoopbackSoundSystem::startOutput(long long nanoTime)
{
    mutex.lock();
    outputStart = nanoTime;
    writtenFrames = 0;
    mutex.unlock();
}

void LoopbackSoundSystem::write(const short *samplesRef, int frames)
{
    mutex.lock();
    for (int i = 0; i < frames; i++)
    {
        cable.set(static_cast<long>(writtenFrames % CABLE_FRAMES), samplesRef[i]);
        writtenFrames++;
    }
    mutex.unlock();
}

// Between two frames it is interpolated: both devices have the same rate, but
// they do not start at the same time
short LoopbackSoundSystem::sampleAt(long long nanoTime)
{
    mutex.lock();
    const double place = static_cast<double>(nanoTime - delay - outputStart) * SAMPLE_RATE / NANOSECONDS_OF_SECOND;
    const long long before = static_cast<long long>(java::Math::floor(place));
    double value = 0.0;
    for (int i = 0; i < 2; i++)
    {
        const long long frame = before + i;
        if (frame >= 0 && frame < writtenFrames && frame >= writtenFrames - CABLE_FRAMES)
        {
            const double weight = 1.0 - java::Math::abs(place - static_cast<double>(frame));
            value += weight * cable.get(static_cast<long>(frame % CABLE_FRAMES));
        }
    }
    mutex.unlock();
    return static_cast<short>(java::Math::floor(value * gain + 0.5));
}
