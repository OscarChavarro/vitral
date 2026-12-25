/**
Port of `vsdk.toolkit.media.sound.SoundSource`.

What gives its samples to a `SoundDevice` while they are heard: one sound
(`StreamedPcmSoundOutput`), or a mixer of several ones
*/
export interface SoundSource {
    /**
    Writes the next frames, of signed samples of 16 bits, one for each channel
    of the device, one after the other. It has to write every sample, 0 for
    the silence.
    */
    /// BORROW: `samplesRef`: valid during the call
    fill(samplesRef: Int16Array, frames: number): void;

    /**
    Whether what it gives depends on what happens while it is heard, as the
    sounds of a game: it is asked as late as possible, so that they are heard
    soon. A sound that is known whole is not live: the device may take as much
    of it as it wants when it starts, so that nothing is lost.

    TypeScript port note: an interface has no default here, so each source
    says it.
    */
    isLive(): boolean;
}
