#include "AudioAgent.h"

#include "LoadedSound.h"
#include "java/lang/IllegalArgumentException.h"
#include "java/lang/IllegalStateException.h"
#include "java/lang/System.h"
#include "vsdk/toolkit/media/sound/ImpulseResponse.h"
#include "vsdk/toolkit/media/sound/PcmSound.h"
#include "vsdk/toolkit/media/sound/ScheduledSoundMixer.h"
#include "vsdk/toolkit/media/sound/SoundCaptureDevice.h"
#include "vsdk/toolkit/media/sound/SoundConvolver.h"
#include "vsdk/toolkit/media/sound/SoundDevice.h"
#include "vsdk/toolkit/media/sound/SoundRecorder.h"
#include "vsdk/toolkit/media/sound/SoundResampler.h"

using jackson::databind::JsonNode;

constexpr double AudioAgent::RECORDED_SECONDS;

static JsonNode
integral(long long value)
{
    return JsonNode::newIntegralNumber(static_cast<long>(value));
}

static JsonNode
describe(const java::ArrayList<SoundDeviceDescription> &devices)
{
    JsonNode result = JsonNode::newArray();
    for (long i = 0; i < devices.size(); i++)
    {
        JsonNode device = JsonNode::newObject();
        device.put("device", JsonNode::newString(devices.get(i).getId()));
        device.put("name", JsonNode::newString(devices.get(i).getName()));
        result.add(device);
    }
    return result;
}

static JsonNode
describe(const LoadedSound &loaded)
{
    const PcmSound &sound = loaded.getSound();
    JsonNode result = JsonNode::newObject();
    result.put("name", JsonNode::newString(loaded.getName()));
    result.put("channels", JsonNode::newIntegralNumber(sound.getChannels()));
    result.put("duration", integral(static_cast<long long>(sound.getFrameCount()) * 1000000000LL / sound.getSampleRate()));
    result.put("attack", integral(loaded.getAttackDelay()));
    result.put("peak", JsonNode::newNumber(loaded.getPeak()));
    return result;
}

static JsonNode
describe(const SoundClock &clock)
{
    JsonNode result = JsonNode::newObject();
    result.put("sampleRate", JsonNode::newNumber(clock.getSampleRate()));
    result.put("driftPartsPerMillion", JsonNode::newNumber(clock.getDrift()));
    result.put("restarts", integral(clock.getRestartCount()));
    return result;
}

AudioAgent::AudioAgent(const java::String &soundFolder)
    : systems(), folder(soundFolder), mixer(nullptr), recorder(nullptr), sounds()
{
}

AudioAgent::~AudioAgent()
{
    closeInput();
    closeOutput();
}

JsonNode AudioAgent::listDevices() const
{
    JsonNode result = JsonNode::newArray();
    for (int i = 0; i < systems.size(); i++)
    {
        JsonNode system = JsonNode::newObject();
        system.put("system", JsonNode::newString(systems.get(i)->getName()));
        system.put("outputs", describe(systems.get(i)->getOutputs()));
        system.put("inputs", describe(systems.get(i)->getInputs()));
        result.add(system);
    }
    return result;
}

SoundSystem *AudioAgent::systemOf(const DeviceRequest &request) const
{
    SoundSystem *system = systems.find(request.systemName);
    if (system == nullptr)
    {
        throw java::IllegalArgumentException(java::String("this build has no sound system ") + request.systemName);
    }
    return system;
}

void AudioAgent::openOutput(const DeviceRequest &request)
{
    SoundSystem *system = systemOf(request);
    closeOutput();
    mixer = new ScheduledSoundMixer(system->createOutput(request.deviceId));
    if (!mixer->open(request.sampleRate, request.channels, request.framesPerPeriod))
    {
        closeOutput();
        throw java::IllegalStateException(java::String("the output can not be opened, or another program uses it: ") +
                                          request.deviceId);
    }
}

void AudioAgent::openInput(const DeviceRequest &request)
{
    SoundSystem *system = systemOf(request);
    closeInput();
    recorder = new SoundRecorder(system->createInput(request.deviceId));
    if (!recorder->open(request.sampleRate, request.channels, request.framesPerPeriod, RECORDED_SECONDS))
    {
        closeInput();
        throw java::IllegalStateException(java::String("the input can not be opened, or another program uses it: ") +
                                          request.deviceId);
    }
}

void AudioAgent::closeOutput()
{
    delete mixer;
    mixer = nullptr;
    forgetSounds();
}

void AudioAgent::closeInput()
{
    delete recorder;
    recorder = nullptr;
}

