#include "LatencyMeter.h"

#include "LoadedSound.h"
#include "java/lang/IllegalStateException.h"
#include "java/lang/Math.h"
#include "java/lang/System.h"
#include "java/lang/Thread.h"
#include "vsdk/toolkit/media/sound/PcmSound.h"
#include "vsdk/toolkit/media/sound/SoundCaptureDevice.h"
#include "vsdk/toolkit/media/sound/SoundDevice.h"
#include "vsdk/toolkit/media/sound/SoundRecorder.h"
#include "vsdk/toolkit/media/sound/SoundResampler.h"

using jackson::databind::JsonNode;

constexpr long long LatencyMeter::NOISE_SPAN;
constexpr double LatencyMeter::NOISE_MARGIN;
constexpr double LatencyMeter::LOWEST_LEVEL;
constexpr double LatencyMeter::LEAST_LIKENESS;
constexpr double LatencyMeter::LEAST_FIRST_LIKENESS;
constexpr int LatencyMeter::MOST_LESSONS;
constexpr int LatencyMeter::GOOD_LESSONS;
constexpr long long LatencyMeter::LONGEST_START;

/// The recording starts this much before the sound can arrive
static const long long MARGIN = 20000000LL;
/// Two copies of the known sound that are nearer than this are one
static const double SEPARATION_SECONDS = 0.002;
/// How much before its arrival, in seconds, a sound can be noticed
static const double TRIGGER_TOLERANCE = 0.001;

static JsonNode
integral(long long value)
{
    return JsonNode::newIntegralNumber(static_cast<long>(value));
}

LatencyMeter::LatencyMeter(ScheduledSoundMixer &inMixer, SoundRecorder &inRecorder, const Request &inRequest)
    : mixer(inMixer), recorder(inRecorder), request(inRequest), known(), knownLead(0.0), random(1), taken(), heard(),
      recorded(), delivered(), noticed(), path(), separations(), missed(0), late(0), disturbed(0)
{
    for (int i = 1; i < request.arrivals; i++)
    {
        separations.add(TimeStatistics());
    }
}

void LatencyMeter::sleep(long long nanoseconds)
{
    if (nanoseconds > 0)
    {
        java::Thread::sleep(nanoseconds / 1000000, static_cast<int>(nanoseconds % 1000000));
    }
}

double LatencyMeter::findNoise() const
{
    const long frames = static_cast<long>(NOISE_SPAN * recorder.getDevice()->getSampleRate() / 1000000000LL);
    java::ArrayList<float> silence;
    sleep(NOISE_SPAN + 2 * MARGIN);
    double peak = 0.0;
    if (recorder.copy(recorder.getNextFrame() - frames, frames, silence))
    {
        for (long i = 0; i < silence.size(); i++)
        {
            peak = java::Math::max(peak, static_cast<double>(java::Math::abs(silence.get(i))));
        }
    }
    return peak;
}

/// @return the first frame of the sound in the output, or -1
long long LatencyMeter::waitForStart(long long playbackId) const
{
    const long long end = java::System::nanoTime() + request.lead + LONGEST_START;
    ScheduledSoundMixer::Playback playback;
    while (java::System::nanoTime() < end)
    {
        if (mixer.getPlayback(playbackId, playback) && playback.isStarted())
        {
            return playback.getFirstFrame();
        }
        java::Thread::sleep(1);
    }
    return -1;
}

long long LatencyMeter::countCuts() const
{
    return mixer.getDevice()->getUnderrunCount() + recorder.getDevice()->getLostFrameCount();
}

void LatencyMeter::sortByFrame(java::ArrayList<SoundArrivalDetector::Arrival> &found) const
{
    for (long i = 1; i < found.size(); i++)
    {
        for (long k = i; k > 0 && found.get(k).getFrame() < found.get(k - 1).getFrame(); k--)
        {
            const SoundArrivalDetector::Arrival later = found.get(k - 1);
            found.set(k - 1, found.get(k));
            found.set(k, later);
        }
    }
}

