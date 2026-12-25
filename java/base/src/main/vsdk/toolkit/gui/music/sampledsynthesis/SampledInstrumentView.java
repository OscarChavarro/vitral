package vsdk.toolkit.gui.music.sampledsynthesis;

import java.util.ArrayList;

import vsdk.toolkit.gui.music.InstrumentView;
import vsdk.toolkit.gui.music.pianoroll.PianoRollBox;
import vsdk.toolkit.media.music.GeneralMidi;
import vsdk.toolkit.media.music.synthesis.SampledEnvelope;
import vsdk.toolkit.media.music.synthesis.SampledInstrument;
import vsdk.toolkit.media.music.synthesis.SampledInstrumentBank;
import vsdk.toolkit.media.music.synthesis.SampledInstrumentMap;
import vsdk.toolkit.media.music.synthesis.SampledInstrumentPart;
import vsdk.toolkit.media.music.synthesis.SampledInstrumentSection;
import vsdk.toolkit.media.music.synthesis.SampledRegion;
import vsdk.toolkit.media.music.synthesis.SampledRegionText;
import vsdk.toolkit.media.music.synthesis.SampledVoiceMonitor;

/**
The `InstrumentView` of a `SampledInstrumentMap`, such as the one of the patches of the Gravis UltraSound, which shows
how an instrument of recorded sounds works. Over the diagram are its regions, each one in the keys that play it, and the
diagram has three columns of the region chosen:
- what was recorded: all of its samples, with the loop marked, and the loop on its own.
- how it changes along a note: its envelope, with the key pressed and after it is released, its tremolo and its vibrato.
- what is heard with the key shown: some milliseconds of it, at their pitch and their loudness.

While a note plays, marks go over the samples and the envelope. The elements are the numbers of `SampledInstrumentPart`.
`SampledInstrumentViewPainter` gives what to draw.

The instruments come one by one (`addInstrument`), since each one is a file: who has the files asks for the ones of
`getMissingFiles` each time that the instrument shown changes, and tells the ones that can not be read (`refuseFile`).
*/
public class SampledInstrumentView extends InstrumentView
{
    /// The columns of the diagram
    public static final int RECORDING = 0;
    public static final int ENVELOPE = 1;
    public static final int SOUND = 2;
    public static final int COLUMNS = 3;
    /// The lines of text of a column
    public static final int LINES = 5;

    /// The seconds that the envelope is drawn with the key pressed, and after it is released
    public static final double PRESSED_SECONDS = 1.5;
    public static final double RELEASED_SECONDS = 1.0;
    /// The seconds of the plots of the tremolo and the vibrato, of the start of a region without a loop, and of what is
    /// heard
    public static final double OSCILLATION_SECONDS = 2.0;
    public static final double START_SECONDS = 0.02;
    public static final double HEARD_SECONDS = 0.02;

    private static final double REGIONS_HEIGHT = 24.0;
    /// The keys at the sides of the place of the regions
    private static final double LOWEST_KEY = 12.0;
    private static final double HIGHEST_KEY = 120.0;
    private static final double SMALLEST_REGION = 6.0;
    /// BORROW: constant.
    private static final String[] COLUMN_TITLES = {"Recording", "Along the note", "Sound of the key"};
    /// BORROW: constant.
    private static final String[][] LINE_TITLES = {
        {"Recorded", "Samples", "Rate", "Loop", "Loop pitch"},
        {"Attack", "Held", "Release", "Tremolo", "Vibrato"},
        {"Key", "Speed", "Keys", "Scale", "Balance"}
    };
    private static final SampledInstrumentSection[][] LINE_SECTIONS = {
        {SampledInstrumentSection.ROOT, SampledInstrumentSection.SAMPLES, SampledInstrumentSection.RATE,
         SampledInstrumentSection.LOOP, SampledInstrumentSection.LOOP},
        {SampledInstrumentSection.ENVELOPE, SampledInstrumentSection.ENVELOPE, SampledInstrumentSection.ENVELOPE,
         SampledInstrumentSection.TREMOLO, SampledInstrumentSection.VIBRATO},
        {SampledInstrumentSection.REGION, SampledInstrumentSection.REGION, SampledInstrumentSection.KEYS,
         SampledInstrumentSection.SCALE, SampledInstrumentSection.BALANCE}
    };

