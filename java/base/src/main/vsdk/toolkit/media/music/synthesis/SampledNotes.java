package vsdk.toolkit.media.music.synthesis;

import vsdk.toolkit.media.music.GeneralMidi;

/**
Plays the messages of the 16 channels of MIDI with the voices of a `SampledSynthesizer` and the instruments of a
`SampledInstrumentBank`: a voice for each note, with the region of its key.
*/
final class SampledNotes extends MidiNotes
{
    private final SampledInstrumentBank bank;
    /// BORROW: array of voices of the synthesizer that holds this object, and lives as long as it.
    private final SampledSynthesizerVoice[] voicesRef;

    /**
    @param inVoicesRef the ones of the synthesizer, which keeps them too
    */
    /// BORROW: `inVoicesRef`: array of voices of the synthesizer that holds this object; must
    /// outlive it.
    SampledNotes(SampledInstrumentBank inBank, SampledSynthesizerVoice[] inVoicesRef)
    {
        super(inVoicesRef.length);
        bank = inBank;
        voicesRef = inVoicesRef;
    }

    @Override
    protected PlayedVoice getPlayedVoice(int index)
    {
        return voicesRef[index];
    }

    @Override
    protected void startNote(int channel, int key, int velocity)
    {
        final boolean percussion = channel == GeneralMidi.PERCUSSION_CHANNEL;
        /// BORROW: result of `SampledInstrumentBank.getProgram`, result of
        /// `SampledInstrumentBank.getPercussion`; valid in this method.
        final SampledInstrument instrumentRef = percussion ? bank.getPercussion(key) :
            bank.getProgram(getProgram(channel));
        if ( instrumentRef == null ) {
            return;
        }
        final SampledRegion region = instrumentRef.getRegionOfKey(key);
        final int place = takeVoice(channel, key, velocity, false);
        voicesRef[place].start(region, region.pitchOf(key), getBend(channel), percussion);
        settleVoice(place);
    }
}
