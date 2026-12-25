package vsdk.toolkit.media.music;

import vsdk.toolkit.media.sound.SoundDevice;

/**
A `MidiOutput` made of a synthesizer, and the device that asks for its samples
*/
public final class MidiDeviceOutput implements MidiOutput
{
    private final String name;
    private final MidiSynthesizer synthesizer;
    private final SoundDevice device;

    public MidiDeviceOutput(String inName, MidiSynthesizer inSynthesizer, SoundDevice inDevice)
    {
        name = inName;
        synthesizer = inSynthesizer;
        device = inDevice;
    }

    @Override
    public String getName()
    {
        return name;
    }

    /// OWN (return): new object; the caller holds it.
    @Override
    public MidiEngine createEngine(MidiSequence sequence)
    {
        return new MidiSequencer(sequence, synthesizer, device);
    }
}