LatencyMeter::Take LatencyMeter::playAndRecord(const LoadedSound &sound) const
{
    const double rate = recorder.getDevice()->getSampleRate();
    Take take;
    const long long cuts = countCuts();
    take.isComplete = false;
    take.isDisturbed = false;
    take.firstRecorded = 0;
    take.heardTime = 0;
    take.order = java::System::nanoTime();
    const long long id = mixer.play(sound.getSound(), request.lead > 0 ? take.order + request.lead : 0, request.gain,
                                    request.channel);
    const long long firstFrame = waitForStart(id);
    if (firstFrame < 0 || !mixer.getPlayback(id, take.playback))
    {
        return take;
    }
    take.heardTime = mixer.getNanoTimeOf(firstFrame);
    const long long knownSpan = static_cast<long long>(static_cast<double>(known.size()) / rate * 1.0e9);
    const long long span = MARGIN + request.window + knownSpan;
    take.firstRecorded =
        java::Math::max(0L, static_cast<long>(java::Math::floor(recorder.getFrameAt(take.heardTime - MARGIN))));
    const long frames = static_cast<long>(static_cast<double>(span) * rate / 1.0e9);
    const long long end = take.heardTime + span + LONGEST_START;
    while (!take.isComplete && java::System::nanoTime() < end)
    {
        take.isComplete = recorder.copy(take.firstRecorded, frames, take.recording);
        java::Thread::sleep(1);
    }
    take.isDisturbed = countCuts() != cuts;
    return take;
}

/// The arrivals in order of time; none when the first sound is not among them
java::ArrayList<SoundArrivalDetector::Arrival> LatencyMeter::findIn(const Take &take, int arrivals) const
{
    java::ArrayList<SoundArrivalDetector::Arrival> found;
    if (take.isComplete)
    {
        const double rate = recorder.getDevice()->getSampleRate();
        found = SoundArrivalDetector::find(take.recording, known, arrivals,
                                           static_cast<long>(SEPARATION_SECONDS * rate));
    }
    if (found.size() < arrivals)
    {
        found.clear();
    }
    sortByFrame(found);
    return found;
}

double LatencyMeter::learn(const LoadedSound &reference)
{
    known = SoundResampler::resample(reference.getMix(), reference.getSound().getSampleRate(),
                                     recorder.getDevice()->getSampleRate());
    knownLead = 0.0;
    const java::ArrayList<float> original = known;
    double likeness = 0.0;
    int lessons = 0;
    for (int i = 0; i < MOST_LESSONS && lessons < GOOD_LESSONS; i++)
    {
        sleep(request.pause);
        const Take take = playAndRecord(reference);
        const java::ArrayList<SoundArrivalDetector::Arrival> found = findIn(take, 1);
        const double least = lessons == 0 ? LEAST_FIRST_LIKENESS : LEAST_LIKENESS;
        if (take.isDisturbed || found.size() == 0 || found.get(0).getLikeness() < least)
        {
            // What was learned from noise is forgotten
            lessons = 0;
            known = original;
            knownLead = 0.0;
            continue;
        }
        likeness = found.get(0).getLikeness();
        lessons++;
        if (lessons == 1)
        {
            const long start = static_cast<long>(java::Math::floor(found.get(0).getFrame()));
            knownLead = found.get(0).getFrame() - static_cast<double>(start);
            for (long k = 0; k < known.size(); k++)
            {
                known.set(k, take.recording.get(start + k));
            }
        }
    }
    return lessons < GOOD_LESSONS ? 0.0 : likeness;
}

