package vsdk.toolkit.media.music;

/**
One of the ways of hearing a music, with a name for the user
*/
public interface MidiOutput
{
    String getName();

    /**
    What plays a sequence in this output, silent yet
    */
    MidiEngine createEngine(MidiSequence sequence);
}
