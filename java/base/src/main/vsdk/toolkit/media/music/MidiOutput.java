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
    /// OWN (return): new object; the caller holds it.
    MidiEngine createEngine(MidiSequence sequence);
}