JsonNode LatencyMeter::measureOnce(const LoadedSound &sound, double level)
{
    JsonNode result = JsonNode::newObject();
    recorder.arm(level);
    const Take take = playAndRecord(sound);
    if (take.isDisturbed)
    {
        disturbed++;
        result.put("problem", JsonNode::newString("the sound was cut"));
        return result;
    }
    const java::ArrayList<SoundArrivalDetector::Arrival> found = findIn(take, request.arrivals);
    if (found.size() == 0)
    {
        missed++;
        result.put("problem", JsonNode::newString("the sound was not heard by the input"));
        return result;
    }
    const long long order = take.order;
    const long long heardTime = take.heardTime;
    const ScheduledSoundMixer::Playback &playback = take.playback;
    late += playback.getLateFrames() > 0 ? 1 : 0;
    const double rate = recorder.getDevice()->getSampleRate();
    const double arrival = static_cast<double>(take.firstRecorded) + found.get(0).getFrame() + knownLead;
    const long long recordedTime = recorder.getNanoTimeOf(arrival);
    const long long deliveredTime =
        recorder.getDeliveryNanoTimeOf(static_cast<long long>(java::Math::floor(arrival)));

    taken.add(static_cast<double>(playback.getTakenNanoTime() - order));
    heard.add(static_cast<double>(heardTime - order));
    recorded.add(static_cast<double>(recordedTime - order));
    delivered.add(static_cast<double>(deliveredTime - order));
    path.add(static_cast<double>(recordedTime - heardTime));
    result.put("order", integral(order));
    result.put("taken", integral(playback.getTakenNanoTime() - order));
    result.put("heard", integral(heardTime - order));
    result.put("recorded", integral(recordedTime - order));
    result.put("delivered", integral(deliveredTime - order));
    SoundTimestamp trigger;
    // One before the sound arrives is another noise
    if (recorder.getTrigger(trigger) &&
        static_cast<double>(trigger.getFramePosition()) >= arrival - TRIGGER_TOLERANCE * rate)
    {
        noticed.add(static_cast<double>(trigger.getNanoTime() - order));
        result.put("noticed", integral(trigger.getNanoTime() - order));
    }
    result.put("path", integral(recordedTime - heardTime));
    result.put("likeness", JsonNode::newNumber(found.get(0).getLikeness()));
    result.put("gain", JsonNode::newNumber(found.get(0).getGain()));
    JsonNode others = JsonNode::newArray();
    for (int i = 1; i < request.arrivals; i++)
    {
        const double separation = (found.get(i).getFrame() - found.get(0).getFrame()) /
                                  recorder.getClock().getSampleRate() * 1.0e9;
        separations.get(i - 1).add(separation);
        JsonNode other = JsonNode::newObject();
        other.put("delay", integral(static_cast<long long>(separation)));
        other.put("gain", JsonNode::newNumber(found.get(i).getGain() / found.get(0).getGain()));
        others.add(other);
    }
    if (request.arrivals > 1)
    {
        result.put("nextArrivals", others);
    }
    return result;
}

JsonNode LatencyMeter::measure(const LoadedSound &sound, const LoadedSound &reference)
{
    const double likeness = learn(reference);
    if (likeness == 0.0)
    {
        throw java::IllegalStateException("the input does not hear the sound of the output");
    }
    const double noise = findNoise();
    const double level = java::Math::max(LOWEST_LEVEL, noise * NOISE_MARGIN);
    JsonNode repetitions = JsonNode::newArray();
    for (int i = 0; i < request.repetitions; i++)
    {
        // The order comes at any moment of the periods of the devices
        sleep(request.pause + static_cast<long long>(random.nextDouble() * 1.0e7));
        repetitions.add(measureOnce(sound, level));
    }
    JsonNode statistics = JsonNode::newObject();
    statistics.put("taken", taken.toJson());
    statistics.put("heard", heard.toJson());
    statistics.put("recorded", recorded.toJson());
    statistics.put("delivered", delivered.toJson());
    statistics.put("noticed", noticed.toJson());
    statistics.put("path", path.toJson());
    for (long i = 0; i < separations.size(); i++)
    {
        statistics.put(java::String("arrival") + java::String::valueOf(static_cast<int>(i) + 2),
                       separations.get(i).toJson());
    }
    JsonNode result = JsonNode::newObject();
    result.put("likeness", JsonNode::newNumber(likeness));
    result.put("noise", JsonNode::newNumber(noise));
    result.put("level", JsonNode::newNumber(level));
    result.put("missed", JsonNode::newIntegralNumber(missed));
    result.put("disturbed", JsonNode::newIntegralNumber(disturbed));
    result.put("late", JsonNode::newIntegralNumber(late));
    result.put("statistics", statistics);
    result.put("repetitions", repetitions);
    return result;
}
