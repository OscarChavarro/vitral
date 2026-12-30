#ifndef __LATENCY_METER__
#define __LATENCY_METER__

#include "jackson/databind/JsonNode.h"
#include "java/util/ArrayList.txx"
#include "java/util/Random.h"
#include "TimeStatistics.h"
#include "vsdk/toolkit/media/sound/ScheduledSoundMixer.h"
#include "vsdk/toolkit/media/sound/SoundArrivalDetector.h"

class LoadedSound;
class SoundRecorder;

/**
Plays a sound several times and listens for it: how long passes from the order to
each step of the cycle. Every time is in nanoseconds from the order:

- `taken`: the output device asked for the first frame of the sound;
- `heard`: that frame is heard, as the output device tells;
- `recorded`: that frame was recorded, as the input device tells;
- `delivered`: the program had the period in which it was recorded;
- `noticed`: the program saw the sound, when a sample passed the noise. It is the
  reaction of the agent, and has in it the silence before the attack.

`path` is `recorded` less `heard`: the air, and what the devices do not tell
(the monitor, the converters of the loudspeakers and of the microphone).

The loudspeakers, the room and the microphone change the sound. So the meter
first plays the known sound by itself, finds it, and keeps what was recorded: it
looks for that in each repetition. These first plays also wake up an output that
sleeps, as the one of a monitor.

A repetition in which the sound was cut, because the program did not give or take
the samples in time, is counted and is not in the statistics.
*/
class LatencyMeter
{
  public:
    /**
    What to measure
    */
    struct Request
    {
        int repetitions;
        /// Nanoseconds between the end of a repetition and the next order
        long long pause;
        /// Nanoseconds from the order until the sound has to be heard, or 0 for as soon as possible
        long long lead;
        /// Nanoseconds in which the sound has to arrive, after it is heard
        long long window;
        double gain;
        int channel;
        /// How many copies of the known sound arrive
        int arrivals;
    };

  private:
    /**
    A sound that was played, and what the input had from a little before it was
    heard
    */
    struct Take
    {
        bool isComplete;
        /// Whether the output was left without samples or the input lost some meanwhile
        bool isDisturbed;
        long long order;
        long long heardTime;
        ScheduledSoundMixer::Playback playback;
        long long firstRecorded;
        java::ArrayList<float> recording;
    };

    static constexpr long long NOISE_SPAN = 300000000LL;
    /// How many times over the peak of the noise a sound is
    static constexpr double NOISE_MARGIN = 4.0;
    static constexpr double LOWEST_LEVEL = 0.002;
    /// Likeness under which the sound was not heard
    static constexpr double LEAST_LIKENESS = 0.6;
    /// The same for the original sound, before the meter knows how it is recorded
    static constexpr double LEAST_FIRST_LIKENESS = 0.2;
    static constexpr int MOST_LESSONS = 6;
    static constexpr int GOOD_LESSONS = 2;
    static constexpr long long LONGEST_START = 2000000000LL;

    /// BORROW: mixer of the agent; must outlive this object; never deleted here.
    ScheduledSoundMixer &mixer;
    /// BORROW: recorder of the agent; must outlive this object; never deleted here.
    SoundRecorder &recorder;
    Request request;
    /// The known sound at the sample rate of the input, as it is or as it is recorded
    java::ArrayList<float> known;
    /// The frames of `known` before the start of the sound
    double knownLead;
    java::Random random;
    TimeStatistics taken;
    TimeStatistics heard;
    TimeStatistics recorded;
    TimeStatistics delivered;
    TimeStatistics noticed;
    TimeStatistics path;
    java::ArrayList<TimeStatistics> separations;
    int missed;
    int late;
    int disturbed;

    static void sleep(long long nanoseconds);
    double findNoise() const;
    long long waitForStart(long long playbackId) const;
    long long countCuts() const;
    void sortByFrame(java::ArrayList<SoundArrivalDetector::Arrival> &found) const;
    java::ArrayList<SoundArrivalDetector::Arrival> findIn(const Take &take, int arrivals) const;
    Take playAndRecord(const LoadedSound &sound) const;
    /// @return the likeness of the known sound and its last recording, or 0 when it was not heard
    double learn(const LoadedSound &reference);
    jackson::databind::JsonNode measureOnce(const LoadedSound &sound, double level);

  public:
    LatencyMeter(ScheduledSoundMixer &inMixer, SoundRecorder &inRecorder, const Request &inRequest);

    /**
    @param reference the sound to look for in what is recorded: the one that is
    played, or the one that it was made from with an impulse response
    @return each repetition and the statistics of all of them. Throws
    java::IllegalStateException when the reference is not heard by the input.
    */
    jackson::databind::JsonNode measure(const LoadedSound &sound, const LoadedSound &reference);
};

#endif
