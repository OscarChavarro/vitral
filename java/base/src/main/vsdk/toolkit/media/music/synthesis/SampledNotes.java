package vsdk.toolkit.media.music.synthesis;

import vsdk.toolkit.media.music.GeneralMidi;

/**
Plays the messages of the 16 channels of MIDI with the voices of a `SampledSynthesizer` and the instruments of a
`SampledInstrumentBank`: a voice for each note, with the region of its key.
*/
final class SampledNotes extends MidiNotes
{
    private final SampledInstrumentBank bank;
    private final SampledSynthesizerVoice[] voices;

    /**
    @param inVoices the ones of the synthesizer, which keeps them too
    */
    SampledNotes(SampledInstrumentBank inBank, SampledSynthesizerVoice[] inVoices)
    {
        super(inVoices.length);
        bank = inBank;
        voices = inVoices;
    }

    @Override
    protected PlayedVoice getPlayedVoice(int index)
    {
        return voices[index];
    }

    @Override
    protected void startNote(int channel, int key, int velocity)
    {
        final boolean percussion = channel == GeneralMidi.PERCUSSION_CHANNEL;
        final SampledInstrument instrument = percussion ? bank.getPercussion(key) :
            bank.getProgram(getProgram(channel));
        if ( instrument == null ) {
            return;
        }
        final SampledRegion region = instrument.getRegionOfKey(key);
        final int place = takeVoice(channel, key, velocity, false);
        voices[place].start(region, region.pitchOf(key), getBend(channel), percussion);
        settleVoice(place);
    }
}
