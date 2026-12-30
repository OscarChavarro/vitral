#include "java/lang/IllegalArgumentException.h"
#include "vsdk/toolkit/media/sound/ImpulseResponse.h"

ImpulseResponse::ImpulseResponse() : taps()
{
}

void ImpulseResponse::addTap(long long delay, double gain)
{
    if (delay < 0)
    {
        throw java::IllegalArgumentException("ImpulseResponse: a delay can not be negative");
    }
    taps.add(Tap(delay, gain));
}

int ImpulseResponse::getTapCount() const
{
    return static_cast<int>(taps.size());
}

long long ImpulseResponse::getDelay(int tap) const
{
    return taps.get(tap).getDelay();
}

double ImpulseResponse::getGain(int tap) const
{
    return taps.get(tap).getGain();
}

long long ImpulseResponse::getLongestDelay() const
{
    long long longest = 0;
    for (long i = 0; i < taps.size(); i++)
    {
        longest = taps.get(i).getDelay() > longest ? taps.get(i).getDelay() : longest;
    }
    return longest;
}
