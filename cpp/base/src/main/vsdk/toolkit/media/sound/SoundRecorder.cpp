#include "java/lang/Math.h"
#include "java/lang/System.h"
#include "vsdk/toolkit/media/sound/SoundCaptureDevice.h"
#include "vsdk/toolkit/media/sound/SoundRecorder.h"

constexpr int SoundRecorder::REMEMBERED_BLOCKS;
constexpr double SoundRecorder::SAMPLE_RANGE;

SoundRecorder::SoundRecorder(SoundCaptureDevice *inDevice)
    : device(inDevice), mutex(), samples(), deliveries(), clock(1.0), nextFrame(0), blockCount(0), triggerLevel(0.0),
      isArmed(false), isTriggered(false), trigger()
{
}

SoundRecorder::~SoundRecorder()
{
    close();
    delete device;
}

bool SoundRecorder::open(int sampleRate, int channels, int framesPerPeriod, double seconds)
{
    close();
    mutex.lock();
    // The thread of the device waits here until its real format is known
    const bool isOpen = device->open(sampleRate, channels, framesPerPeriod, this);
    samples.clear();
    deliveries.clear();
    nextFrame = 0;
    blockCount = 0;
    isArmed = false;
    isTriggered = false;
    if (isOpen)
    {
        clock = SoundClock(device->getSampleRate());
        const long size = static_cast<long>(seconds * device->getSampleRate()) + 1;
        for (long i = 0; i < size; i++)
        {
            samples.add(0.0f);
        }
    }
    mutex.unlock();
    return isOpen;
}

void SoundRecorder::close()
{
    device->close();
}

const SoundCaptureDevice *SoundRecorder::getDevice() const
{
    return device;
}

void SoundRecorder::put(float sample)
{
    samples.set(static_cast<long>(nextFrame % samples.size()), sample);
    nextFrame++;
}

void SoundRecorder::take(const short *samplesRef, int frames, long long firstFrame, const SoundTimestamp &captured)
{
    const long long now = java::System::nanoTime();
    const int channels = device->getChannels();
    mutex.lock();
    clock.add(captured);
    if (firstFrame - nextFrame > samples.size())
    {
        nextFrame = firstFrame - samples.size();
    }
    while (nextFrame < firstFrame)
    {
        put(0.0f);
    }
    for (int i = 0; i < frames; i++)
    {
        double sum = 0.0;
        for (int k = 0; k < channels; k++)
        {
            sum += samplesRef[i * channels + k];
        }
        const double value = sum / channels / SAMPLE_RANGE;
        if (isArmed && java::Math::abs(value) >= triggerLevel)
        {
            isArmed = false;
            isTriggered = true;
            trigger = SoundTimestamp(nextFrame, java::System::nanoTime());
        }
        put(static_cast<float>(value));
    }
    const SoundTimestamp delivery(nextFrame, now);
    if (deliveries.size() < REMEMBERED_BLOCKS)
    {
        deliveries.add(delivery);
    }
    else
    {
        deliveries.set(static_cast<long>(blockCount % REMEMBERED_BLOCKS), delivery);
    }
    blockCount++;
    mutex.unlock();
}

long long SoundRecorder::getNextFrame() const
{
    mutex.lock();
    const long long result = nextFrame;
    mutex.unlock();
    return result;
}

bool SoundRecorder::copy(long long firstFrame, long frames, java::ArrayList<float> &result) const
{
    result.clear();
    mutex.lock();
    const bool isKept = firstFrame >= 0 && firstFrame + frames <= nextFrame && nextFrame - firstFrame <= samples.size();
    for (long i = 0; i < frames && isKept; i++)
    {
        result.add(samples.get(static_cast<long>((firstFrame + i) % samples.size())));
    }
    mutex.unlock();
    return isKept;
}

long long SoundRecorder::getNanoTimeOf(double frame) const
{
    mutex.lock();
    const long long result = clock.getNanoTimeOf(frame);
    mutex.unlock();
    return result;
}

double SoundRecorder::getFrameAt(long long nanoTime) const
{
    mutex.lock();
    const double result = clock.getFrameAt(nanoTime);
    mutex.unlock();
    return result;
}

long long SoundRecorder::getDeliveryNanoTimeOf(long long frame) const
{
    mutex.lock();
    long long result = 0;
    const long long oldest = blockCount > REMEMBERED_BLOCKS ? blockCount - REMEMBERED_BLOCKS : 0;
    for (long long i = blockCount - 1; i >= oldest; i--)
    {
        const SoundTimestamp &delivery = deliveries.get(static_cast<long>(i % REMEMBERED_BLOCKS));
        if (delivery.getFramePosition() <= frame)
        {
            break;
        }
        result = delivery.getNanoTime();
    }
    mutex.unlock();
    return result;
}

SoundClock SoundRecorder::getClock() const
{
    mutex.lock();
    const SoundClock result = clock;
    mutex.unlock();
    return result;
}

void SoundRecorder::arm(double level)
{
    mutex.lock();
    triggerLevel = level;
    isTriggered = false;
    isArmed = true;
    mutex.unlock();
}

bool SoundRecorder::getTrigger(SoundTimestamp &found) const
{
    mutex.lock();
    const bool result = isTriggered;
    if (result)
    {
        found = trigger;
    }
    mutex.unlock();
    return result;
}
