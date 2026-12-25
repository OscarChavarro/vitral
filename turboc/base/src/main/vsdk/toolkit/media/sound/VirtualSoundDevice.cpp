#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/media/sound/VirtualSoundDevice.h"

VirtualSoundDevice::VirtualSoundDevice(SoundMixer &inMixer)
    : mixer(inMixer), sourceRef(NULL), sampleRate(0), framesPerPeriod(0), volume(SoundMixer::MAX_VOLUME)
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

BOOLEAN VirtualSoundDevice::open(long, int channels, int, SoundSource *inSourceRef)
{
    close();
    if (!mixer.isOpen() || channels != SoundMixer::STEREO)
    {
        return FALSE;
    }
    sampleRate = mixer.getSampleRate();
    framesPerPeriod = mixer.getFramesPerPeriod();
    sourceRef = inSourceRef;
    mixer.addEffect(this);
    return TRUE;
}

void VirtualSoundDevice::close()
{
    if (sourceRef != NULL)
    {
        mixer.removeEffect(this);
        sourceRef = NULL;
    }
}

BOOLEAN VirtualSoundDevice::isOpen() const
{
    return sourceRef != NULL;
}

long VirtualSoundDevice::getSampleRate() const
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

BOOLEAN VirtualSoundDevice::isLive() const
{
    return TRUE;
}
