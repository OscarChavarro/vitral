#include "vsdk/toolkit/media/music/synthesis/FmPlayedVoice.h"

FmPlayedVoice::FmPlayedVoice() : released(true), channel(0), key(0), velocity(0), order(0), second(false)
{
}

FmPlayedVoice::~FmPlayedVoice()
{
}

void FmPlayedVoice::take(int inChannel, int inKey, int inVelocity, int inOrder, bool inSecond)
{
    released = false;
    channel = inChannel;
    key = inKey;
    velocity = inVelocity;
    order = inOrder;
    second = inSecond;
}

void FmPlayedVoice::release()
{
    released = true;
    releaseOperators();
}
