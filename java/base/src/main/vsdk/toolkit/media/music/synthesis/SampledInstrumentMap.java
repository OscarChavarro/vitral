package vsdk.toolkit.media.music.synthesis;

import java.util.ArrayList;
import java.util.List;

import vsdk.toolkit.media.music.GeneralMidi;
import vsdk.toolkit.media.music.MidiEvent;
import vsdk.toolkit.media.music.MidiEventCommand;
import vsdk.toolkit.media.music.MidiSequence;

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

    /**
    Every file of the map, once
    */
    public ArrayList<String> getFiles()
    {
        final ArrayList<String> files = new ArrayList<String>();
        for ( int i = 0; i < GeneralMidi.PROGRAMS; i++ ) {
            addOnce(files, programFiles[i]);
        }
        for ( int i = 0; i < GeneralMidi.KEYS; i++ ) {
            addOnce(files, percussionFiles[i]);
        }
        return files;
    }

    /**
    The files of the instruments that a music plays, once
    */
    public ArrayList<String> getFilesOf(MidiSequence sequence)
    {
        final ArrayList<String> files = new ArrayList<String>();
        final List<MidiEvent> events = sequence.getEventsInOrder();
        final int[] programs = new int[GeneralMidi.CHANNELS];
        for ( int i = 0; i < events.size(); i++ ) {
            final MidiEvent event = events.get(i);
            if ( !event.isOfChannel() ) {
                continue;
            }
            final int channel = event.getChannel();
            if ( event.getCommand() == MidiEventCommand.PROGRAM_CHANGE ) {
                programs[channel] = event.getData(0);
            }
            else if ( event.isKeyPress() ) {
                addOnce(files, channel == GeneralMidi.PERCUSSION_CHANNEL ? percussionFiles[event.getData(0)] :
                    programFiles[programs[channel]]);
            }
        }
        return files;
    }

    private static void addOnce(ArrayList<String> files, String file)
    {
        if ( !file.isEmpty() && !files.contains(file) ) {
            files.add(file);
        }
    }
}
