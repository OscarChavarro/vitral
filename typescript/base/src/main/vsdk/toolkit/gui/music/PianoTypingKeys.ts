import { KeyEvent } from "../KeyEvent.js";

/**
Port of `vsdk.toolkit.gui.music.PianoTypingKeys`.

The keys of the keyboard of a computer that play the ones of a piano, as the programs of music use them since the
trackers: two rows for each octave, the white keys in the lower one and the black ones in the upper one, from Z for the
first C and from Q for the next one
*/
export class PianoTypingKeys {
    private static readonly LOWER_OCTAVE = "ZSXDCVGBHNJM,L.";
    private static readonly UPPER_OCTAVE = "Q2W3ER5T6Y7UI9O0P";
    private static readonly KEYS_OF_OCTAVE = 12;

    private constructor() {}

    /// The semitones that they reach over the first C, with it
    public static getSemitoneCount(): number {
        return PianoTypingKeys.KEYS_OF_OCTAVE + PianoTypingKeys.UPPER_OCTAVE.length;
    }

    /**
    The semitones from the first C to the key that an event plays, or -1
    */
    public static findSemitone(e: KeyEvent): number {
        const letter = PianoTypingKeys.letterOf(e.getKeycode());
        if (letter === " ") {
            return -1;
        }
        const upper = PianoTypingKeys.UPPER_OCTAVE.indexOf(letter);
        return upper >= 0 ? PianoTypingKeys.KEYS_OF_OCTAVE + upper : PianoTypingKeys.LOWER_OCTAVE.indexOf(letter);
    }

    /**
    What is written in the key that plays a semitone from the first C, or an empty text
    */
    public static getLetter(semitone: number): string {
        if (semitone < 0 || semitone >= PianoTypingKeys.getSemitoneCount()) {
            return "";
        }
        const index = semitone < PianoTypingKeys.KEYS_OF_OCTAVE ? semitone : semitone - PianoTypingKeys.KEYS_OF_OCTAVE;
        return (
            semitone < PianoTypingKeys.KEYS_OF_OCTAVE ? PianoTypingKeys.LOWER_OCTAVE : PianoTypingKeys.UPPER_OCTAVE
        ).substring(index, index + 1);
    }

    private static letterOf(keycode: number): string {
        if (keycode >= KeyEvent.KEY_A && keycode <= KeyEvent.KEY_Z) {
            return String.fromCharCode("A".charCodeAt(0) + keycode - KeyEvent.KEY_A);
        }
        if (keycode >= KeyEvent.KEY_a && keycode <= KeyEvent.KEY_z) {
            return String.fromCharCode("A".charCodeAt(0) + keycode - KeyEvent.KEY_a);
        }
        if (keycode >= KeyEvent.KEY_0 && keycode <= KeyEvent.KEY_9) {
            return String.fromCharCode("0".charCodeAt(0) + keycode - KeyEvent.KEY_0);
        }
        return keycode === KeyEvent.KEY_COMMA ? "," : keycode === KeyEvent.KEY_PERIOD ? "." : " ";
    }
}
