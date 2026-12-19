#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/media/music/synthesis/FmPlayedVoice.h"

FmPlayedVoice::FmPlayedVoice() : released(TRUE), channel(0), key(0), velocity(0), order(0), second(FALSE)
{
}

FmPlayedVoice::~FmPlayedVoice()
{
}

void FmPlayedVoice::take(int inChannel, int inKey, int inVelocity, long inOrder, BOOLEAN inSecond)
{
    released = FALSE;
    channel = inChannel;
    key = inKey;
    velocity = inVelocity;
    order = inOrder;
    second = inSecond;
}

void FmPlayedVoice::release()
{
    released = TRUE;
    releaseOperators();
}
