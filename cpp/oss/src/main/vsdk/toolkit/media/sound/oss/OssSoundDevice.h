#ifndef __VSDK_OSS_SOUND_DEVICE__
#define __VSDK_OSS_SOUND_DEVICE__

#include "java/lang/String.h"
#include "vsdk/toolkit/media/sound/BlockingSoundDevice.h"

/**
The sound card through OSS, the file `/dev/dsp` of the BSDs, of the old Linux
and of the minimalistic kernel of Vitral. It needs no library: only the calls
of files of the system and `<sys/soundcard.h>`.
*/
class OssSoundDevice : public BlockingSoundDevice
{
  private:
    static constexpr int BYTES_OF_SAMPLE = 2;
    static constexpr int STEREO = 2;
    /// How often a wait for room looks whether the device was closed
    static constexpr int WAIT_MILLISECONDS = 20;

    java::String deviceName;
    int descriptor;

    bool configure(int nearSampleRate, int nearChannels, int nearFramesPerPeriod);

  protected:
    bool openLine(int nearSampleRate, int nearChannels, int nearFramesPerPeriod) override;
    bool writeToLine(const short *samples, int frames) override;
    void closeLine() override;

  public:
    /**
    The device of the environment variable AUDIODEV, or `/dev/dsp` without it
    */
    OssSoundDevice();

    /**
    A device by the name of its file
    */
    explicit OssSoundDevice(const java::String &inDeviceName);
    ~OssSoundDevice() override;
};

#endif
