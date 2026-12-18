package vsdk.toolkit.media.music.synthesis;

import java.util.ArrayList;

/**
The instruments of an `FmSynthesizer`: one for each program, and one for each
key of the percussion from a first one on
*/
public final class FmInstrumentBank
{
    private final ArrayList<FmInstrument> programs;
    private final ArrayList<FmInstrument> percussions;
    private final int firstPercussionKey;

    public FmInstrumentBank(ArrayList<FmInstrument> inPrograms, ArrayList<FmInstrument> inPercussions,
                            int inFirstPercussionKey)
    {
        programs = new ArrayList<FmInstrument>(inPrograms);
        percussions = new ArrayList<FmInstrument>(inPercussions);
        firstPercussionKey = inFirstPercussionKey;
    }

    public int getProgramCount()
    {
        return programs.size();
    }

    public FmInstrument getProgram(int program)
    {
        return programs.get(program);
    }

    public int getPercussionCount()
    {
        return percussions.size();
    }

    public boolean hasPercussion(int key)
    {
        return key >= firstPercussionKey && key < firstPercussionKey + percussions.size();
    }

    public int getFirstPercussionKey()
    {
        return firstPercussionKey;
    }

    public FmInstrument getPercussion(int key)
    {
        return percussions.get(key - firstPercussionKey);
    }
}
