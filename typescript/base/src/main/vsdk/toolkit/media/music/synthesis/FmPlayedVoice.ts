import type { FmVoice } from "./FmVoice.js";
import { PlayedVoice } from "./PlayedVoice.js";

/**
Port of `vsdk.toolkit.media.music.synthesis.FmPlayedVoice`.

A voice of a synthesizer of FM, which plays one of the voices of the instrument of a note: `FmNotes` gives it the notes.

Its loss of `setLoss` is taken from the operators that are heard, since the level of a modulator is the color of the
sound. The modulator that is heard loses the greater of its level and this loss, not both, as the sound driver of Doom
does.
*/
export abstract class FmPlayedVoice extends PlayedVoice {
    /**
    Starts the note, instead of the one that it had
    @param pitch the semitones from the key 0 to what sounds, with the tuning of the voice and without the bend
    @param bend the semitones of the pitch bend of the channel
    */
    public abstract start(data: FmVoice, pitch: number, bend: number): void;
}
