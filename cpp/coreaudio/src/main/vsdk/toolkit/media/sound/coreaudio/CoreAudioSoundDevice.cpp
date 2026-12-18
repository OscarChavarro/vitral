#include "vsdk/toolkit/media/sound/NativeSoundDevice.h"
#include "vsdk/toolkit/media/sound/SoundSource.h"
#include "vsdk/toolkit/media/sound/coreaudio/CoreAudioSoundDevice.h"

constexpr int CoreAudioSoundDevice::BUFFER_COUNT;

CoreAudioSoundDevice::CoreAudioSoundDevice()
    : queue(nullptr), source(nullptr), running(0), sampleRate(0), channels(0), framesPerPeriod(0)
{
}

CoreAudioSoundDevice::~CoreAudioSoundDevice()
{
    close();
}

bool CoreAudioSoundDevice::open(int inSampleRate, int inChannels, int inFramesPerPeriod, SoundSource *inSource)
{
    close();
    const UInt32 bytesPerFrame = static_cast<UInt32>(inChannels) * static_cast<UInt32>(sizeof(short));
    AudioStreamBasicDescription format = {};
    format.mSampleRate = inSampleRate;
    format.mFormatID = kAudioFormatLinearPCM;
    format.mFormatFlags = kAudioFormatFlagIsSignedInteger | kAudioFormatFlagIsPacked | kAudioFormatFlagsNativeEndian;
    format.mBytesPerPacket = bytesPerFrame;
    format.mFramesPerPacket = 1;
    format.mBytesPerFrame = bytesPerFrame;
    format.mChannelsPerFrame = static_cast<UInt32>(inChannels);
    format.mBitsPerChannel = 16;
    if (AudioQueueNewOutput(&format, bufferPlayed, this, nullptr, nullptr, 0, &queue) != noErr)
    {
        queue = nullptr;
        return false;
    }
    sampleRate = inSampleRate;
    channels = inChannels;
    framesPerPeriod = inFramesPerPeriod;
    source = inSource;
    running.set(1);
    bool ready = true;
    for (int i = 0; i < BUFFER_COUNT && ready; i++)
    {
        AudioQueueBufferRef buffer = nullptr;
        ready = AudioQueueAllocateBuffer(queue, static_cast<UInt32>(framesPerPeriod) * bytesPerFrame, &buffer) ==
                    noErr &&
                enqueue(buffer);
    }
    if (!ready || AudioQueueStart(queue, nullptr) != noErr)
    {
        close();
        return false;
    }
    return true;
}

bool CoreAudioSoundDevice::enqueue(AudioQueueBufferRef buffer)
{
    source->fill(static_cast<short *>(buffer->mAudioData), framesPerPeriod);
    buffer->mAudioDataByteSize = static_cast<UInt32>(framesPerPeriod * channels) * static_cast<UInt32>(sizeof(short));
    return AudioQueueEnqueueBuffer(queue, buffer, 0, nullptr) == noErr;
}

void CoreAudioSoundDevice::bufferPlayed(void *device, AudioQueueRef, AudioQueueBufferRef buffer)
{
    CoreAudioSoundDevice *self = static_cast<CoreAudioSoundDevice *>(device);
    if (self->isOpen() && !self->enqueue(buffer))
    {
        self->running.set(0);
    }
}

// AudioQueueStop and AudioQueueDispose, at once, wait for a callback that runs
void CoreAudioSoundDevice::close()
{
    running.set(0);
    if (queue != nullptr)
    {
        AudioQueueStop(queue, true);
        AudioQueueDispose(queue, true);
        queue = nullptr;
    }
    source = nullptr;
}

bool CoreAudioSoundDevice::isOpen() const
{
    return running.get() != 0;
}

int CoreAudioSoundDevice::getSampleRate() const
{
    return sampleRate;
}

int CoreAudioSoundDevice::getChannels() const
{
    return channels;
}

int CoreAudioSoundDevice::getFramesPerPeriod() const
{
    return framesPerPeriod;
}

SoundDevice *NativeSoundDevice::create()
{
    return new CoreAudioSoundDevice();
}
