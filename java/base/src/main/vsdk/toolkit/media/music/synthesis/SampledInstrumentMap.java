package vsdk.toolkit.media.music.synthesis;

import vsdk.toolkit.media.music.GeneralMidi;

/**
Which file of samples plays each instrument of General MIDI, for a synthesizer
of sampled instruments: the patches of the Gravis UltraSound, or the ones of
Timidity, whose configuration says the same. The names have no extension, and
an empty one is an instrument without a file.
*/
public final class SampledInstrumentMap
{
    private final String[] programFiles;
    private final String[] percussionFiles;

    /**
    A map without any file
    */
    public SampledInstrumentMap()
    {
        programFiles = new String[GeneralMidi.PROGRAMS];
        percussionFiles = new String[GeneralMidi.KEYS];
        for ( int i = 0; i < programFiles.length; i++ ) {
            programFiles[i] = "";
        }
        for ( int i = 0; i < percussionFiles.length; i++ ) {
            percussionFiles[i] = "";
        }
    }

    public String getProgramFile(int program)
    {
        return programFiles[program];
    }

    public void setProgramFile(int program, String file)
    {
        programFiles[program] = file;
    }

    /**
    The file of a key of the percussion channel
    */
    public String getPercussionFile(int key)
    {
        return percussionFiles[key];
    }

    public void setPercussionFile(int key, String file)
    {
        percussionFiles[key] = file;
    }
}
