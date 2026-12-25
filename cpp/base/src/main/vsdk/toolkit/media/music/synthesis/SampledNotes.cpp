#include "vsdk/toolkit/media/music/GeneralMidi.h"
#include "vsdk/toolkit/media/music/synthesis/SampledInstrument.h"
#include "vsdk/toolkit/media/music/synthesis/SampledInstrumentBank.h"
#include "vsdk/toolkit/media/music/synthesis/SampledNotes.h"
#include "vsdk/toolkit/media/music/synthesis/SampledRegion.h"
#include "vsdk/toolkit/media/music/synthesis/SampledSynthesizerVoice.h"

SampledNotes::SampledNotes(const SampledInstrumentBank &inBank, SampledSynthesizerVoice *inVoicesRef, int inVoiceCount)
    : MidiNotes(inVoiceCount), bank(inBank), voicesRef(inVoicesRef)
{
}

PlayedVoice &SampledNotes::getPlayedVoice(int index) const
{
    return voicesRef[index];
}

void SampledNotes::startNote(int channel, int key, int velocity)
{
    const bool percussion = channel == GeneralMidi::PERCUSSION_CHANNEL;
    /// BORROW: result of `SampledInstrumentBank::getProgram`, result of
    /// `SampledInstrumentBank::getPercussion`; valid in this function; never deleted here.
    const SampledInstrument *instrumentRef = percussion ? bank.getPercussion(key) : bank.getProgram(getProgram(channel));
    if (instrumentRef == nullptr)
    {
        return;
    }
    const SampledRegion &region = instrumentRef->getRegionOfKey(key);
    const int place = takeVoice(channel, key, velocity, false);
    voicesRef[place].start(region, region.pitchOf(key), getBend(channel), percussion);
    settleVoice(place);
}
