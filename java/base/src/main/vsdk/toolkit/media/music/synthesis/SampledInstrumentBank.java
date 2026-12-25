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
    /// OWN: the elements belong to this object; released with it.
    private final ArrayList<SampledInstrument> instruments;
    /// ARENA: elements of the list `instruments` of this bank, or null; released with the bank.
    private final SampledInstrument[] programsRef;
    /// ARENA: elements of the list `instruments` of this bank, or null; released with the bank.
    private final SampledInstrument[] percussionsRef;

    /**
    Without any instrument yet
    */
    public SampledInstrumentBank(SampledInstrumentMap inMap)
    {
        map = inMap;
        files = new ArrayList<String>();
        instruments = new ArrayList<SampledInstrument>();
        programsRef = new SampledInstrument[GeneralMidi.PROGRAMS];
        percussionsRef = new SampledInstrument[GeneralMidi.KEYS];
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
    /// OWN: `instrument`: ownership passes to this bank; released with it.
    public void addInstrument(String file, SampledInstrument instrument)
    {
        files.add(file);
        instruments.add(instrument);
        for ( int i = 0; i < GeneralMidi.PROGRAMS; i++ ) {
            if ( map.getProgramFile(i).equals(file) ) {
                programsRef[i] = instrument;
            }
        }
        for ( int i = 0; i < GeneralMidi.KEYS; i++ ) {
            if ( map.getPercussionFile(i).equals(file) ) {
                percussionsRef[i] = instrument;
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
    /// BORROW (return): instrument owned by this bank, or null; valid while the bank lives.
    public SampledInstrument getProgram(int program)
    {
        return programsRef[program];
    }

    /**
    The instrument of a key of the percussion channel, or null
    */
    /// BORROW (return): instrument owned by this bank, or null; valid while the bank lives.
    public SampledInstrument getPercussion(int key)
    {
        return percussionsRef[key];
    }
}