void AudioAgent::forgetSounds()
{
    for (long i = 0; i < sounds.size(); i++)
    {
        delete sounds.get(i);
    }
    sounds.clear();
}

ScheduledSoundMixer &AudioAgent::getMixer() const
{
    if (mixer == nullptr || !mixer->getDevice()->isOpen())
    {
        throw java::IllegalStateException("the output is not open");
    }
    return *mixer;
}

SoundRecorder &AudioAgent::getRecorder() const
{
    if (recorder == nullptr || !recorder->getDevice()->isOpen())
    {
        throw java::IllegalStateException("the input is not open");
    }
    return *recorder;
}

const LoadedSound &AudioAgent::getSound(const java::String &name) const
{
    for (long i = 0; i < sounds.size(); i++)
    {
        if (sounds.get(i)->getName().equals(name))
        {
            return *sounds.get(i);
        }
    }
    throw java::IllegalArgumentException(java::String("there is no sound ") + name);
}

const LoadedSound &AudioAgent::keep(const java::String &name, PcmSound *sound)
{
    LoadedSound *loaded = new LoadedSound(name, sound);
    for (long i = 0; i < sounds.size(); i++)
    {
        if (sounds.get(i)->getName().equals(name))
        {
            // The device may be playing it
            mixer->silence();
            delete sounds.get(i);
            sounds.set(i, loaded);
            return *loaded;
        }
    }
    sounds.add(loaded);
    return *loaded;
}

JsonNode AudioAgent::describeState() const
{
    JsonNode result = JsonNode::newObject();
    result.put("nanoTime", integral(java::System::nanoTime()));
    if (mixer != nullptr)
    {
        const SoundDevice *device = mixer->getDevice();
        JsonNode output = JsonNode::newObject();
        output.put("isOpen", JsonNode::newBoolean(device->isOpen()));
        output.put("sampleRate", JsonNode::newIntegralNumber(device->getSampleRate()));
        output.put("channels", JsonNode::newIntegralNumber(device->getChannels()));
        output.put("period", JsonNode::newIntegralNumber(device->getFramesPerPeriod()));
        output.put("underruns", integral(device->getUnderrunCount()));
        output.put("shortestDelay", integral(mixer->getShortestDelay()));
        output.put("clock", describe(mixer->getClock()));
        result.put("output", output);
    }
    if (recorder != nullptr)
    {
        const SoundCaptureDevice *device = recorder->getDevice();
        JsonNode input = JsonNode::newObject();
        input.put("isOpen", JsonNode::newBoolean(device->isOpen()));
        input.put("sampleRate", JsonNode::newIntegralNumber(device->getSampleRate()));
        input.put("channels", JsonNode::newIntegralNumber(device->getChannels()));
        input.put("period", JsonNode::newIntegralNumber(device->getFramesPerPeriod()));
        input.put("lostFrames", integral(device->getLostFrameCount()));
        input.put("clock", describe(recorder->getClock()));
        result.put("input", input);
    }
    JsonNode loaded = JsonNode::newArray();
    for (long i = 0; i < sounds.size(); i++)
    {
        loaded.add(describe(*sounds.get(i)));
    }
    result.put("sounds", loaded);
    return result;
}

JsonNode AudioAgent::load(const java::String &name, const java::String &fileName, double start, double duration)
{
    const int sampleRate = getMixer().getDevice()->getSampleRate();
    PcmSound *sound = folder.read(fileName, start, duration);
    PcmSound *resampled = SoundResampler::resample(*sound, sampleRate);
    delete sound;
    return describe(keep(name, resampled));
}

JsonNode AudioAgent::convolve(const java::String &name, const java::String &sourceName,
                              const ImpulseResponse &response)
{
    getMixer();
    double peak = 0.0;
    PcmSound *heard = SoundConvolver::convolve(getSound(sourceName).getSound(), response, peak);
    JsonNode result = describe(keep(name, heard));
    result.put("isSaturated", JsonNode::newBoolean(peak > 1.0));
    return result;
}

JsonNode AudioAgent::play(const java::String &name, long long heardNanoTime, double gain, int channel)
{
    const long long id = getMixer().play(getSound(name).getSound(), heardNanoTime, gain, channel);
    JsonNode result = JsonNode::newObject();
    result.put("playback", integral(id));
    result.put("order", integral(java::System::nanoTime()));
    return result;
}

void AudioAgent::silence()
{
    getMixer().silence();
}

JsonNode AudioAgent::measure(const java::String &name, const java::String &referenceName,
                             const LatencyMeter::Request &request)
{
    LatencyMeter meter(getMixer(), getRecorder(), request);
    return meter.measure(getSound(name), getSound(referenceName));
}
