#ifndef __ACOUSTIC_RECEIVER_SET__
#define __ACOUSTIC_RECEIVER_SET__

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/acoustics/AcousticReceiver.h"

/**
Receivers that are heard together, each one in a channel: the two ears of a head, or
the microphones of an array.
It does not change after it is made.
*/
class AcousticReceiverSet final {
  private:
    java::String id;
    java::ArrayList<AcousticReceiver> receivers;

  public:
    /** From the middle of a head to each ear, in meters */
    static constexpr double EAR_DISTANCE = 0.0875;

    // Only used by ArrayList
    AcousticReceiverSet() {}
    AcousticReceiverSet(const java::String &id, const java::ArrayList<AcousticReceiver> &receivers):
        id(id), receivers(receivers) {}
    /**
    The left ear and the right one, which look to the sides of the head and are cardioid, as in [FUNK1998]
    @param pose the middle of the ears, and where the head looks to
    */
    static AcousticReceiverSet ofHead(const java::String &id, const AcousticPose &pose);

    const java::String &getId() const { return id; }
    int getReceiverCount() const { return (int)receivers.size(); }
    const AcousticReceiver &getReceiver(int index) const { return receivers.get(index); }
};

#endif
