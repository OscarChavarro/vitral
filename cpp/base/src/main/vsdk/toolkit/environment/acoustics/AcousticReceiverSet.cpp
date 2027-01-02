//= References:                                                             =
//= [FUNK1998] Funkhouser, T.; Carlbom, I.; Elko, G.; Pingali, G.;        =
//=          Sondhi, M.; West, J. "A Beam Tracing Approach to Acoustic    =
//=          Modeling for Interactive Virtual Environments", SIGGRAPH     =
//=          1998.                                                        =

#include "java/lang/Math.h"
#include "vsdk/toolkit/environment/acoustics/AcousticReceiverSet.h"

constexpr double AcousticReceiverSet::EAR_DISTANCE;

AcousticReceiverSet
AcousticReceiverSet::ofHead(const java::String &id, const AcousticPose &pose)
{
    java::ArrayList<AcousticReceiver> ears;
    for ( int side = 1; side >= -1; side -= 2 ) {
        const Quaterniond turn = Quaterniond::axisRotation(side*java::Math::PI/2, Vector3Dd(0, 0, 1));
        const Quaterniond orientation = pose.getOrientation().multiply(turn);
        const Vector3Dd place = pose.getPosition().add(
            orientation.rotate(Vector3Dd(1, 0, 0)).multiply(EAR_DISTANCE));
        ears.add(AcousticReceiver(id.concat(side > 0 ? "-left" : "-right"), AcousticPose(place, orientation),
            DirectivityPattern::cardioid()));
    }
    return AcousticReceiverSet(id, ears);
}
