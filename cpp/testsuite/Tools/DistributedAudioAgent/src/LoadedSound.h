#ifndef __LOADED_SOUND__
#define __LOADED_SOUND__

#include "java/lang/String.h"
#include "java/util/ArrayList.txx"

class PcmSound;

/**
A sound that a client gave a name, ready to be played: at the sample rate of the
output
*/
class LoadedSound
{
  private:
    java::String name;
    /// OWN: deleted in the destructor.
    PcmSound *sound;

    LoadedSound(const LoadedSound &other);
    LoadedSound &operator=(const LoadedSound &other);

  public:
    /// OWN: `inSound`: ownership passes to this object; deleted in the destructor.
    LoadedSound(const java::String &inName, PcmSound *inSound);
    ~LoadedSound();
    const java::String &getName() const;
    const PcmSound &getSound() const;

    /**
    The mean of its channels, from -1 to 1
    */
    java::ArrayList<float> getMix() const;
    double getPeak() const;

    /**
    The time from its first frame to the first one that reaches a tenth of its
    peak, in nanoseconds: the silence before its attack
    */
    long long getAttackDelay() const;
};

#endif
