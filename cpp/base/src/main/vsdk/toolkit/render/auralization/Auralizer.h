#ifndef __AURALIZER__
#define __AURALIZER__

#include "vsdk/toolkit/environment/acoustics/AcousticReceiver.h"
#include "vsdk/toolkit/environment/acoustics/AcousticSource.h"
#include "vsdk/toolkit/render/auralization/AcousticPath.h"

/**
A method to find how the sound arrives from a source to a receiver. What is heard by those paths
is given by `AcousticSynthesizer`, and does not depend on the method.
*/
class Auralizer {
  public:
    virtual ~Auralizer() {}

    virtual java::ArrayList<AcousticPath> findPaths(const AcousticSource &source,
        const AcousticReceiver &receiver) const = 0;
};

#endif
