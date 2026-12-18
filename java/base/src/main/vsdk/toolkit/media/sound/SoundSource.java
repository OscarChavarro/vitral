package vsdk.toolkit.media.sound;

/**
What gives its samples to a `SoundDevice` while they are heard: one sound
(`StreamedPcmSoundOutput`), or a mixer of several ones
*/
public interface SoundSource
{
    /**
    Writes the next frames, of signed samples of 16 bits, one for each channel
    of the device, one after the other. It is called from the thread of the
    device, and has to write every sample, 0 for the silence.
    */
    void fill(short[] samples, int frames);
}
