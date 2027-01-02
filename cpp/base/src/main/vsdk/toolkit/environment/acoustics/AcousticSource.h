#ifndef __ACOUSTIC_SOURCE__
#define __ACOUSTIC_SOURCE__

#include "java/lang/String.h"
#include "vsdk/toolkit/environment/acoustics/AcousticPose.h"
#include "vsdk/toolkit/environment/acoustics/DirectivityPattern.h"

/**
A point that gives sound.
Immutable.
*/
class AcousticSource final {
  private:
    java::String id;
    AcousticPose pose;
    DirectivityPattern pattern;
    double pressureAtOneMeter;
    java::String sound;

  public:
    // Only used by ArrayList
    AcousticSource(): pressureAtOneMeter(0) {}
    /**
    @param pressureAtOneMeter in pascals, at the front: the one that a sample of 1 of its sound gives
    @param sound name of the file of its sound, recorded without echoes; empty without a file
    */
    AcousticSource(const java::String &id, const AcousticPose &pose, const DirectivityPattern &pattern,
        double pressureAtOneMeter, const java::String &sound):
        id(id), pose(pose), pattern(pattern), pressureAtOneMeter(pressureAtOneMeter), sound(sound) {}

    const java::String &getId() const { return id; }
    const AcousticPose &getPose() const { return pose; }
    const DirectivityPattern &getPattern() const { return pattern; }
    double getPressureAtOneMeter() const { return pressureAtOneMeter; }
    const java::String &getSound() const { return sound; }
};

#endif
