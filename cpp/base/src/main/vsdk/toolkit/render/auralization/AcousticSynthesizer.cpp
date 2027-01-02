#include "java/lang/IllegalArgumentException.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/render/auralization/AcousticSynthesizer.h"

constexpr double AcousticSynthesizer::DEFAULT_MINIMUM_DISTANCE;

static const double NANOSECONDS = 1.0e9;

AcousticSynthesizer::AcousticSynthesizer(const AcousticMedium &medium, double minimumDistance):
    medium(medium), minimumDistance(minimumDistance)
{
    if ( !(minimumDistance > 0) ) {
        throw java::IllegalArgumentException("The minimum distance has to be positive");
    }
}

double
AcousticSynthesizer::getPressureOf(const AcousticPath &path, const AcousticSource &source,
    const AcousticReceiver &receiver) const
{
    const double given = source.getPattern().getGain(source.getPose().getFront().dotProduct(path.getDeparture()));
    // The receiver looks to where the sound comes from
    const double taken = receiver.getPattern().getGain(-receiver.getPose().getFront().dotProduct(path.getArrival()));
    return source.getPressureAtOneMeter()*given*path.getAttenuation()*taken/
        java::Math::max(path.getLength(), minimumDistance);
}

ImpulseResponse
AcousticSynthesizer::makeResponse(const java::ArrayList<AcousticPath> &paths, const AcousticSource &source,
    const AcousticReceiver &receiver) const
{
    ImpulseResponse response;
    for ( int i = 0; i < paths.size(); i++ ) {
        const double delay = paths.get(i).getLength()/medium.getSpeedOfSound()*NANOSECONDS;
        response.addTap((long long)(delay + 0.5), getPressureOf(paths.get(i), source, receiver));
    }
    return response;
}
