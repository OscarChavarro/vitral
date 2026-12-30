#ifndef __VSDK_SOUND_TIMESTAMP__
#define __VSDK_SOUND_TIMESTAMP__

/**
A place of a stream of a sound card in the time of the computer: the frame
`framePosition`, counted from the opening of the device, is heard (or was
recorded) at the time `nanoTime` of `java::System::nanoTime`.
*/
class SoundTimestamp
{
  private:
    long long framePosition;
    long long nanoTime;

  public:
    SoundTimestamp();
    SoundTimestamp(long long inFramePosition, long long inNanoTime);
    long long getFramePosition() const;
    long long getNanoTime() const;
};

inline SoundTimestamp::SoundTimestamp() : framePosition(0), nanoTime(0)
{
}

inline SoundTimestamp::SoundTimestamp(long long inFramePosition, long long inNanoTime)
    : framePosition(inFramePosition), nanoTime(inNanoTime)
{
}

inline long long SoundTimestamp::getFramePosition() const
{
    return framePosition;
}

inline long long SoundTimestamp::getNanoTime() const
{
    return nanoTime;
}

#endif
