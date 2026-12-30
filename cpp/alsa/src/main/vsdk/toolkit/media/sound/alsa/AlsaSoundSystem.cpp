#include "vsdk/toolkit/media/sound/alsa/AlsaSoundCaptureDevice.h"
#include "vsdk/toolkit/media/sound/alsa/AlsaSoundDevice.h"
#include "vsdk/toolkit/media/sound/alsa/AlsaSoundSystem.h"

java::String AlsaSoundSystem::getName() const
{
    return "alsa";
}

void AlsaSoundSystem::addDevicesOfCard(snd_ctl_t *controlRef, snd_pcm_stream_t stream,
                                       java::ArrayList<SoundDeviceDescription> &devices)
{
    snd_ctl_card_info_t *card;
    snd_ctl_card_info_alloca(&card);
    snd_pcm_info_t *pcm;
    snd_pcm_info_alloca(&pcm);
    if (snd_ctl_card_info(controlRef, card) < 0)
    {
        return;
    }
    int device = -1;
    while (snd_ctl_pcm_next_device(controlRef, &device) >= 0 && device >= 0)
    {
        snd_pcm_info_set_device(pcm, static_cast<unsigned int>(device));
        snd_pcm_info_set_subdevice(pcm, 0);
        snd_pcm_info_set_stream(pcm, stream);
        if (snd_ctl_pcm_info(controlRef, pcm) >= 0)
        {
            const java::String id =
                java::String("hw:CARD=") + snd_ctl_card_info_get_id(card) + ",DEV=" + java::String::valueOf(device);
            const java::String name =
                java::String(snd_ctl_card_info_get_name(card)) + ", " + snd_pcm_info_get_name(pcm);
            devices.add(SoundDeviceDescription(id, name));
        }
    }
}

java::ArrayList<SoundDeviceDescription> AlsaSoundSystem::devicesOf(snd_pcm_stream_t stream)
{
    java::ArrayList<SoundDeviceDescription> devices;
    devices.add(SoundDeviceDescription("default", "The device chosen by the user"));
    int card = -1;
    while (snd_card_next(&card) >= 0 && card >= 0)
    {
        const java::String name = java::String("hw:") + java::String::valueOf(card);
        snd_ctl_t *control = nullptr;
        if (snd_ctl_open(&control, name.c_str(), SND_CTL_NONBLOCK) >= 0)
        {
            addDevicesOfCard(control, stream, devices);
            snd_ctl_close(control);
        }
    }
    return devices;
}

java::ArrayList<SoundDeviceDescription> AlsaSoundSystem::getOutputs() const
{
    return devicesOf(SND_PCM_STREAM_PLAYBACK);
}

java::ArrayList<SoundDeviceDescription> AlsaSoundSystem::getInputs() const
{
    return devicesOf(SND_PCM_STREAM_CAPTURE);
}

SoundDevice *AlsaSoundSystem::createOutput(const java::String &deviceId)
{
    return new AlsaSoundDevice(deviceId);
}

SoundCaptureDevice *AlsaSoundSystem::createInput(const java::String &deviceId)
{
    return new AlsaSoundCaptureDevice(deviceId);
}
