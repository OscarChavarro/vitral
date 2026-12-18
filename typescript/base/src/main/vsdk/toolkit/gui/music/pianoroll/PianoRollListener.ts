/**
Port of `vsdk.toolkit.gui.music.pianoroll.PianoRollListener`.

Who wants to know what the user does in a `PianoRoll`
*/
export interface PianoRollListener {
    /**
    The user chose a note or a marker
    @param event the index of its event in the music
    */
    eventPicked(event: number): void;

    /**
    The user wants to hear the music in another output and the controller has
    only one: the answer, later or never, is `PianoRollController.setOutputs` or
    `refuseOutputs`
    */
    outputsRequested(): void;
}
