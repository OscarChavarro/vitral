#ifndef __VSDK_FAKE_PCM_SOUND_OUTPUT__
#define __VSDK_FAKE_PCM_SOUND_OUTPUT__

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/media/sound/PcmSoundOutput.h"

/**
A `PcmSoundOutput` of the tests, silent, with a clock that the test moves.
*/
class FakePcmSoundOutput : public PcmSoundOutput
{
  private:
    double duration;
    double position;
    BOOLEAN started;
    BOOLEAN broken;
    BOOLEAN disposed;
    int stopCount;

  public:
    explicit FakePcmSoundOutput(double inDuration)
        : duration(inDuration), position(0.0), started(FALSE), broken(FALSE), disposed(FALSE), stopCount(0)
    {
    }

    void advance(double seconds)
    {
        position += seconds;
    }

    void setBroken(BOOLEAN inBroken)
    {
        broken = inBroken;
    }

    BOOLEAN isDisposed() const
    {
        return disposed;
    }

    /// The times it was stopped while it was started
    int getStopCount() const
    {
        return stopCount;
    }

    BOOLEAN start(double seconds)
    {
        position = seconds;
        started = !broken;
        return started;
    }

    void stop()
    {
        if (started)
        {
            stopCount++;
        }
        started = FALSE;
    }

    BOOLEAN isPlaying() const
    {
        return started && position < duration;
    }

    double getPosition() const
    {
        return position;
    }

    void dispose()
    {
        disposed = TRUE;
    }
};

#endif
