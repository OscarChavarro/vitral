#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/media/music/synthesis/FmInstrument.h"

FmInstrument::FmInstrument()
    : name(), fixedKey(NO_FIXED_KEY), firstVoice(), secondVoice(), doubleVoice(FALSE), detune(0.0)
{
}

FmInstrument::FmInstrument(const String &inName, int inFixedKey, const FmVoice &inFirstVoice,
                           const FmVoice &inSecondVoice, BOOLEAN inDoubleVoice, double inDetune)
    : name(inName), fixedKey(inFixedKey), firstVoice(inFirstVoice), secondVoice(inSecondVoice),
      doubleVoice(inDoubleVoice), detune(inDetune)
{
}

BOOLEAN FmInstrument::hasFixedKey() const
{
    return fixedKey != NO_FIXED_KEY;
}
