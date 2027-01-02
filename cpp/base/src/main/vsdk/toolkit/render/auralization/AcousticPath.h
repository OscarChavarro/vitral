#ifndef __ACOUSTIC_PATH__
#define __ACOUSTIC_PATH__

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"

/**
A way of the sound from a source to a receiver: straight parts, from one
point to the next one.
It does not change after it is made.
*/
class AcousticPath final {
  private:
    java::ArrayList<Vector3Dd> points;
    double attenuation;

  public:
    // Only used by ArrayList
    AcousticPath(): attenuation(0) {}
    /**
    @param points the source, where the sound changes of direction, and the receiver
    @param attenuation the factor of the pressure for what it finds in its way. The one of its length is not there
    */
    AcousticPath(const java::ArrayList<Vector3Dd> &points, double attenuation):
        points(points), attenuation(attenuation) {}

    const java::ArrayList<Vector3Dd> &getPoints() const { return points; }
    double getAttenuation() const { return attenuation; }
    /** In meters */
    double getLength() const;
    /** Where the sound goes when it leaves the source: a unit vector, or 0 for a path without length */
    Vector3Dd getDeparture() const;
    /** Where the sound goes when it arrives to the receiver, as `getDeparture` */
    Vector3Dd getArrival() const;
};

#endif
