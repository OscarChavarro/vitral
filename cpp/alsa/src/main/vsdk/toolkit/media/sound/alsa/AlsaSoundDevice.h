#ifndef __VSDK_ALSA_SOUND_DEVICE__
#define __VSDK_ALSA_SOUND_DEVICE__

#include <alsa/asoundlib.h>

#include "java/lang/String.h"
#include "vsdk/toolkit/media/sound/BlockingSoundDevice.h"

/**
The sound card of Linux through ALSA (libasound). The device `default` is the
one that the user configures: the sound server of the desktop (PulseAudio or
PipeWire) when it runs, or else the card. `hw:CARD=<card>,DEV=<device>` is the card
itself, without a server between them: the shortest delay and the best times,
while no other program uses it.
*/
class AlsaSoundDevice : public BlockingSoundDevice
{
  private:
    java::String deviceName;
    snd_pcm_t *handle;

    bool setHardwareParameters(int nearSampleRate, int nearChannels, int nearFramesPerPeriod);
    bool setSoftwareParameters();
    static void ignoreMessage(const char *file, int line, const char *function, int error, const char *format, ...);

  protected:
    bool openLine(int nearSampleRate, int nearChannels, int nearFramesPerPeriod) override;
    bool writeToLine(const short *samples, int frames) override;
    bool readLineTime(long long &nanoTime) override;
    void closeLine() override;
    bool waitsWhenFull() const override;

  public:
    /**
    The device of the environment variable AUDIODEV, or `default` without it
    */
    AlsaSoundDevice();

    /**
    A device by its name in ALSA: `default`, `hw:0,0`, `null`...
    */
    explicit AlsaSoundDevice(const java::String &inDeviceName);
    ~AlsaSoundDevice() override;
};

#endif
