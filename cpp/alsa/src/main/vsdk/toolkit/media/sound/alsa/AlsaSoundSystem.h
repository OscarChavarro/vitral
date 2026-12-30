#ifndef __VSDK_ALSA_SOUND_SYSTEM__
#define __VSDK_ALSA_SOUND_SYSTEM__

#include <alsa/asoundlib.h>

#include "vsdk/toolkit/media/sound/SoundSystem.h"

/**
The outputs and the inputs of the cards of Linux: `default`, the one that the
user configures, and `hw:CARD=<card>,DEV=<device>` for each one of the hardware. Any
other name of ALSA can also be opened.
*/
class AlsaSoundSystem : public SoundSystem
{
  private:
    static java::ArrayList<SoundDeviceDescription> devicesOf(snd_pcm_stream_t stream);
    /// BORROW: `controlRef`: valid during the call; never deleted here.
    static void addDevicesOfCard(snd_ctl_t *controlRef, snd_pcm_stream_t stream,
                                 java::ArrayList<SoundDeviceDescription> &devices);

  public:
    java::String getName() const override;
    java::ArrayList<SoundDeviceDescription> getOutputs() const override;
    java::ArrayList<SoundDeviceDescription> getInputs() const override;
    /// OWN (return): new object; the caller deletes it.
    SoundDevice *createOutput(const java::String &deviceId) override;
    /// OWN (return): new object; the caller deletes it.
    SoundCaptureDevice *createInput(const java::String &deviceId) override;
};

#endif
