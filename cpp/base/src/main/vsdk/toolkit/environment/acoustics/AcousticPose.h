#ifndef __ACOUSTIC_POSE__
#define __ACOUSTIC_POSE__

#include "vsdk/toolkit/mathCore/linealAlgebra/Quaterniond.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"

/**
Where something that makes or hears a sound is, in meters, and where it looks
to. Without a turn, its front is +X and +Z is up.
Immutable.
*/
class AcousticPose final {
  private:
    Vector3Dd position;
    Quaterniond orientation;

  public:
    AcousticPose(): orientation(Vector3Dd(), 1) {}
    /** @param orientation a unit quaternion */
    AcousticPose(const Vector3Dd &position, const Quaterniond &orientation):
        position(position), orientation(orientation) {}

    const Vector3Dd &getPosition() const { return position; }
    const Quaterniond &getOrientation() const { return orientation; }
    /** A unit vector */
    Vector3Dd getFront() const { return orientation.rotate(Vector3Dd(1, 0, 0)); }
};

#endif
