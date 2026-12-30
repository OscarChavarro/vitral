#include "java/lang/Math.h"
#include "vsdk/toolkit/media/sound/SoundArrivalDetector.h"

constexpr double SoundArrivalDetector::EMPHASIS;

SoundArrivalDetector::Arrival::Arrival() : frame(0.0), gain(0.0), likeness(0.0)
{
}

SoundArrivalDetector::Arrival::Arrival(double inFrame, double inGain, double inLikeness)
    : frame(inFrame), gain(inGain), likeness(inLikeness)
{
}

double SoundArrivalDetector::Arrival::getFrame() const
{
    return frame;
}

double SoundArrivalDetector::Arrival::getGain() const
{
    return gain;
}

double SoundArrivalDetector::Arrival::getLikeness() const
{
    return likeness;
}

java::ArrayList<double> SoundArrivalDetector::emphasize(const java::ArrayList<float> &samples)
{
    java::ArrayList<double> result;
    double before = 0.0;
    for (long i = 0; i < samples.size(); i++)
    {
        const double sample = samples.get(i);
        result.add(sample - EMPHASIS * before);
        before = sample;
    }
    return result;
}

// In four sums, which the compiler computes at the same time
double SoundArrivalDetector::productOf(const double *leftRef, const double *rightRef, long length)
{
    double sums[4] = {0.0, 0.0, 0.0, 0.0};
    long i = 0;
    for (; i + 4 <= length; i += 4)
    {
        for (int k = 0; k < 4; k++)
        {
            sums[k] += leftRef[i + k] * rightRef[i + k];
        }
    }
    for (; i < length; i++)
    {
        sums[0] += leftRef[i] * rightRef[i];
    }
    return sums[0] + sums[1] + sums[2] + sums[3];
}

java::ArrayList<SoundArrivalDetector::Arrival> SoundArrivalDetector::find(const java::ArrayList<float> &recording,
                                                                          const java::ArrayList<float> &sound,
                                                                          int maximum, long separation)
{
    java::ArrayList<Arrival> arrivals;
    const long places = recording.size() - sound.size() + 1;
    if (places <= 0 || sound.size() == 0)
    {
        return arrivals;
    }
    const java::ArrayList<double> heard = emphasize(recording);
    const java::ArrayList<double> known = emphasize(sound);
    const double *heardData = &heard.get(0);
    const double *knownData = &known.get(0);
    const long length = known.size();
    double energy = 0.0;
    double window = 0.0;
    for (long i = 0; i < length; i++)
    {
        energy += knownData[i] * knownData[i];
        window += heardData[i] * heardData[i];
    }
    if (energy <= 0.0)
    {
        return arrivals;
    }
    java::ArrayList<double> correlation;
    java::ArrayList<double> windows;
    for (long place = 0; place < places; place++)
    {
        correlation.add(productOf(heardData + place, knownData, length));
        windows.add(java::Math::max(0.0, window));
        if (place + 1 < places)
        {
            window += heardData[place + length] * heardData[place + length] - heardData[place] * heardData[place];
        }
    }
    while (arrivals.size() < maximum)
    {
        long best = -1;
        for (long place = 0; place < places; place++)
        {
            bool isFree = best < 0 || java::Math::abs(correlation.get(place)) > java::Math::abs(correlation.get(best));
            for (long i = 0; i < arrivals.size() && isFree; i++)
            {
                isFree = java::Math::abs(static_cast<double>(place) - arrivals.get(i).getFrame()) >=
                         static_cast<double>(separation);
            }
            if (isFree)
            {
                best = place;
            }
        }
        if (best < 0 || correlation.get(best) == 0.0)
        {
            break;
        }
        double shift = 0.0;
        if (best > 0 && best + 1 < places)
        {
            const double before = correlation.get(best - 1);
            const double after = correlation.get(best + 1);
            const double curve = before - 2.0 * correlation.get(best) + after;
            shift = curve == 0.0 ? 0.0 : java::Math::max(-0.5, java::Math::min(0.5, 0.5 * (before - after) / curve));
        }
        const double scale = java::Math::sqrt(energy * windows.get(best));
        arrivals.add(Arrival(static_cast<double>(best) + shift, correlation.get(best) / energy,
                             scale > 0.0 ? java::Math::abs(correlation.get(best)) / scale : 0.0));
    }
    return arrivals;
}