    private final SampledInstrumentBank bank;
    private final ArrayList<String> refusedFiles;
    private final String extension;
    private int firstPercussionKey;
    private int percussionCount;
    private int regionIndex;
    private SampledInstrumentPart selected;
    private final SampledVoiceMonitor monitor;

    /**
    @param map the instruments, without any of them yet
    @param inExtension the one of the files of the map, with its dot
    */
    public SampledInstrumentView(SampledInstrumentMap map, String inExtension, String inTitle)
    {
        super(inTitle);
        bank = new SampledInstrumentBank(map);
        refusedFiles = new ArrayList<String>();
        extension = inExtension;
        firstPercussionKey = 0;
        percussionCount = 0;
        for ( int key = GeneralMidi.KEYS - 1; key >= 0; key-- ) {
            if ( !map.getPercussionFile(key).isEmpty() ) {
                percussionCount = percussionCount == 0 ? 1 : firstPercussionKey - key + percussionCount;
                firstPercussionKey = key;
            }
        }
        regionIndex = 0;
        selected = SampledInstrumentPart.ofInstrument();
        monitor = new SampledVoiceMonitor();
    }

    //= The files ==============================================================

    public SampledInstrumentBank getBank()
    {
        return bank;
    }

    /**
    The file of an instrument, without its extension, or an empty text
    */
    public String getFile(int index)
    {
        return index < GeneralMidi.PROGRAMS ? bank.getMap().getProgramFile(index) :
            bank.getMap().getPercussionFile(firstPercussionKey + index - GeneralMidi.PROGRAMS);
    }

    /**
    The index of the first instrument that a file plays, or -1
    */
    public int findInstrument(String file)
    {
        for ( int i = 0; i < getInstrumentCount(); i++ ) {
            if ( !file.isEmpty() && getFile(i).equalsIgnoreCase(file) ) {
                return i;
            }
        }
        return -1;
    }

    /**
    The files that are needed and are not there: the one of the program shown, or the ones of the whole percussion,
    whose keys play all of them, with the one of the instrument shown first
    */
    public ArrayList<String> getMissingFiles()
    {
        final ArrayList<String> files = new ArrayList<String>();
        addMissing(files, getFile(getInstrumentIndex()));
        for ( int i = 0; isPercussion() && i < percussionCount; i++ ) {
            addMissing(files, getFile(GeneralMidi.PROGRAMS + i));
        }
        return files;
    }

    private void addMissing(ArrayList<String> files, String file)
    {
        if ( !file.isEmpty() && !bank.hasFile(file) && !refusedFiles.contains(file) && !files.contains(file) ) {
            files.add(file);
        }
    }

    /**
    The instrument of a file that was missing
    */
    /// OWN: `instrument`: ownership passes to `bank`; released here when the bank already has the
    /// file, or with the bank.
    public void addInstrument(String file, SampledInstrument instrument)
    {
        if ( bank.hasFile(file) ) {
            return;
        }
        bank.addInstrument(file, instrument);
        if ( getInstrument() == instrument ) {
            regionIndex = instrument.getRegionIndexOfKey(getShownKey());
        }
    }

    /**
    A file that can not be read: its instruments do not sound
    */
    public void refuseFile(String file)
    {
        refusedFiles.add(file);
    }

    //= The instruments ========================================================

    @Override
    public int getProgramCount()
    {
        return GeneralMidi.PROGRAMS;
    }

    @Override
    public int getPercussionCount()
    {
        return percussionCount;
    }

    @Override
    public int getFirstPercussionKey()
    {
        return firstPercussionKey;
    }

    @Override
    public boolean hasPercussion(int key)
    {
        return bank.getPercussion(key) != null;
    }

