#include "jackson/databind/ObjectMapper.h"
#include "java/io/IOException.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/io/acoustics/AcousticEnvironmentReader.h"

using jackson::databind::JsonNode;

constexpr int AcousticEnvironmentReader::SCHEMA_VERSION;
constexpr double AcousticEnvironmentReader::PRESSURE_AT_ONE_METER;

AcousticEnvironmentReader::AcousticEnvironmentReader(java::InputStream *inputRef)
{
    jackson::databind::ObjectMapper mapper;
    const JsonNode root = mapper.readTree(inputRef);
    const JsonNode &elements = root.path("elements");
    if ( !elements.isArray() ) {
        throw java::IOException(java::String("It is not an environment. ").concat(mapper.getReadProblem()));
    }
    if ( root.path("schemaVersion").asInt() != SCHEMA_VERSION ) {
        throw java::IOException(java::String::format("The environment is of the version '%s', and not %d",
            root.path("schemaVersion").asText().c_str(), SCHEMA_VERSION));
    }
    java::ArrayList<java::String> inSets;
    for ( long i = 0; i < elements.size(); i++ ) {
        const JsonNode &element = elements.path(i);
        if ( element.path("type").asText().equals("source") ) {
            sources.add(AcousticSource(element.path("id").asText(), readPose(element), DirectivityPattern(),
                PRESSURE_AT_ONE_METER, element.path("sound").asText("")));
        }
        else if ( element.path("type").asText().equals("microphoneSet") ) {
            const bool isHead = element.path("head").isObject();
            java::ArrayList<AcousticReceiver> receivers;
            for ( long j = 0; j < element.path("members").size(); j++ ) {
                const java::String id = element.path("members").path(j).asText();
                inSets.add(id);
                receivers.add(readReceiver(findMicrophone(elements, id), isHead));
            }
            receiverSets.add(AcousticReceiverSet(element.path("id").asText(), receivers));
        }
    }
    for ( long i = 0; i < elements.size(); i++ ) {
        const JsonNode &element = elements.path(i);
        const java::String id = element.path("id").asText();
        if ( element.path("type").asText().equals("microphone") && !inSets.contains(id) ) {
            java::ArrayList<AcousticReceiver> alone;
            alone.add(readReceiver(element, false));
            receiverSets.add(AcousticReceiverSet(id, alone));
        }
    }
}

const JsonNode &
AcousticEnvironmentReader::findMicrophone(const JsonNode &elements, const java::String &id)
{
    for ( long i = 0; i < elements.size(); i++ ) {
        if ( elements.path(i).path("type").asText().equals("microphone") &&
            elements.path(i).path("id").asText().equals(id) ) {
            return elements.path(i);
        }
    }
    throw java::IOException(java::String::format("There is no microphone '%s'", id.c_str()));
}

AcousticReceiver
AcousticEnvironmentReader::readReceiver(const JsonNode &element, bool isEar)
{
    return AcousticReceiver(element.path("id").asText(), readPose(element),
        isEar ? DirectivityPattern::cardioid() : DirectivityPattern());
}

AcousticPose
AcousticEnvironmentReader::readPose(const JsonNode &element)
{
    const char *const names[] = {"x", "y", "z", "yaw", "pitch", "roll"};
    double numbers[6];
    for ( int i = 0; i < 6; i++ ) {
        const JsonNode &number = element.path(i < 3 ? "position" : "orientation").path(names[i]);
        if ( !number.isNumber() ) {
            throw java::IOException(java::String::format("'%s' has no place", element.path("id").asText().c_str()));
        }
        numbers[i] = number.asDouble();
    }
    return AcousticPose(Vector3Dd(numbers[0], numbers[1], numbers[2]), Quaterniond::eulerAnglesRotation(
        java::Math::toRadians(numbers[3]), java::Math::toRadians(numbers[4]), java::Math::toRadians(numbers[5])));
}
