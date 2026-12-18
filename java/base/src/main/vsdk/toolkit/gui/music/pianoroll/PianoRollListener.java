package vsdk.toolkit.gui.music.pianoroll;

/**
Who wants to know what the user does in a `PianoRoll`
*/
public interface PianoRollListener
{
    /**
    The user chose a note or a marker
    @param event the index of its event in the music
    */
    void eventPicked(int event);

    /**
    The user wants to hear the music in another output and the controller has
    only one: the answer, later or never, is `PianoRollController.setOutputs` or
    `refuseOutputs`
    */
    void outputsRequested();
}
