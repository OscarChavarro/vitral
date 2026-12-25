package vsdk.toolkit.gui.music;

import vsdk.toolkit.gui.KeyEvent;

/**
The keys of the keyboard of a computer that play the ones of a piano, as the programs of music use them since the
trackers: two rows for each octave, the white keys in the lower one and the black ones in the upper one, from Z for the
first C and from Q for the next one
*/
public final class PianoTypingKeys
{
    private static final String LOWER_OCTAVE = "ZSXDCVGBHNJM,L.";
    private static final String UPPER_OCTAVE = "Q2W3ER5T6Y7UI9O0P";
    private static final int KEYS_OF_OCTAVE = 12;

    private PianoTypingKeys()
    {
    }

    /// The semitones that they reach over the first C, with it
    public static int getSemitoneCount()
    {
        return KEYS_OF_OCTAVE + UPPER_OCTAVE.length();
    }

    /**
    The semitones from the first C to the key that an event plays, or -1
    */
    public static int findSemitone(KeyEvent e)
    {
        final char letter = letterOf(e.getKeycode());
        if ( letter == ' ' ) {
            return -1;
        }
        final int upper = UPPER_OCTAVE.indexOf(letter);
        return upper >= 0 ? KEYS_OF_OCTAVE + upper : LOWER_OCTAVE.indexOf(letter);
    }

    /**
    What is written in the key that plays a semitone from the first C, or an empty text
    */
    public static String getLetter(int semitone)
    {
        if ( semitone < 0 || semitone >= getSemitoneCount() ) {
            return "";
        }
        final int index = semitone < KEYS_OF_OCTAVE ? semitone : semitone - KEYS_OF_OCTAVE;
        return (semitone < KEYS_OF_OCTAVE ? LOWER_OCTAVE : UPPER_OCTAVE).substring(index, index + 1);
    }

    private static char letterOf(int keycode)
    {
        if ( keycode >= KeyEvent.KEY_A && keycode <= KeyEvent.KEY_Z ) {
            return (char)('A' + keycode - KeyEvent.KEY_A);
        }
        if ( keycode >= KeyEvent.KEY_a && keycode <= KeyEvent.KEY_z ) {
            return (char)('A' + keycode - KeyEvent.KEY_a);
        }
        if ( keycode >= KeyEvent.KEY_0 && keycode <= KeyEvent.KEY_9 ) {
            return (char)('0' + keycode - KeyEvent.KEY_0);
        }
        return keycode == KeyEvent.KEY_COMMA ? ',' : keycode == KeyEvent.KEY_PERIOD ? '.' : ' ';
    }
}
