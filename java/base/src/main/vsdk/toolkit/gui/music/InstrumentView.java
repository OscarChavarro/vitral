package vsdk.toolkit.gui.music;

import vsdk.toolkit.gui.music.pianoroll.PianoRollBox;
import vsdk.toolkit.media.music.GeneralMidi;

/**
The state of a view that shows how the instruments of a synthesizer work and plays them. It has two halves:
- the upper one has a list of the instruments, the programs or the percussion, and the diagram of the one chosen, which
  each kind of synthesis has its own (the classes that extend this one).
- the lower one has the wave of what is heard, and under it the piano that plays it.

It decides where everything is, in pixels from the upper left corner of the surface, and what is under a point, and
knows nothing about how the sound is made or how it is drawn: `InstrumentViewController` takes the events of the user to
it. The diagram has elements, which are numbers of the kind of the synthesis, with WHOLE_INSTRUMENT for none of them.
*/
public abstract class InstrumentView
{
    /// The element that is the instrument and none of its parts
    public static final int WHOLE_INSTRUMENT = 0;

    public static final double BAR_HEIGHT = 34.0;
    public static final double ROW_HEIGHT = 18.0;
    public static final double SCROLL_SIZE = 12.0;
    public static final double GAP = 6.0;
    public static final double TITLE_HEIGHT = 20.0;
    /// The height of a line of text of the diagram
    public static final double FIELD_HEIGHT = 16.0;
    /// The samples of the wave of what is heard that are taken, and the ones that are drawn
    public static final int WAVE_SAMPLES = 4096;
    public static final int SHOWN_SAMPLES = 2048;
    /// The key whose note is seen before any other one is played
    public static final int FIRST_KEY = 60;

    private static final double BUTTON_HEIGHT = 24.0;
    private static final double SMALL_BUTTON = 24.0;
    private static final double KIND_WIDTH = 84.0;
    private static final double TAB_WIDTH = 62.0;
    private static final double LIST_WIDTH = 200.0;
    private static final double NARROW_LIST_WIDTH = 130.0;
    private static final double NARROW_WIDTH = 640.0;
    private static final double MAXIMUM_PIANO_HEIGHT = 130.0;
    private static final double PIANO_PART = 0.42;
    private static final double MINIMUM_THUMB = 24.0;
    private static final int KEYS_OF_OCTAVE = 12;
    private static final int FIRST_OCTAVE = 24;
    private static final int LAST_OCTAVE = 84;
    private static final int FIRST_TYPING_OCTAVE = 48;
    private static final InstrumentViewPartKind[] BUTTONS = {
        InstrumentViewPartKind.PROGRAMS, InstrumentViewPartKind.PERCUSSIONS, InstrumentViewPartKind.PREVIOUS,
        InstrumentViewPartKind.NEXT, InstrumentViewPartKind.OCTAVE_DOWN, InstrumentViewPartKind.OCTAVE_UP
    };

    private final String title;
    private double width;
    private double height;
    private int instrumentIndex;
    private InstrumentViewPart hovered;
    /// The first instrument seen in the list, among the programs or the percussions
    private int firstRow;
    private boolean revealing;
    /// The C that the first key of the keyboard of the computer plays
    private int typingOctave;
    private final boolean[] sounding;
    /// The last key played, whose note the diagram shows
    private int shownKey;
    private final double[] wave;
    private int waveRate;

    protected InstrumentView(String inTitle)
    {
        title = inTitle;
        width = 0.0;
        height = 0.0;
        instrumentIndex = 0;
        hovered = InstrumentViewPart.of(InstrumentViewPartKind.NONE, -1);
        firstRow = 0;
        revealing = true;
        typingOctave = FIRST_TYPING_OCTAVE;
        sounding = new boolean[GeneralMidi.KEYS];
        shownKey = FIRST_KEY;
        wave = new double[WAVE_SAMPLES];
        waveRate = 44100;
    }

    //= What each kind of synthesis has =======================================

    public abstract int getProgramCount();

    public abstract int getPercussionCount();

    /**
    The key of the first instrument of the percussion; the next ones are the next keys
    */
    public abstract int getFirstPercussionKey();

    public abstract boolean hasPercussion(int key);

    public abstract String getInstrumentName(int index);

    /**
    The buttons that choose what the diagram shows of the instrument, or 0
    */
    public abstract int getTabCount();

    public abstract String getTabText(int tab);

    public abstract int getTab();

    public abstract void setTab(int tab);

    /**
    Whether what a tab shows is heard in the notes of the instrument
    */
    public abstract boolean isTabPlayed(int tab);

    /**
    Another instrument is shown: what was of the last one is left
    */
    protected abstract void showInstrument();

    /**
    An element of the instrument shown is selected
    */
    protected abstract void showElement(int element);

