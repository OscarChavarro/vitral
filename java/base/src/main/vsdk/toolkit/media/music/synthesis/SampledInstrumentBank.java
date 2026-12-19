package vsdk.toolkit.media.music.synthesis;

import java.util.ArrayList;
import vsdk.toolkit.media.music.GeneralMidi;

/**
The instruments of a synthesizer of samples: the ones that the files of a `SampledInstrumentMap` have. Several programs
may share a file, and so an instrument; the files are given one by one, and a program is silent until its file is there,
so that a music may have only the ones that it plays (`SampledInstrumentMap.getFilesOf`).
*/
public final class SampledInstrumentBank
{
    private final SampledInstrumentMap map;
    private final ArrayList<String> files;
    private final ArrayList<SampledInstrument> instruments;
    private final SampledInstrument[] programs;
    private final SampledInstrument[] percussions;

    /**
    Without any instrument yet
    */
    public SampledInstrumentBank(SampledInstrumentMap inMap)
    {
        map = inMap;
        files = new ArrayList<String>();
        instruments = new ArrayList<SampledInstrument>();
        programs = new SampledInstrument[GeneralMidi.PROGRAMS];
        percussions = new SampledInstrument[GeneralMidi.KEYS];
    }

    public SampledInstrumentMap getMap()
    {
        return map;
    }

    public boolean hasFile(String file)
    {
        for ( int i = 0; i < files.size(); i++ ) {
            if ( files.get(i).equals(file) ) {
                return true;
            }
        }
        return false;
    }

    /**
    The instrument of a file of the map, which had none
    */
    public void addInstrument(String file, SampledInstrument instrument)
    {
        files.add(file);
        instruments.add(instrument);
        for ( int i = 0; i < GeneralMidi.PROGRAMS; i++ ) {
            if ( map.getProgramFile(i).equals(file) ) {
                programs[i] = instrument;
            }
        }
        for ( int i = 0; i < GeneralMidi.KEYS; i++ ) {
            if ( map.getPercussionFile(i).equals(file) ) {
                percussions[i] = instrument;
            }
        }
    }

    public int getInstrumentCount()
    {
        return instruments.size();
    }

    /**
    The file of an instrument, in the order in which they were added
    */
    public String getFile(int index)
    {
        return files.get(index);
    }

    public SampledInstrument getInstrument(int index)
    {
        return instruments.get(index);
    }

    /**
    The instrument of a program, or null
    */
    public SampledInstrument getProgram(int program)
    {
        return programs[program];
    }

    /**
    The instrument of a key of the percussion channel, or null
    */
    public SampledInstrument getPercussion(int key)
    {
        return percussions[key];
    }
}