    /**
    The name that General MIDI gives to it, or the one of its file
    */
    @Override
    public String getInstrumentName(int index)
    {
        final String file = getFile(index);
        final String name = index < GeneralMidi.PROGRAMS ? GeneralMidi.getProgramName(index) :
            GeneralMidi.getPercussionName(firstPercussionKey + index - GeneralMidi.PROGRAMS);
        return file.isEmpty() ? "-" : name.isEmpty() ? file : name;
    }

    @Override
    public String getInstrumentTitle()
    {
        final String file = getFile(getInstrumentIndex());
        /// BORROW: result of `SampledInstrumentView.getInstrument`; valid in this method.
        final SampledInstrument shownRef = getInstrument();
        return super.getInstrumentTitle() + (file.isEmpty() ? "" : ": " + file + extension) + (shownRef == null ? "" :
            ", " + shownRef.getRegionCount() + (shownRef.getRegionCount() == 1 ? " sound" : " sounds"));
    }

    /**
    The instrument shown, or null when its file is not there
    */
    /// BORROW (return): result of `SampledInstrumentBank.getProgram`, result of
    /// `SampledInstrumentBank.getPercussion`.
    public SampledInstrument getInstrument()
    {
        return isPercussion() ? bank.getPercussion(getPercussionKey()) : bank.getProgram(getInstrumentIndex());
    }

    /**
    Why there is no instrument to show
    */
    public String getMissingText()
    {
        final String file = getFile(getInstrumentIndex());
        return file.isEmpty() ? "No file plays this instrument" :
            refusedFiles.contains(file) ? file + extension + " could not be read" :
            "Reading " + file + extension + "...";
    }

    @Override
    public boolean hasSound(int key)
    {
        return super.hasSound(key) && (isPercussion() || getInstrument() != null);
    }

    @Override
    protected void showInstrument()
    {
        monitor.stop();
        /// BORROW: result of `SampledInstrumentView.getInstrument`; valid in this method.
        final SampledInstrument shownRef = getInstrument();
        regionIndex = shownRef == null ? 0 : shownRef.getRegionIndexOfKey(getShownKey());
    }

    /**
    Shows an instrument, and the region of the part selected in it
    */
    public void select(int instrument, SampledInstrumentPart part)
    {
        selectElement(instrument, part.getNumber());
    }

    @Override
    protected void showElement(int element)
    {
        selected = SampledInstrumentPart.ofNumber(element);
        /// BORROW: result of `SampledInstrumentView.getInstrument`; valid in this method.
        final SampledInstrument shownRef = getInstrument();
        final int region = selected.getRegion();
        if ( shownRef == null || region < 0 || region >= shownRef.getRegionCount() || region == regionIndex ) {
            return;
        }
        regionIndex = region;
        monitor.stop();
        if ( !isPercussion() && shownRef.getRegionIndexOfKey(getShownKey()) != region ) {
            final SampledRegion chosen = shownRef.getRegion(region);
            final double pitch = Math.max(Math.ceil(chosen.getLowPitch()),
                Math.min(Math.floor(chosen.getHighPitch()), Math.round(chosen.getRootPitch())));
            setShownKey((int)Math.max(0.0, Math.min(GeneralMidi.KEYS - 1.0, pitch)));
        }
    }

    /**
    The part of the instrument shown as selected
    */
    public SampledInstrumentPart getSelected()
    {
        return selected;
    }

    public int getRegionIndex()
    {
        return regionIndex;
    }

    /**
    The region shown, or null when its file is not there
    */
    /// BORROW (return): attribute `getRegion`.
    public SampledRegion getRegion()
    {
        /// BORROW: result of `SampledInstrumentView.getInstrument`; valid in this method.
        final SampledInstrument shownRef = getInstrument();
        return shownRef == null ? null : shownRef.getRegion(regionIndex);
    }

    @Override
    public int getTabCount()
    {
        return 0;
    }

    @Override
    public String getTabText(int tab)
    {
        return "";
    }

    @Override
    public int getTab()
    {
        return 0;
    }

    @Override
    public void setTab(int tab)
    {
    }

    @Override
    public boolean isTabPlayed(int tab)
    {
        return true;
    }

