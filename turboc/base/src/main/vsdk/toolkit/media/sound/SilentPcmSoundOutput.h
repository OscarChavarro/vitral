#ifndef __VSDK_SILENT_PCM_OUTPUT__
#define __VSDK_SILENT_PCM_OUTPUT__

#include "vsdk/toolkit/media/sound/PcmSoundOutput.h"

/**
A `PcmSoundOutput` that plays a sound in silence, with the clock of the
system: this port has no audio devices yet, and the player of a sound moves as
if it was heard.
*/
class SilentPcmSoundOutput : public PcmSoundOutput
{
  private:
    double duration;
    BOOLEAN started;
    /// Where the sound was when it started, and the time then, in seconds
    double firstPosition;
    double startTime;

  protected:
    /**
    The clock, in seconds
    */
    virtual double now() const;

  public:
    /**
    The length of the sound, in seconds
    */
    explicit SilentPcmSoundOutput(double inDuration);

    virtual BOOLEAN start(double seconds);
    virtual void stop();
    virtual BOOLEAN isPlaying() const;
    virtual double getPosition() const;
    virtual void dispose();
};

#endif