    /**
    The element of the diagram under a point of it, or WHOLE_INSTRUMENT
    */
    protected abstract int findElement(double x, double y);

    protected abstract String describeElement(int element);

    /**
    The note of a key of the instrument shown starts
    */
    protected abstract void startMonitor(int key);

    protected abstract void releaseMonitor();

    /**
    The note shown goes on
    */
    public abstract void advanceMonitor(double seconds);

    /**
    Whether the note shown is heard still
    */
    public abstract boolean isMonitorActive();

    //= What it shows ==========================================================

    public String getTitle()
    {
        return title;
    }

    /**
    The index of the instrument shown, the programs first and then the percussion
    */
    public int getInstrumentIndex()
    {
        return instrumentIndex;
    }

    public int getInstrumentCount()
    {
        return getProgramCount() + getPercussionCount();
    }

    /**
    Whether the instrument shown is one of the percussion, which has one for each key
    */
    public boolean isPercussion()
    {
        return instrumentIndex >= getProgramCount();
    }

    /**
    The key that plays an instrument of the percussion
    */
    public int getPercussionKey()
    {
        return getFirstPercussionKey() + instrumentIndex - getProgramCount();
    }

    public InstrumentViewPart getHovered()
    {
        return hovered;
    }

    public void setHovered(InstrumentViewPart part)
    {
        hovered = part;
    }

    /**
    Shows an instrument, with one of its elements selected
    */
    public void selectElement(int inInstrument, int element)
    {
        if ( inInstrument < 0 || inInstrument >= getInstrumentCount() ) {
            return;
        }
        if ( inInstrument != instrumentIndex ) {
            instrumentIndex = inInstrument;
            shownKey = isPercussion() ? getPercussionKey() : FIRST_KEY;
            revealing = true;
            showInstrument();
        }
        showElement(element);
    }

    //= The list ===============================================================

    /**
    The index in the bank of the first instrument of the list, which has the programs or the percussions
    */
    public int getListStart()
    {
        return isPercussion() ? getProgramCount() : 0;
    }

    public int getListSize()
    {
        return isPercussion() ? getPercussionCount() : getProgramCount();
    }

    public int getFirstRow()
    {
        return firstRow;
    }

    private int getVisibleRows()
    {
        return Math.max(1, (int)Math.floor(getListBox().getHeight() / ROW_HEIGHT));
    }

    public void setFirstRow(int row)
    {
        firstRow = Math.max(0, Math.min(getListSize() - getVisibleRows(), row));
    }

    /**
    The number of an instrument, its program or its key in the percussion, and its name
    */
    public String getInstrumentText(int index)
    {
        final int programs = getProgramCount();
        final String number = "" + (index < programs ? index : getFirstPercussionKey() + index - programs);
        return number + "  " + getInstrumentName(index);
    }

    /**
    What the bar says of the instrument shown
    */
    public String getInstrumentTitle()
    {
        return getInstrumentText(instrumentIndex);
    }

    //= The notes ==============================================================

    public int getTypingOctave()
    {
        return typingOctave;
    }

    public void moveTypingOctave(int octaves)
    {
        typingOctave = Math.max(FIRST_OCTAVE, Math.min(LAST_OCTAVE, typingOctave + octaves * KEYS_OF_OCTAVE));
    }

    /**
    Whether a key plays something: all of them with a program, and the ones of the percussion
    */
    public boolean hasSound(int key)
    {
        return key >= 0 && key < GeneralMidi.KEYS && (!isPercussion() || hasPercussion(key));
    }

    public boolean isSounding(int key)
    {
        return sounding[key];
    }

    /**
    A key is pressed: the diagram shows its note, and its instrument when it is one of the percussion
    */
    public void pressKey(int key)
    {
        if ( isPercussion() && hasPercussion(key) ) {
            final int struck = getProgramCount() + key - getFirstPercussionKey();
            if ( struck != instrumentIndex ) {
                selectElement(struck, WHOLE_INSTRUMENT);
            }
        }
        sounding[key] = true;
        shownKey = key;
        startMonitor(key);
    }

    public void releaseKey(int key)
    {
        sounding[key] = false;
        if ( key == shownKey ) {
            releaseMonitor();
        }
    }

    /**
    The key whose note the diagram shows
    */
    public int getShownKey()
    {
        return shownKey;
    }

    protected void setShownKey(int key)
    {
        shownKey = key;
    }

    /**
    The last samples of what is heard, from the oldest one, for who plays it to write them
    */
    /// BORROW (return): attribute `wave`.
    public double[] getWave()
    {
        return wave;
    }

    public int getWaveRate()
    {
        return waveRate;
    }

    public void setWaveRate(int rate)
    {
        waveRate = rate;
    }

