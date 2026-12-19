import { GeneralMidi } from "../../media/music/GeneralMidi.js";
import { PianoRollBox } from "./pianoroll/PianoRollBox.js";

/**
Port of `vsdk.toolkit.gui.music.PianoKeyboard`.

Where the keys of the keyboard of a piano are, from a C to another one, in a rectangle of pixels: as many octaves as fit
with keys that the pointer can take, and never more than seven
*/
export class PianoKeyboard {
    public static readonly FIRST_KEY = 24;
    public static readonly LAST_KEY = 108;

    private static readonly KEYS_OF_OCTAVE = 12;
    private static readonly WHITE_KEYS_OF_OCTAVE = 7;
    private static readonly MINIMUM_KEY_WIDTH = 14.0;
    /// The part of a white key that a black one has in each direction
    private static readonly BLACK_KEY_WIDTH = 0.62;
    private static readonly BLACK_KEY_HEIGHT = 0.62;
    /// The white keys before each key of an octave; a black one is over the side of the next one
    private static readonly WHITE_KEYS_BEFORE = [0, 1, 1, 2, 2, 3, 4, 4, 5, 5, 6, 6];

    private readonly box: PianoRollBox;
    private readonly firstKey: number;
    private readonly lastKey: number;
    private readonly keyWidth: number;

    /**
    @param key one that is seen, near the middle when not all of them fit
    */
    public constructor(inBox: PianoRollBox, key: number) {
        this.box = inBox;
        const whole = (PianoKeyboard.LAST_KEY - PianoKeyboard.FIRST_KEY) / PianoKeyboard.KEYS_OF_OCTAVE;
        const fitting = Math.floor(
            (this.box.getWidth() / PianoKeyboard.MINIMUM_KEY_WIDTH - 1.0) / PianoKeyboard.WHITE_KEYS_OF_OCTAVE,
        );
        const octaves = Math.max(1, Math.min(whole, fitting));
        const octave =
            Math.trunc((key - PianoKeyboard.FIRST_KEY) / PianoKeyboard.KEYS_OF_OCTAVE) - Math.trunc((octaves - 1) / 2);
        this.firstKey =
            PianoKeyboard.FIRST_KEY + PianoKeyboard.KEYS_OF_OCTAVE * Math.max(0, Math.min(whole - octaves, octave));
        this.lastKey = this.firstKey + PianoKeyboard.KEYS_OF_OCTAVE * octaves;
        this.keyWidth = this.box.getWidth() / (PianoKeyboard.WHITE_KEYS_OF_OCTAVE * octaves + 1);
    }

    public getBox(): PianoRollBox {
        return this.box;
    }

    public getFirstKey(): number {
        return this.firstKey;
    }

    public getLastKey(): number {
        return this.lastKey;
    }

    /**
    The rectangle of a key between the first one and the last one; the black keys are over the white ones
    */
    public getKeyBox(key: number): PianoRollBox {
        const place = key - this.firstKey;
        const before =
            PianoKeyboard.WHITE_KEYS_OF_OCTAVE * Math.trunc(place / PianoKeyboard.KEYS_OF_OCTAVE) +
            PianoKeyboard.WHITE_KEYS_BEFORE[place % PianoKeyboard.KEYS_OF_OCTAVE]!;
        const x = this.box.getX() + before * this.keyWidth;
        if (GeneralMidi.isBlackKey(key)) {
            const width = PianoKeyboard.BLACK_KEY_WIDTH * this.keyWidth;
            return new PianoRollBox(
                x - 0.5 * width,
                this.box.getY(),
                width,
                PianoKeyboard.BLACK_KEY_HEIGHT * this.box.getHeight(),
            );
        }
        return new PianoRollBox(x, this.box.getY(), this.keyWidth, this.box.getHeight());
    }

    /**
    The key at a point, or -1
    */
    public findKey(x: number, y: number): number {
        let found = -1;
        for (let key = this.firstKey; key <= this.lastKey; key++) {
            if ((found < 0 || GeneralMidi.isBlackKey(key)) && this.getKeyBox(key).contains(x, y)) {
                found = key;
            }
        }
        return found;
    }
}
