#include "java/lang/Math.h"
#include "vsdk/toolkit/media/sound/SoundClock.h"

constexpr int SoundClock::HISTORY;
constexpr long long SoundClock::SHORTEST_SPAN;
constexpr long long SoundClock::LARGEST_JUMP;
constexpr double SoundClock::NANOSECONDS;

SoundClock::SoundClock(double inNominalRate)
    : nominalRate(inNominalRate), history(), nextIndex(0), origin(), offset(0.0),
      nanosecondsPerFrame(NANOSECONDS / inNominalRate), restartCount(0)
{
}

void SoundClock::add(const SoundTimestamp &timestamp)
{
    if (isKnown())
    {
        const long long error =
            timestamp.getNanoTime() - getNanoTimeOf(static_cast<double>(timestamp.getFramePosition()));
        if (error > LARGEST_JUMP || error < -LARGEST_JUMP)
        {
            history.clear();
            nextIndex = 0;
            restartCount++;
        }
    }
    if (history.size() < HISTORY)
    {
        history.add(timestamp);
    }
    else
    {
        history.set(nextIndex, timestamp);
        nextIndex = (nextIndex + 1) % HISTORY;
    }
    fit();
}

// The sums are of the differences with the oldest timestamp, so that they keep
// the nanoseconds
void SoundClock::fit()
{
    const long size = history.size();
    origin = history.get(size < HISTORY ? 0 : nextIndex);
    double frameSum = 0.0;
    double timeSum = 0.0;
    double newest = 0.0;
    for (long i = 0; i < size; i++)
    {
        const double time = static_cast<double>(history.get(i).getNanoTime() - origin.getNanoTime());
        frameSum += static_cast<double>(history.get(i).getFramePosition() - origin.getFramePosition());
        timeSum += time;
        newest = java::Math::max(newest, time);
    }
    const double frameMean = frameSum / static_cast<double>(size);
    const double timeMean = timeSum / static_cast<double>(size);
    double squares = 0.0;
    double products = 0.0;
    for (long i = 0; i < size; i++)
    {
        const double frame =
            static_cast<double>(history.get(i).getFramePosition() - origin.getFramePosition()) - frameMean;
        squares += frame * frame;
        products += frame * (static_cast<double>(history.get(i).getNanoTime() - origin.getNanoTime()) - timeMean);
    }
    const bool isLong = newest >= static_cast<double>(SHORTEST_SPAN) && squares > 0.0;
    nanosecondsPerFrame = isLong ? products / squares : NANOSECONDS / nominalRate;
    offset = timeMean - frameMean * nanosecondsPerFrame;
}

bool SoundClock::isKnown() const
{
    return history.size() > 0;
}

long long SoundClock::getNanoTimeOf(double frame) const
{
    if (!isKnown())
    {
        return 0;
    }
    const double elapsed = offset + (frame - static_cast<double>(origin.getFramePosition())) * nanosecondsPerFrame;
    return origin.getNanoTime() + static_cast<long long>(java::Math::floor(elapsed + 0.5));
}

double SoundClock::getFrameAt(long long nanoTime) const
{
    if (!isKnown())
    {
        return 0.0;
    }
    const double elapsed = static_cast<double>(nanoTime - origin.getNanoTime()) - offset;
    return static_cast<double>(origin.getFramePosition()) + elapsed / nanosecondsPerFrame;
}

double SoundClock::getSampleRate() const
{
    return NANOSECONDS / nanosecondsPerFrame;
}

double SoundClock::getDrift() const
{
    return (getSampleRate() / nominalRate - 1.0) * 1.0e6;
}

long long SoundClock::getRestartCount() const
{
    return restartCount;
}
