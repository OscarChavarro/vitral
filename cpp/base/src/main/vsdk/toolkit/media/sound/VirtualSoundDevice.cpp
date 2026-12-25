#include "vsdk/toolkit/media/sound/VirtualSoundDevice.h"

VirtualSoundDevice::VirtualSoundDevice(SoundMixer &inMixer)
    : mixer(inMixer), sourceRef(nullptr), sampleRate(0), framesPerPeriod(0), volume(SoundMixer::MAX_VOLUME)
{
}

VirtualSoundDevice::~VirtualSoundDevice()
{
    VirtualSoundDevice::close();
}

void VirtualSoundDevice::setVolume(int inVolume)
{
    mixer.lock();
    volume = inVolume;
    mixer.unlock();
}

bool VirtualSoundDevice::open(int, int channels, int, SoundSource *inSourceRef)
{
    close();
    if (!mixer.isOpen() || channels != SoundMixer::STEREO)
    {
        return false;
    }
    sampleRate = mixer.getSampleRate();
    framesPerPeriod = mixer.getFramesPerPeriod();
    sourceRef = inSourceRef;
    mixer.addEffect(this);
    return true;
}

void VirtualSoundDevice::close()
{
    if (sourceRef != nullptr)
    {
        mixer.removeEffect(this);
        sourceRef = nullptr;
    }
}

bool VirtualSoundDevice::isOpen() const
{
    return sourceRef != nullptr;
}

int VirtualSoundDevice::getSampleRate() const
{
    return sampleRate;
}

int VirtualSoundDevice::getChannels() const
{
    return SoundMixer::STEREO;
}

int VirtualSoundDevice::getFramesPerPeriod() const
{
    return framesPerPeriod;
}

void VirtualSoundDevice::fill(short *samplesRef, int frames)
{
    sourceRef->fill(samplesRef, frames);
    SoundMixer::scale(samplesRef, frames * SoundMixer::STEREO, volume);
}

bool VirtualSoundDevice::isLive() const
{
    return true;
}
