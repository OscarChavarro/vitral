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
    fill(samples: Int16Array, frames: number): void;
}
