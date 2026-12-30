#include "AudioAgentCommands.h"

#include "jackson/databind/ObjectMapper.h"
#include "jackson/databind/ObjectWriter.h"
#include "java/lang/IllegalArgumentException.h"
#include "java/lang/Math.h"
#include "java/lang/System.h"
#include "java/lang/Throwable.h"
#include "vsdk/toolkit/media/sound/ImpulseResponse.h"
#include "vsdk/toolkit/media/sound/ScheduledSoundMixer.h"

using jackson::databind::JsonNode;

static const int LARGEST_PERIOD = 1 << 16;
static const int LARGEST_RATE = 768000;
static const int MOST_CHANNELS = 64;
static const int MOST_REPETITIONS = 1000;
static const int MOST_ARRIVALS = 32;
static const int MOST_TAPS = 4096;
static const long long LONGEST_DELAY = 10000000000LL;

/// A whole number of a message in a range
static long long
numberOf(const JsonNode &message, const char *nameRef, long long absent, long long minimum, long long maximum)
{
    const double value = message.path(nameRef).asDouble(static_cast<double>(absent));
    if (!(value >= static_cast<double>(minimum) && value <= static_cast<double>(maximum)))
    {
        throw java::IllegalArgumentException(java::String(nameRef) + " is out of its range");
    }
    return static_cast<long long>(java::Math::floor(value + 0.5));
}

static double
gainOf(const JsonNode &message)
{
    const double gain = message.path("gain").asDouble(1.0);
    if (!(gain >= -1.0 && gain <= 1.0))
    {
        throw java::IllegalArgumentException("gain is not from -1 to 1");
    }
    return gain;
}

static ImpulseResponse
responseOf(const JsonNode &taps)
{
    if (!taps.isArray() || taps.size() < 1 || taps.size() > MOST_TAPS)
    {
        throw java::IllegalArgumentException("taps is not a list of delays and gains");
    }
    ImpulseResponse response;
    for (long i = 0; i < taps.size(); i++)
    {
        response.addTap(numberOf(taps.path(i), "delay", 0, 0, LONGEST_DELAY), gainOf(taps.path(i)));
    }
    return response;
}

AudioAgentCommands::AudioAgentCommands(AudioAgent &inAgent) : agent(inAgent), lock(), stopRequested(false)
{
}

bool AudioAgentCommands::isStopRequested() const
{
    return stopRequested.get();
}

AudioAgent::DeviceRequest AudioAgentCommands::deviceOf(const JsonNode &message, int sampleRate, int channels)
{
    AudioAgent::DeviceRequest request;
    request.systemName = message.path("system").asText("");
    request.deviceId = message.path("device").asText("default");
    request.sampleRate = static_cast<int>(numberOf(message, "sampleRate", sampleRate, 1000, LARGEST_RATE));
    request.channels = static_cast<int>(numberOf(message, "channels", channels, 1, MOST_CHANNELS));
    request.framesPerPeriod = static_cast<int>(numberOf(message, "period", 256, 16, LARGEST_PERIOD));
    return request;
}

LatencyMeter::Request AudioAgentCommands::measureOf(const JsonNode &message)
{
    LatencyMeter::Request request;
    request.repetitions = static_cast<int>(numberOf(message, "repetitions", 10, 1, MOST_REPETITIONS));
    request.pause = numberOf(message, "pause", 300000000LL, 0, LONGEST_DELAY);
    request.lead = numberOf(message, "lead", 0, 0, LONGEST_DELAY);
    request.window = numberOf(message, "window", 400000000LL, 1000000LL, LONGEST_DELAY);
    request.gain = gainOf(message);
    request.channel = static_cast<int>(
        numberOf(message, "channel", ScheduledSoundMixer::ALL_CHANNELS, ScheduledSoundMixer::ALL_CHANNELS, MOST_CHANNELS));
    request.arrivals = static_cast<int>(numberOf(message, "arrivals", 1, 1, MOST_ARRIVALS));
    return request;
}

JsonNode AudioAgentCommands::run(const JsonNode &message, long long received)
{
    const java::String command = message.path("command").asText("");
    const java::String sound = message.path("sound").asText("");
    if (command.equals("listDevices"))
    {
        return agent.listDevices();
    }
    if (command.equals("openOutput"))
    {
        agent.openOutput(deviceOf(message, 48000, 2));
        return agent.describeState();
    }
    if (command.equals("openInput"))
    {
        agent.openInput(deviceOf(message, 48000, 1));
        return agent.describeState();
    }
    if (command.equals("close"))
    {
        agent.closeInput();
        agent.closeOutput();
        return agent.describeState();
    }
    if (command.equals("load"))
    {
        return agent.load(sound, message.path("file").asText(""), message.path("start").asDouble(0.0),
                          message.path("duration").asDouble(0.0));
    }
    if (command.equals("convolve"))
    {
        return agent.convolve(message.path("result").asText(""), sound, responseOf(message.path("taps")));
    }
    if (command.equals("play"))
    {
        const long long delay = numberOf(message, "delay", 0, 0, 60 * LONGEST_DELAY);
        const long long at = static_cast<long long>(
            message.path("at").asDouble(delay > 0 ? static_cast<double>(received + delay) : 0.0));
        return agent.play(sound, at, gainOf(message),
                          static_cast<int>(numberOf(message, "channel", ScheduledSoundMixer::ALL_CHANNELS,
                                                    ScheduledSoundMixer::ALL_CHANNELS, MOST_CHANNELS)));
    }
    if (command.equals("silence"))
    {
        agent.silence();
        return agent.describeState();
    }
    if (command.equals("measure"))
    {
        return agent.measure(sound, message.path("reference").asText(sound), measureOf(message));
    }
    if (command.equals("shutdown"))
    {
        stopRequested.set(true);
        return JsonNode::newObject();
    }
    if (command.equals("state"))
    {
        return agent.describeState();
    }
    throw java::IllegalArgumentException(java::String("there is no command ") + command);
}

java::String AudioAgentCommands::handleText(const java::String &message)
{
    const long long received = java::System::nanoTime();
    jackson::databind::ObjectMapper mapper;
    const JsonNode request = mapper.readTree(message);
    JsonNode answer = JsonNode::newObject();
    if (request.path("id").isNumber() || request.path("id").isString())
    {
        answer.put("id", request.path("id"));
    }
    java::String problem;
    JsonNode result;
    if (!request.isObject())
    {
        problem = "the message is not a JSON object";
    }
    else
    {
        lock.lock();
        try
        {
            result = run(request, received);
        }
        catch (const java::Throwable &e)
        {
            problem = e.getMessage();
        }
        lock.unlock();
    }
    answer.put("ok", JsonNode::newBoolean(problem.length() == 0));
    answer.put("received", JsonNode::newIntegralNumber(static_cast<long>(received)));
    if (problem.length() == 0)
    {
        answer.put("result", result);
    }
    else
    {
        answer.put("error", JsonNode::newString(problem));
    }
    return jackson::databind::ObjectWriter().writeValueAsString(answer);
}
