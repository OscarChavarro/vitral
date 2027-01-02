#ifndef __ACOUSTIC_RECEIVER__
#define __ACOUSTIC_RECEIVER__

#include "java/lang/String.h"
#include "vsdk/toolkit/environment/acoustics/AcousticPose.h"
#include "vsdk/toolkit/environment/acoustics/DirectivityPattern.h"

/**
A point that hears: a virtual microphone, or an ear.
Immutable.
*/
class AcousticReceiver final {
  private:
    java::String id;
    AcousticPose pose;
    DirectivityPattern pattern;

  public:
    // Only used by ArrayList
    AcousticReceiver() {}
    AcousticReceiver(const java::String &id, const AcousticPose &pose, const DirectivityPattern &pattern):
        id(id), pose(pose), pattern(pattern) {}

    const java::String &getId() const { return id; }
    const AcousticPose &getPose() const { return pose; }
    const DirectivityPattern &getPattern() const { return pattern; }
};

#endif
