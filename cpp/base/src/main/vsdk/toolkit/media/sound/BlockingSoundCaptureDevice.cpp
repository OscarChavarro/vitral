#include "java/lang/Thread.h"
#include "vsdk/toolkit/media/sound/BlockingSoundCaptureDevice.h"
#include "vsdk/toolkit/media/sound/SoundSink.h"

constexpr int BlockingSoundCaptureDevice::BUFFERED_PERIODS;

BlockingSoundCaptureDevice::BlockingSoundCaptureDevice()
    : sampleRate(0), channels(0), framesPerPeriod(0), period(), sinkRef(nullptr), running(0), lostFrameCount(0),
      thread(nullptr)
{
}

BlockingSoundCaptureDevice::~BlockingSoundCaptureDevice()
{
}

void BlockingSoundCaptureDevice::setFormat(int inSampleRate, int inChannels, int inFramesPerPeriod)
{
    sampleRate = inSampleRate;
    channels = inChannels;
    framesPerPeriod = inFramesPerPeriod;
}

bool BlockingSoundCaptureDevice::open(int inSampleRate, int inChannels, int inFramesPerPeriod, SoundSink *inSinkRef)
{
    close();
    if (!openLine(inSampleRate, inChannels, inFramesPerPeriod))
    {
        return false;
    }
    period.clear();
    for (int i = 0; i < framesPerPeriod * channels; i++)
    {
        period.add(0);
    }
    sinkRef = inSinkRef;
    lostFrameCount.set(0);
    running.set(1);
    thread = new java::Thread(this);
    thread->setName("SoundCapture");
    thread->start();
    return true;
}

void BlockingSoundCaptureDevice::close()
{
    if (thread == nullptr)
    {
        return;
    }
    running.set(0);
    thread->join();
    delete thread;
    thread = nullptr;
    closeLine();
    sinkRef = nullptr;
}

bool BlockingSoundCaptureDevice::isOpen() const
{
    return running.get() != 0;
}

int BlockingSoundCaptureDevice::getSampleRate() const
{
    return sampleRate;
}

int BlockingSoundCaptureDevice::getChannels() const
{
    return channels;
}

int BlockingSoundCaptureDevice::getFramesPerPeriod() const
{
    return framesPerPeriod;
}

long long BlockingSoundCaptureDevice::getLostFrameCount() const
{
    return lostFrameCount.get();
}

void BlockingSoundCaptureDevice::run()
{
    long long nextFrame = 0;
    while (isOpen())
    {
        const long long expected = nextFrame;
        SoundTimestamp captured;
        const int frames = readFromLine(&period.get(0), framesPerPeriod, nextFrame, captured);
        if (frames < 0)
        {
            running.set(0);
        }
        else if (frames > 0)
        {
            lostFrameCount.addAndGet(nextFrame - expected);
            sinkRef->take(&period.get(0), frames, nextFrame, captured);
            nextFrame += frames;
        }
    }
}
