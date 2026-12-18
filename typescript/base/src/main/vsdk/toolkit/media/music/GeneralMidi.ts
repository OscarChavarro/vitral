/**
Port of `vsdk.toolkit.media.music.GeneralMidi`.

What the numbers of a MIDI sequence mean in General MIDI (level 1): the
instrument of each program, the percussion of each key of the channel 9 (the
tenth one), and the values of a channel before any event
changes them. `MidiEventController` has the controllers.

The programs, the keys and the channels are counted from 0, as the bytes of
the events; the lists of General MIDI count the programs and the channels
from 1.
*/
export class GeneralMidi {
    public static readonly CHANNELS = 16;
    public static readonly PROGRAMS = 128;
    public static readonly KEYS = 128;

    /// The channel whose keys are percussion instruments
    public static readonly PERCUSSION_CHANNEL = 9;
    public static readonly FIRST_PERCUSSION_KEY = 35;
    public static readonly LAST_PERCUSSION_KEY = 81;
    public static readonly DEFAULT_VOLUME = 100;
    public static readonly CENTERED_PAN = 64;
    public static readonly FULL_EXPRESSION = 127;
    public static readonly LAST_VALUE = 127;

    /// The bend of a wheel that is not moved, from 0 to 16383
    public static readonly CENTERED_BEND = 8192;

    /// The semitones that the pitch bend moves at most, up or down
    public static readonly BEND_RANGE = 2;
    private static readonly KEYS_OF_OCTAVE = 12;

    private static readonly KEY_NAMES: readonly string[] = [
        "C",
        "C#",
        "D",
        "D#",
        "E",
        "F",
        "F#",
        "G",
        "G#",
        "A",
        "A#",
        "B",
    ];

    private static readonly PROGRAM_NAMES: readonly string[] = [
        "Acoustic Grand Piano",
        "Bright Acoustic Piano",
        "Electric Grand Piano",
        "Honky-tonk Piano",
        "Electric Piano 1",
        "Electric Piano 2",
        "Harpsichord",
        "Clavinet",
        "Celesta",
        "Glockenspiel",
        "Music Box",
        "Vibraphone",
        "Marimba",
        "Xylophone",
        "Tubular Bells",
        "Dulcimer",
        "Drawbar Organ",
        "Percussive Organ",
        "Rock Organ",
        "Church Organ",
        "Reed Organ",
        "Accordion",
        "Harmonica",
        "Tango Accordion",
        "Acoustic Guitar (nylon)",
        "Acoustic Guitar (steel)",
        "Electric Guitar (jazz)",
        "Electric Guitar (clean)",
        "Electric Guitar (muted)",
        "Overdriven Guitar",
        "Distortion Guitar",
        "Guitar Harmonics",
        "Acoustic Bass",
        "Electric Bass (finger)",
        "Electric Bass (pick)",
        "Fretless Bass",
        "Slap Bass 1",
        "Slap Bass 2",
        "Synth Bass 1",
        "Synth Bass 2",
        "Violin",
        "Viola",
        "Cello",
        "Contrabass",
        "Tremolo Strings",
        "Pizzicato Strings",
        "Orchestral Harp",
        "Timpani",
        "String Ensemble 1",
        "String Ensemble 2",
        "Synth Strings 1",
        "Synth Strings 2",
        "Choir Aahs",
        "Voice Oohs",
        "Synth Voice",
        "Orchestra Hit",
        "Trumpet",
        "Trombone",
        "Tuba",
        "Muted Trumpet",
        "French Horn",
        "Brass Section",
        "Synth Brass 1",
        "Synth Brass 2",
        "Soprano Sax",
        "Alto Sax",
        "Tenor Sax",
        "Baritone Sax",
        "Oboe",
        "English Horn",
        "Bassoon",
        "Clarinet",
        "Piccolo",
        "Flute",
        "Recorder",
        "Pan Flute",
        "Blown Bottle",
        "Shakuhachi",
        "Whistle",
        "Ocarina",
        "Lead 1 (square)",
        "Lead 2 (sawtooth)",
        "Lead 3 (calliope)",
        "Lead 4 (chiff)",
        "Lead 5 (charang)",
        "Lead 6 (voice)",
        "Lead 7 (fifths)",
        "Lead 8 (bass + lead)",
        "Pad 1 (new age)",
        "Pad 2 (warm)",
        "Pad 3 (polysynth)",
        "Pad 4 (choir)",
        "Pad 5 (bowed)",
        "Pad 6 (metallic)",
        "Pad 7 (halo)",
        "Pad 8 (sweep)",
        "FX 1 (rain)",
        "FX 2 (soundtrack)",
        "FX 3 (crystal)",
        "FX 4 (atmosphere)",
        "FX 5 (brightness)",
        "FX 6 (goblins)",
        "FX 7 (echoes)",
        "FX 8 (sci-fi)",
        "Sitar",
        "Banjo",
        "Shamisen",
        "Koto",
        "Kalimba",
        "Bagpipe",
        "Fiddle",
        "Shanai",
        "Tinkle Bell",
        "Agogo",
        "Steel Drums",
        "Woodblock",
        "Taiko Drum",
        "Melodic Tom",
        "Synth Drum",
        "Reverse Cymbal",
        "Guitar Fret Noise",
        "Breath Noise",
        "Seashore",
        "Bird Tweet",
        "Telephone Ring",
        "Helicopter",
        "Applause",
        "Gunshot",
    ];