    /**
    The first sample of the wave that is drawn: one where it goes up through zero, so that a steady note stays still
    */
    public int getFirstShownSample()
    {
        final int last = WAVE_SAMPLES - SHOWN_SAMPLES;
        double highest = 0.0;
        for ( int i = 0; i < WAVE_SAMPLES; i++ ) {
            highest = Math.max(highest, wave[i]);
        }
        int found = last;
        boolean under = false;
        boolean near = false;
        int crossing = last;
        // The last crossing before a sample near the maximum, which a wave with many crossings has once in its period
        for ( int i = 1; i <= last; i++ ) {
            if ( wave[i - 1] <= 0.0 && wave[i] > 0.0 ) {
                crossing = i;
                under = true;
            }
            near = wave[i] > 0.9 * highest;
            if ( under && near ) {
                found = crossing;
                under = false;
            }
        }
        return found;
    }

    //= Where everything is ====================================================

    public void reshape(double inWidth, double inHeight)
    {
        width = inWidth;
        height = inHeight;
        if ( revealing && getListBox().getHeight() > 0.0 ) {
            revealing = false;
            final int row = instrumentIndex - getListStart();
            if ( row < firstRow || row >= firstRow + getVisibleRows() ) {
                firstRow = row - getVisibleRows() / 2;
            }
        }
        setFirstRow(firstRow);
    }

    public double getWidth()
    {
        return width;
    }

    public double getHeight()
    {
        return height;
    }

    /**
    The limit of both halves
    */
    public double getMiddle()
    {
        return Math.floor(0.5 * height);
    }

    protected static PianoRollBox boxOf(double x, double y, double boxWidth, double boxHeight)
    {
        return new PianoRollBox(x, y, Math.max(0.0, boxWidth), Math.max(0.0, boxHeight));
    }

    protected boolean isNarrow()
    {
        return width < NARROW_WIDTH;
    }

    private double getListWidth()
    {
        return isNarrow() ? NARROW_LIST_WIDTH : LIST_WIDTH;
    }

    /**
    The rows of the list
    */
    public PianoRollBox getListBox()
    {
        return boxOf(0.0, BAR_HEIGHT, getListWidth() - SCROLL_SIZE, getMiddle() - BAR_HEIGHT);
    }

    public PianoRollBox getListScrollBox()
    {
        return boxOf(getListWidth() - SCROLL_SIZE, BAR_HEIGHT, SCROLL_SIZE, getMiddle() - BAR_HEIGHT);
    }

    public PianoRollBox getListThumbBox()
    {
        final PianoRollBox bar = getListScrollBox();
        final int rows = getVisibleRows();
        final int size = getListSize();
        if ( rows >= size ) {
            return bar;
        }
        final double thumb = Math.min(bar.getHeight(), Math.max(MINIMUM_THUMB, bar.getHeight() * rows / size));
        return boxOf(bar.getX(), bar.getY() + (bar.getHeight() - thumb) * firstRow / (size - rows), bar.getWidth(),
            thumb);
    }

    /**
    Takes the upper side of the thumb to a height
    */
    public void moveListThumb(double y)
    {
        final PianoRollBox bar = getListScrollBox();
        final double way = bar.getHeight() - getListThumbBox().getHeight();
        if ( way > 0.0 ) {
            setFirstRow((int)Math.round((y - bar.getY()) / way * (getListSize() - getVisibleRows())));
        }
    }

    /**
    The row of an instrument of the list, which may be out of it
    */
    public PianoRollBox getRowBox(int index)
    {
        final PianoRollBox list = getListBox();
        return new PianoRollBox(list.getX(), list.getY() + (index - getListStart() - firstRow) * ROW_HEIGHT,
            list.getWidth(), ROW_HEIGHT);
    }

    /**
    The place of a button, of the bar of the instrument or of the one of the piano
    */
    public PianoRollBox getButtonBox(InstrumentViewPartKind kind)
    {
        final double y = 0.5 * (BAR_HEIGHT - BUTTON_HEIGHT);
        switch ( kind ) {
          case PROGRAMS:
            return new PianoRollBox(GAP, y, KIND_WIDTH, BUTTON_HEIGHT);
          case PERCUSSIONS:
            return new PianoRollBox(GAP + KIND_WIDTH + 2.0, y, KIND_WIDTH, BUTTON_HEIGHT);
          case PREVIOUS:
            return new PianoRollBox(3.0 * GAP + 2.0 * KIND_WIDTH, y, SMALL_BUTTON, BUTTON_HEIGHT);
          case NEXT:
            return new PianoRollBox(3.0 * GAP + 2.0 * KIND_WIDTH + SMALL_BUTTON + 2.0, y, SMALL_BUTTON, BUTTON_HEIGHT);
          case OCTAVE_DOWN:
            return new PianoRollBox(GAP, getMiddle() + y, SMALL_BUTTON, BUTTON_HEIGHT);
          case OCTAVE_UP:
            return new PianoRollBox(GAP + SMALL_BUTTON + 2.0, getMiddle() + y, SMALL_BUTTON, BUTTON_HEIGHT);
          default:
            return new PianoRollBox(0.0, 0.0, 0.0, 0.0);
        }
    }

