package vsdk.toolkit.media.music.synthesis;

import vsdk.toolkit.media.music.GeneralMidi;

/**
Plays the messages of the 16 channels of MIDI with the voices of a synthesizer of FM and the instruments of an
`FmInstrumentBank`: one or two voices for each note, and the percussion of the channel 10.

How a voice sounds is of each synthesizer.
*/
final class FmNotes extends MidiNotes
{
    private final FmInstrumentBank bank;
    /// BORROW: table of voices of the synthesizer that holds this object, and lives as long as it.
    private final FmPlayedVoice[] voicesRef;

    /**
    @param inVoicesRef the ones of the synthesizer, which keeps them too
    */
    /// BORROW: `inVoicesRef`: table of voices of the synthesizer that holds this object; must
    /// outlive it.
    FmNotes(FmInstrumentBank inBank, FmPlayedVoice[] inVoicesRef)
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
        if ( percussion && !bank.hasPercussion(key) ) {
            return;
        }
        final FmInstrument instrument = percussion ? bank.getPercussion(key) : bank.getProgram(getProgram(channel));
        startVoice(instrument, 0, channel, key, velocity);
        if ( instrument.isDoubleVoice() ) {
            startVoice(instrument, 1, channel, key, velocity);
        }
    }

    private void startVoice(FmInstrument instrument, int index, int channel, int key, int velocity)
    {
        final int place = takeVoice(channel, key, velocity, index > 0);
        if ( place == NO_VOICE ) {
            return;
        }
        voicesRef[place].start(instrument.getVoice(index), FmSynthesizer.pitchOf(instrument, index, key),
            getBend(channel));
        settleVoice(place);
    }
}
