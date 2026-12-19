package vsdk.toolkit.gui.music;

import vsdk.toolkit.gui.music.pianoroll.PianoRollBox;
import vsdk.toolkit.media.music.GeneralMidi;

/**
Where the keys of the keyboard of a piano are, from a C to another one, in a rectangle of pixels: as many octaves as fit
with keys that the pointer can take, and never more than seven
*/
public final class PianoKeyboard
{
    public static final int FIRST_KEY = 24;
    public static final int LAST_KEY = 108;

    private static final int KEYS_OF_OCTAVE = 12;
    private static final int WHITE_KEYS_OF_OCTAVE = 7;
    private static final double MINIMUM_KEY_WIDTH = 14.0;
    /// The part of a white key that a black one has in each direction
    private static final double BLACK_KEY_WIDTH = 0.62;
    private static final double BLACK_KEY_HEIGHT = 0.62;
    /// The white keys before each key of an octave; a black one is over the side of the next one
    private static final int[] WHITE_KEYS_BEFORE = { 0, 1, 1, 2, 2, 3, 4, 4, 5, 5, 6, 6 };

    private final PianoRollBox box;
    private final int firstKey;
    private final int lastKey;
    private final double keyWidth;

    /**
    @param key one that is seen, near the middle when not all of them fit
    */
    public PianoKeyboard(PianoRollBox inBox, int key)
    {
        box = inBox;
        final int whole = (LAST_KEY - FIRST_KEY) / KEYS_OF_OCTAVE;
        final int fitting = (int)Math.floor((box.getWidth() / MINIMUM_KEY_WIDTH - 1.0) / WHITE_KEYS_OF_OCTAVE);
        final int octaves = Math.max(1, Math.min(whole, fitting));
        final int octave = (key - FIRST_KEY) / KEYS_OF_OCTAVE - (octaves - 1) / 2;
        firstKey = FIRST_KEY + KEYS_OF_OCTAVE * Math.max(0, Math.min(whole - octaves, octave));
        lastKey = firstKey + KEYS_OF_OCTAVE * octaves;
        keyWidth = box.getWidth() / (WHITE_KEYS_OF_OCTAVE * octaves + 1);
    }

    public PianoRollBox getBox()
    {
        return box;
    }

    public int getFirstKey()
    {
        return firstKey;
    }

    public int getLastKey()
    {
        return lastKey;
    }

    /**
    The rectangle of a key between the first one and the last one; the black keys are over the white ones
    */
    public PianoRollBox getKeyBox(int key)
    {
        final int place = key - firstKey;
        final int before = WHITE_KEYS_OF_OCTAVE * (place / KEYS_OF_OCTAVE) + WHITE_KEYS_BEFORE[place % KEYS_OF_OCTAVE];
        final double x = box.getX() + before * keyWidth;
        if ( GeneralMidi.isBlackKey(key) ) {
            final double width = BLACK_KEY_WIDTH * keyWidth;
            return new PianoRollBox(x - 0.5 * width, box.getY(), width, BLACK_KEY_HEIGHT * box.getHeight());
        }
        return new PianoRollBox(x, box.getY(), keyWidth, box.getHeight());
    }

    /**
    The key at a point, or -1
    */
    public int findKey(double x, double y)
    {
        int found = -1;
        for ( int key = firstKey; key <= lastKey; key++ ) {
            if ( (found < 0 || GeneralMidi.isBlackKey(key)) && getKeyBox(key).contains(x, y) ) {
                found = key;
            }
        }
        return found;
    }
}
