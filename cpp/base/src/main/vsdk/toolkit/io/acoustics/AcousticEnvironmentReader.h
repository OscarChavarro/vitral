#ifndef __ACOUSTIC_ENVIRONMENT_READER__
#define __ACOUSTIC_ENVIRONMENT_READER__

#include "jackson/databind/JsonNode.h"
#include "java/io/InputStream.h"
#include "vsdk/toolkit/environment/acoustics/AcousticReceiverSet.h"
#include "vsdk/toolkit/environment/acoustics/AcousticSource.h"

/**
Reader of the sources and the receivers of an `environment.json` of the tool of the interiors. The
building is not read here: its divided space is in `bsp.json` (`AcousticSpaceReader`).

The file does not say how directional or how strong something is. A source is equal in all
directions, and a sample of 1 of its sound is `PRESSURE_AT_ONE_METER`. The ears of a
head are cardioid, and the other microphones are equal in all directions. A
microphone that is in no set is a set of its own.
*/
class AcousticEnvironmentReader final {
  private:
    java::ArrayList<AcousticSource> sources;
    java::ArrayList<AcousticReceiverSet> receiverSets;

    static const jackson::databind::JsonNode &findMicrophone(const jackson::databind::JsonNode &elements,
        const java::String &id);
    static AcousticReceiver readReceiver(const jackson::databind::JsonNode &element, bool isEar);
    static AcousticPose readPose(const jackson::databind::JsonNode &element);

  public:
    /** The version of the file that this reader knows */
    static constexpr int SCHEMA_VERSION = 1;
    /** In pascals: a level of 94 dB when it is the effective pressure */
    static constexpr double PRESSURE_AT_ONE_METER = 1;

    /**
    @param inputRef is not closed
    @throws IOException if the content is not an environment, or is of other version
    */
    /// BORROW: `inputRef`: valid during the call; never deleted here.
    explicit AcousticEnvironmentReader(java::InputStream *inputRef);

    const java::ArrayList<AcousticSource> &getSources() const { return sources; }
    const java::ArrayList<AcousticReceiverSet> &getReceiverSets() const { return receiverSets; }
};

#endif
