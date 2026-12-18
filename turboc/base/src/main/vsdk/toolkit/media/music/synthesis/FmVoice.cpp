#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/media/music/synthesis/FmVoice.h"

FmVoice::FmVoice() : modulator(), carrier(), feedback(0), additive(FALSE), keyOffset(0)
{
}

FmVoice::FmVoice(const FmOperator &inModulator, const FmOperator &inCarrier, int inFeedback, BOOLEAN inAdditive,
                 int inKeyOffset)
    : modulator(inModulator), carrier(inCarrier), feedback(inFeedback), additive(inAdditive), keyOffset(inKeyOffset)
{
}
