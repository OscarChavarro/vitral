#ifndef __ACOUSTIC_SYNTHESIZER__
#define __ACOUSTIC_SYNTHESIZER__

#include "vsdk/toolkit/environment/acoustics/AcousticMedium.h"
#include "vsdk/toolkit/environment/acoustics/AcousticReceiver.h"
#include "vsdk/toolkit/environment/acoustics/AcousticSource.h"
#include "vsdk/toolkit/media/sound/ImpulseResponse.h"
#include "vsdk/toolkit/render/auralization/AcousticPath.h"

/**
What a receiver hears by some paths: an `ImpulseResponse` with a tap for each one. Its gains
are pascals at the receiver for a sample of 1 of the sound of the source, and fall
with the length of the path; its delays are the time of the sound in the air.
Immutable.
*/
class AcousticSynthesizer final {
  private:
    AcousticMedium medium;
    double minimumDistance;

  public:
    /** In meters */
    static constexpr double DEFAULT_MINIMUM_DISTANCE = 0.1;

    /**
    @param minimumDistance in meters: the pressure of a point has no limit near it, so a shorter path is as strong as
    one of this length
    @throws IllegalArgumentException if the distance is not positive
    */
    explicit AcousticSynthesizer(const AcousticMedium &medium, double minimumDistance = DEFAULT_MINIMUM_DISTANCE);

    const AcousticMedium &getMedium() const { return medium; }
    /** Its pressure is not the one of its length */
    bool isTooNear(const AcousticPath &path) const { return path.getLength() < minimumDistance; }
    /** In pascals, for a sample of 1 */
    double getPressureOf(const AcousticPath &path, const AcousticSource &source,
        const AcousticReceiver &receiver) const;
    ImpulseResponse makeResponse(const java::ArrayList<AcousticPath> &paths, const AcousticSource &source,
        const AcousticReceiver &receiver) const;
};

#endif