    //= The notes ==============================================================

    @Override
    protected void startMonitor(int key)
    {
        /// BORROW: result of `SampledInstrumentView.getInstrument`; valid in this method.
        final SampledInstrument shownRef = getInstrument();
        if ( shownRef == null ) {
            return;
        }
        final int played = shownRef.getRegionIndexOfKey(key);
        if ( played != regionIndex ) {
            regionIndex = played;
            selected = SampledInstrumentPart.ofInstrument();
        }
        monitor.start(getRegion(), key, isPercussion());
    }

    @Override
    protected void releaseMonitor()
    {
        monitor.release();
    }

    @Override
    public void advanceMonitor(double seconds)
    {
        monitor.advance(seconds);
    }

    @Override
    public boolean isMonitorActive()
    {
        return monitor.isActive();
    }

    public SampledVoiceMonitor getMonitor()
    {
        return monitor;
    }

    //= Where the diagram is ===================================================

    /**
    The place of the regions, from LOWEST_KEY to HIGHEST_KEY
    */
    public PianoRollBox getRegionsBox()
    {
        final PianoRollBox area = getDiagramBox();
        return boxOf(area.getX() + 2.0 * GAP, area.getY() + GAP, area.getWidth() - 4.0 * GAP, REGIONS_HEIGHT);
    }

    /**
    Where a pitch is over the place of the regions
    */
    public double getPitchX(double pitch)
    {
        final PianoRollBox box = getRegionsBox();
        return box.getX() + box.getWidth() * Math.max(0.0, Math.min(1.0, (pitch - LOWEST_KEY) /
            (HIGHEST_KEY - LOWEST_KEY)));
    }

    /**
    The place of a region of the instrument shown: from its lowest key to its highest one
    */
    public PianoRollBox getRegionBox(int index)
    {
        final PianoRollBox box = getRegionsBox();
        final SampledRegion region = getInstrument().getRegion(index);
        final double right = Math.max(getPitchX(region.getHighPitch()), box.getX() + SMALLEST_REGION);
        final double left = Math.min(getPitchX(region.getLowPitch()), right - SMALLEST_REGION);
        return boxOf(left, box.getY(), right - left, box.getHeight());
    }

    /**
    @param column RECORDING, ENVELOPE or SOUND
    */
    public PianoRollBox getColumnBox(int column)
    {
        final PianoRollBox area = getDiagramBox();
        final double top = getRegionsBox().getBottom() + GAP;
        final double columnWidth = Math.max(0.0, (area.getWidth() - (COLUMNS + 3.0) * GAP) / COLUMNS);
        return boxOf(area.getX() + 2.0 * GAP + column * (columnWidth + GAP), top, columnWidth,
            area.getBottom() - top - GAP);
    }

    /**
    The plots of a column, under its title: all of them in one box
    */
    private PianoRollBox getPlotsBox(int column)
    {
        final PianoRollBox box = getColumnBox(column);
        return boxOf(box.getX() + GAP, box.getY() + TITLE_HEIGHT, box.getWidth() - 2.0 * GAP,
            box.getHeight() - TITLE_HEIGHT - LINES * FIELD_HEIGHT - GAP);
    }

    private PianoRollBox getPlotBox(int column, int row)
    {
        final PianoRollBox plots = getPlotsBox(column);
        final double plotHeight = 0.5 * (plots.getHeight() - GAP);
        return boxOf(plots.getX(), plots.getY() + row * (plotHeight + GAP), plots.getWidth(), plotHeight);
    }

    public PianoRollBox getSamplesBox()
    {
        return getPlotBox(RECORDING, 0);
    }

    public PianoRollBox getLoopBox()
    {
        return getPlotBox(RECORDING, 1);
    }

    public PianoRollBox getEnvelopeBox()
    {
        return getPlotBox(ENVELOPE, 0);
    }

    private PianoRollBox getHalfBox(int half)
    {
        final PianoRollBox box = getPlotBox(ENVELOPE, 1);
        final double halfWidth = 0.5 * (box.getWidth() - GAP);
        return boxOf(box.getX() + half * (halfWidth + GAP), box.getY(), halfWidth, box.getHeight());
    }

