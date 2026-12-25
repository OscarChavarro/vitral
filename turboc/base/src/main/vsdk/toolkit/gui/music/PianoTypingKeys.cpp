#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/gui/KeyEvent.h"
#include "vsdk/toolkit/gui/music/PianoTypingKeys.h"

/// BORROW: string constant; never deleted.
static const char *const LOWER_OCTAVE = "ZSXDCVGBHNJM,L.";
/// BORROW: string constant; never deleted.
static const char *const UPPER_OCTAVE = "Q2W3ER5T6Y7UI9O0P";
static const int KEYS_OF_OCTAVE = 12;

PianoTypingKeys::PianoTypingKeys()
{
}

int PianoTypingKeys::getSemitoneCount()
{
    const String upper(UPPER_OCTAVE);

    return KEYS_OF_OCTAVE + upper.length();
}

int PianoTypingKeys::findSemitone(const KeyEvent &e)
{
    const String lower(LOWER_OCTAVE);
    const String upper(UPPER_OCTAVE);
    const char letter = letterOf(e.getKeycode());

    if (letter == ' ')
    {
        return -1;
    }
    const int found = upper.indexOf(letter);
    return found >= 0 ? KEYS_OF_OCTAVE + found : lower.indexOf(letter);
}

String PianoTypingKeys::getLetter(int semitone)
{
    if (semitone < 0 || semitone >= getSemitoneCount())
    {
        return "";
    }
    const String letters(semitone < KEYS_OF_OCTAVE ? LOWER_OCTAVE : UPPER_OCTAVE);
    const int index = semitone < KEYS_OF_OCTAVE ? semitone : semitone - KEYS_OF_OCTAVE;
    return letters.substring(index, index + 1);
}

char PianoTypingKeys::letterOf(int keycode)
{
    if (keycode >= KeyEvent::KEY_A && keycode <= KeyEvent::KEY_Z)
    {
        return (char)('A' + keycode - KeyEvent::KEY_A);
    }
    if (keycode >= KeyEvent::KEY_a && keycode <= KeyEvent::KEY_z)
    {
        return (char)('A' + keycode - KeyEvent::KEY_a);
    }
    if (keycode >= KeyEvent::KEY_0 && keycode <= KeyEvent::KEY_9)
    {
        return (char)('0' + keycode - KeyEvent::KEY_0);
    }
    return keycode == KeyEvent::KEY_COMMA ? ',' : keycode == KeyEvent::KEY_PERIOD ? '.' : ' ';
}
