#ifndef __AUDIO_AGENT_COMMANDS__
#define __AUDIO_AGENT_COMMANDS__

#include "AudioAgent.h"
#include "java/util/concurrent/atomic/AtomicBoolean.h"
#include "java/util/concurrent/locks/ReentrantLock.h"
#include "vsdk/toolkit/io/network/webSocket/WebSocketMessageHandler.h"

/**
The messages that control an `AudioAgent`: a JSON object with `command`, its
arguments and optionally an `id`, which the answer repeats. The commands of all
the clients are done one after the other.

The answer has `ok`, `received` (when the message came, of the clock of
nanoseconds of this computer) and `result`, or `error` with a text. The commands
are in the README of the program.
*/
class AudioAgentCommands : public WebSocketMessageHandler
{
  private:
    /// BORROW: agent of the caller; must outlive this object; never deleted here.
    AudioAgent &agent;
    java::ReentrantLock lock;
    java::AtomicBoolean stopRequested;

    jackson::databind::JsonNode run(const jackson::databind::JsonNode &message, long long received);
    static AudioAgent::DeviceRequest deviceOf(const jackson::databind::JsonNode &message, int sampleRate,
                                              int channels);
    static LatencyMeter::Request measureOf(const jackson::databind::JsonNode &message);

  public:
    explicit AudioAgentCommands(AudioAgent &inAgent);
    java::String handleText(const java::String &message) override;

    /**
    True after the command `shutdown`
    */
    bool isStopRequested() const;
};

#endif