    public PianoRollBox getTremoloBox()
    {
        return getHalfBox(0);
    }

    public PianoRollBox getVibratoBox()
    {
        return getHalfBox(1);
    }

    /**
    The plot of what is heard of the region with the key shown
    */
    public PianoRollBox getHeardBox()
    {
        return getPlotsBox(SOUND);
    }

    public PianoRollBox getLineBox(int column, int line)
    {
        final PianoRollBox box = getColumnBox(column);
        return boxOf(box.getX() + 2.0, box.getBottom() - 2.0 - (LINES - line) * FIELD_HEIGHT, box.getWidth() - 4.0,
            FIELD_HEIGHT);
    }

    @Override
    protected int findElement(double x, double y)
    {
        /// BORROW: result of `SampledInstrumentView.getInstrument`; valid in this method.
        final SampledInstrument shownRef = getInstrument();
        if ( shownRef == null ) {
            return WHOLE_INSTRUMENT;
        }
        for ( int i = 0; i < shownRef.getRegionCount(); i++ ) {
            if ( getRegionBox(i).contains(x, y) ) {
                return new SampledInstrumentPart(SampledInstrumentSection.REGION, i).getNumber();
            }
        }
        for ( int column = 0; column < COLUMNS; column++ ) {
            if ( getColumnBox(column).contains(x, y) ) {
                return new SampledInstrumentPart(findSection(column, x, y), regionIndex).getNumber();
            }
        }
        return WHOLE_INSTRUMENT;
    }

    private SampledInstrumentSection findSection(int column, double x, double y)
    {
        for ( int line = 0; line < LINES; line++ ) {
            if ( getLineBox(column, line).contains(x, y) ) {
                return LINE_SECTIONS[column][line];
            }
        }
        if ( getSamplesBox().contains(x, y) ) {
            return SampledInstrumentSection.SAMPLES;
        }
        if ( getLoopBox().contains(x, y) ) {
            return SampledInstrumentSection.LOOP;
        }
        if ( getEnvelopeBox().contains(x, y) ) {
            return SampledInstrumentSection.ENVELOPE;
        }
        if ( getTremoloBox().contains(x, y) ) {
            return SampledInstrumentSection.TREMOLO;
        }
        return getVibratoBox().contains(x, y) ? SampledInstrumentSection.VIBRATO : SampledInstrumentSection.REGION;
    }

    //= Texts ==================================================================

    public static String getColumnTitle(int column)
    {
        return COLUMN_TITLES[column];
    }

    public static String getLineTitle(int column, int line)
    {
        return LINE_TITLES[column][line];
    }

    public static SampledInstrumentSection getLineSection(int column, int line)
    {
        return LINE_SECTIONS[column][line];
    }

    /**
    A line of a column, for a region that is there
    */
    public String getLineText(int column, int line)
    {
        final SampledRegion region = getRegion();
        return column == RECORDING ? getRecordingText(region, line) :
            column == ENVELOPE ? getEnvelopeText(region, line) : getSoundText(region, line);
    }

    private static String getRecordingText(SampledRegion region, int line)
    {
        final double rate = region.getSampleRate();
        switch ( line ) {
          case 0:
            return SampledRegionText.describePitch(region.getRootPitch()) + ", " +
                SampledRegionText.describeFrequency(region.getRootPitch());
          case 1:
            return region.getSamples().length + ", " +
                SampledRegionText.describeTime(region.getSamples().length / rate);
          case 2:
            return region.getSampleRate() + " Hz";
          case 3:
            return !region.hasLoop() ? "none: it is heard once" :
                SampledRegionText.describeNumber(region.getLoopStart(), 1) + " to " +
                SampledRegionText.describeNumber(region.getLoopEnd(), 1) +
                (region.isLoopedBothWays() ? ", both ways" : "");
          default:
            return !region.hasLoop() ? "-" : "each " + SampledRegionText.describeNumber(
                1000.0 * region.getLoopLength() / rate, 1) + " ms";
        }
    }

