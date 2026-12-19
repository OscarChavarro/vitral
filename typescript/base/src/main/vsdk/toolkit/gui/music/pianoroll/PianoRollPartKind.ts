/**
Port of `vsdk.toolkit.gui.music.pianoroll.PianoRollPartKind`.

The kinds of the parts of a `PianoRoll` that the pointer touches (`PianoRollPart`)
*/
export enum PianoRollPartKind {
    NONE,
    // The bar of the tracks
    SHOW_ALL,

    SHOW_NONE,

    TRACK,

    VERTICAL_LAYOUT,
    // The mixer
    VOLUME,

    PAN,

    VOLUME_VALUE,

    PAN_VALUE,

    MUTE,

    SOLO,

    MIXER_SCROLL,

    MIXER,
    // The bar of the roll
    PLAY,

    STOP,

    TIME_ZOOM_OUT,

    TIME_ZOOM_IN,

    KEY_ZOOM_OUT,

    KEY_ZOOM_IN,

    FIT,

    FOLLOW,

    OUTPUT,
    // The roll
    RULER,

    KEYS,

    NOTES,

    NOTE,

    MARKERS,

    MARKER,

    TIME_SCROLL,

    KEY_SCROLL,
}