    private static readonly PERCUSSION_NAMES: readonly string[] = [
        "Acoustic Bass Drum",
        "Bass Drum 1",
        "Side Stick",
        "Acoustic Snare",
        "Hand Clap",
        "Electric Snare",
        "Low Floor Tom",
        "Closed Hi-Hat",
        "High Floor Tom",
        "Pedal Hi-Hat",
        "Low Tom",
        "Open Hi-Hat",
        "Low-Mid Tom",
        "Hi-Mid Tom",
        "Crash Cymbal 1",
        "High Tom",
        "Ride Cymbal 1",
        "Chinese Cymbal",
        "Ride Bell",
        "Tambourine",
        "Splash Cymbal",
        "Cowbell",
        "Crash Cymbal 2",
        "Vibraslap",
        "Ride Cymbal 2",
        "Hi Bongo",
        "Low Bongo",
        "Mute Hi Conga",
        "Open Hi Conga",
        "Low Conga",
        "High Timbale",
        "Low Timbale",
        "High Agogo",
        "Low Agogo",
        "Cabasa",
        "Maracas",
        "Short Whistle",
        "Long Whistle",
        "Short Guiro",
        "Long Guiro",
        "Claves",
        "Hi Wood Block",
        "Low Wood Block",
        "Mute Cuica",
        "Open Cuica",
        "Mute Triangle",
        "Open Triangle",
    ];

    private constructor() {}

    /**
    The instrument of a program, from 0
    */
    public static getProgramName(program: number): string {
        return program >= 0 && program < GeneralMidi.PROGRAMS ? GeneralMidi.PROGRAM_NAMES[program]! : "";
    }

    /**
    The percussion instrument of a key of PERCUSSION_CHANNEL, or an empty name
    */
    public static getPercussionName(key: number): string {
        return key >= GeneralMidi.FIRST_PERCUSSION_KEY && key <= GeneralMidi.LAST_PERCUSSION_KEY
            ? GeneralMidi.PERCUSSION_NAMES[key - GeneralMidi.FIRST_PERCUSSION_KEY]!
            : "";
    }

    /**
    The note of a key with its octave: C4, the middle C, is the key 60
    */
    public static getNoteName(key: number): string {
        return (
            GeneralMidi.KEY_NAMES[key % GeneralMidi.KEYS_OF_OCTAVE]! +
            (Math.trunc(key / GeneralMidi.KEYS_OF_OCTAVE) - 1)
        );
    }

    /**
    The name of a key of a channel: its note, or its percussion instrument
    */
    public static getKeyName(channel: number, key: number): string {
        const percussion = channel === GeneralMidi.PERCUSSION_CHANNEL ? GeneralMidi.getPercussionName(key) : "";
        return percussion === "" ? GeneralMidi.getNoteName(key) : percussion;
    }

    /**
    Whether a key is a black one of the keyboard of a piano
    */
    public static isBlackKey(key: number): boolean {
        return GeneralMidi.KEY_NAMES[key % GeneralMidi.KEYS_OF_OCTAVE]!.length > 1;
    }
}