    private String getEnvelopeText(SampledRegion region, int line)
    {
        final SampledEnvelope envelope = region.getEnvelope();
        switch ( line ) {
          case 0:
            return SampledRegionText.describeLoss(envelope.getLevel(0)) + " in " +
                SampledRegionText.describeTime(timeTo(envelope, SampledEnvelope.SILENCE, 0, 0));
          case 1:
            return envelope.isHeld() ? "at " + SampledRegionText.describeLoss(envelope.getLevel(
                SampledEnvelope.HELD_LEVEL)) + " from " + SampledRegionText.describeTime(
                timeTo(envelope, SampledEnvelope.SILENCE, 0, SampledEnvelope.HELD_LEVEL)) : "no, it goes on";
          case 2:
            return !SampledVoiceMonitor.endsWithKey(region, isPercussion()) ? "not heard: it plays to its end" :
                "silence in " + SampledRegionText.describeTime(timeTo(envelope,
                envelope.getLevel(SampledEnvelope.HELD_LEVEL), SampledEnvelope.RELEASED_LEVEL,
                SampledEnvelope.LEVELS - 1));
          case 3:
            return SampledRegionText.describeOscillation(region.getTremolo(), false);
          default:
            return SampledRegionText.describeOscillation(region.getVibrato(), true);
        }
    }

    /**
    The seconds of the way through some levels, until one that is silence
    @param loss the one where it starts
    */
    private static double timeTo(SampledEnvelope envelope, double loss, int firstLevel, int lastLevel)
    {
        double from = loss;
        double seconds = 0.0;
        for ( int i = firstLevel; i <= lastLevel; i++ ) {
            final double way = Math.abs(envelope.getLevel(i) - from);
            seconds += way == 0.0 || envelope.getSpeed(i) == 0.0 ? 0.0 : way / envelope.getSpeed(i);
            from = envelope.getLevel(i);
            if ( firstLevel > 0 && from >= SampledEnvelope.UNHEARD ) {
                break;
            }
        }
        return seconds;
    }

    private String getSoundText(SampledRegion region, int line)
    {
        final int key = getShownKey();
        switch ( line ) {
          case 0:
            return GeneralMidi.getNoteName(key) + " sounds " + SampledRegionText.describePitch(region.pitchOf(key)) +
                ", " + SampledRegionText.describeFrequency(region.pitchOf(key));
          case 1:
            return SampledRegionText.describeNumber(SampledVoiceMonitor.speedOf(region, key) / region.getSampleRate(),
                3) + " times the recording";
          case 2:
            return SampledRegionText.describePitch(region.getLowPitch()) + " to " +
                SampledRegionText.describePitch(region.getHighPitch());
          case 3:
            return SampledRegionText.describeScale(region.getScale());
          default:
            return SampledRegionText.describeBalance(region.getBalance());
        }
    }

    @Override
    protected String describeElement(int number)
    {
        final SampledInstrumentPart element = SampledInstrumentPart.ofNumber(number);
        switch ( element.getSection() ) {
          case REGION:
            return "Sound " + (element.getRegion() + 1) + " of " + getInstrument().getRegionCount() + ", recorded at " +
                SampledRegionText.describePitch(getInstrument().getRegion(element.getRegion()).getRootPitch());
          case ROOT:
            return "The pitch of the samples at their rate";
          case SAMPLES:
            return "What was recorded, in samples of 16 bits";
          case RATE:
            return "The samples of a second of the recording";
          case LOOP:
            return getRegion().hasLoop() ? "The end of the recording, played again and again while the note is heard" :
                "The start of the recording, which has no loop";
          case ENVELOPE:
            return "The loudness with the key pressed, and after it is released";
          case TREMOLO:
            return "A slow change of the loudness";
          case VIBRATO:
            return "A slow change of the pitch";
          case KEYS:
            return "The keys that play this sound";
          case SCALE:
            return "How the pitch changes from a key to the next one";
          case BALANCE:
            return "Where it is heard, from left to right";
          default:
            return "";
        }
    }
}
