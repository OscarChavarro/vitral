#ifndef __AUDIO_AGENT__
#define __AUDIO_AGENT__

#include "LatencyMeter.h"
#include "SoundFolder.h"
#include "SoundSystemTable.h"
#include "jackson/databind/JsonNode.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.txx"

class ImpulseResponse;
class LoadedSound;
class PcmSound;
class ScheduledSoundMixer;
class SoundRecorder;

/**
The sound hardware of a computer and the sounds in its memory. It has at most an
output and an input open. Its methods are not synchronized, and throw
java::IllegalArgumentException, java::IllegalStateException or java::IOException
with a text for whoever asked.
*/
class AudioAgent
{
  public:
    /**
    How to open an output or an input
    */
    struct DeviceRequest
    {
        java::String systemName;
        java::String deviceId;
        int sampleRate;
        int channels;
        int framesPerPeriod;
    };

  private:
    static constexpr double RECORDED_SECONDS = 30.0;

    SoundSystemTable systems;
    SoundFolder folder;
    /// OWN: null when the output is closed; deleted in `closeOutput`.
    ScheduledSoundMixer *mixer;
    /// OWN: null when the input is closed; deleted in `closeInput`.
    SoundRecorder *recorder;
    /// OWN: elements deleted when they are replaced, in `closeOutput` and in the destructor.
    java::ArrayList<LoadedSound *> sounds;

    AudioAgent(const AudioAgent &other);
    AudioAgent &operator=(const AudioAgent &other);

    /// BORROW (return): element of `systems`; never deleted by the caller.
    SoundSystem *systemOf(const DeviceRequest &request) const;
    ScheduledSoundMixer &getMixer() const;
    SoundRecorder &getRecorder() const;
    const LoadedSound &getSound(const java::String &name) const;
    /// OWN: `sound`: ownership passes to the new element of `sounds`.
    const LoadedSound &keep(const java::String &name, PcmSound *sound);
    void forgetSounds();

  public:
    explicit AudioAgent(const java::String &soundFolder);
    ~AudioAgent();

    jackson::databind::JsonNode listDevices() const;
    void openOutput(const DeviceRequest &request);
    void openInput(const DeviceRequest &request);

    /**
    Also forgets the sounds: they are at its sample rate
    */
    void closeOutput();
    void closeInput();
    jackson::databind::JsonNode describeState() const;

    /**
    Reads a part of a file of the folder, as a sound with a name
    */
    jackson::databind::JsonNode load(const java::String &name, const java::String &fileName, double start,
                                     double duration);

    /**
    Makes a new sound, what is heard of another one through an impulse response
    */
    jackson::databind::JsonNode convolve(const java::String &name, const java::String &sourceName,
                                         const ImpulseResponse &response);

    /**
    @param heardNanoTime when it has to be heard, or 0 for as soon as possible
    */
    jackson::databind::JsonNode play(const java::String &name, long long heardNanoTime, double gain, int channel);
    void silence();
    jackson::databind::JsonNode measure(const java::String &name, const java::String &referenceName,
                                        const LatencyMeter::Request &request);
};

#endif