    public PianoRollBox getTabBox(int index)
    {
        return new PianoRollBox(width - GAP - (getTabCount() - index) * (TAB_WIDTH + 2.0),
            0.5 * (BAR_HEIGHT - BUTTON_HEIGHT),
            TAB_WIDTH, BUTTON_HEIGHT);
    }

    /**
    The place of the diagram, with its arrows
    */
    public PianoRollBox getDiagramBox()
    {
        return boxOf(getListWidth(), BAR_HEIGHT, width - getListWidth(), getMiddle() - BAR_HEIGHT);
    }

    private double getPianoHeight()
    {
        return Math.min(MAXIMUM_PIANO_HEIGHT, PIANO_PART * (height - getMiddle() - BAR_HEIGHT));
    }

    /**
    The plot of what is heard
    */
    public PianoRollBox getSoundBox()
    {
        final double top = getMiddle() + BAR_HEIGHT;
        return boxOf(0.0, top, width, height - top - getPianoHeight() - GAP);
    }

    public PianoKeyboard getKeyboard()
    {
        final double pianoHeight = Math.max(0.0, getPianoHeight());
        return new PianoKeyboard(new PianoRollBox(0.0, height - pianoHeight, width, pianoHeight),
            isPercussion() ? FIRST_KEY : typingOctave + KEYS_OF_OCTAVE);
    }

    /**
    The letter of the keyboard of the computer that plays a key, or an empty text
    */
    public String getTypingLetter(int key)
    {
        return PianoTypingKeys.getLetter(key - typingOctave);
    }

    //= What is under a point ==================================================

    public InstrumentViewPart findPart(double x, double y)
    {
        for ( int i = 0; i < BUTTONS.length; i++ ) {
            if ( getButtonBox(BUTTONS[i]).contains(x, y) ) {
                return InstrumentViewPart.of(BUTTONS[i], -1);
            }
        }
        for ( int i = 0; i < getTabCount(); i++ ) {
            if ( getTabBox(i).contains(x, y) ) {
                return InstrumentViewPart.of(InstrumentViewPartKind.TAB, i);
            }
        }
        if ( getListScrollBox().contains(x, y) ) {
            return InstrumentViewPart.of(InstrumentViewPartKind.LIST_SCROLL, -1);
        }
        if ( getListBox().contains(x, y) ) {
            final int row = firstRow + (int)Math.floor((y - getListBox().getY()) / ROW_HEIGHT);
            return row < getListSize() && getRowBox(getListStart() + row).getBottom() <= getMiddle() ?
                InstrumentViewPart.of(InstrumentViewPartKind.INSTRUMENT, getListStart() + row) :
                InstrumentViewPart.of(InstrumentViewPartKind.NONE, -1);
        }
        if ( getDiagramBox().contains(x, y) ) {
            final int element = findElement(x, y);
            return element == WHOLE_INSTRUMENT ? InstrumentViewPart.of(InstrumentViewPartKind.NONE, -1) :
                InstrumentViewPart.of(InstrumentViewPartKind.DIAGRAM, element);
        }
        if ( getSoundBox().contains(x, y) ) {
            return InstrumentViewPart.of(InstrumentViewPartKind.WAVE, -1);
        }
        final int key = getKeyboard().findKey(x, y);
        return key >= 0 ? InstrumentViewPart.of(InstrumentViewPartKind.KEY, key) :
            InstrumentViewPart.of(InstrumentViewPartKind.NONE, -1);
    }

    //= Texts ==================================================================

    /**
    What is under the pointer, or how to play when there is nothing to tell
    */
    public String describe()
    {
        switch ( hovered.getKind() ) {
          case INSTRUMENT:
            return getInstrumentText(hovered.getIndex());
          case KEY:
            return describeKey(hovered.getIndex());
          case WAVE:
            return "The wave that is heard, " + Math.round(1000.0 * SHOWN_SAMPLES / waveRate) + " ms of it";
          case DIAGRAM:
            return describeElement(hovered.getIndex());
          default:
            return isPercussion() ? "Each key of the piano plays an instrument of the percussion" :
                "Play with the pointer, or with the keys Z to M and Q to P; the arrows change octave and instrument";
        }
    }

    private String describeKey(int key)
    {
        if ( !isPercussion() ) {
            return GeneralMidi.getNoteName(key) + ", key " + key;
        }
        return hasPercussion(key) ? getInstrumentText(getProgramCount() + key - getFirstPercussionKey()) :
            "key " + key + ", without an instrument";
    }
}
