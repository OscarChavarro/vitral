package vsdk.toolkit.gui.music.fmsynthesis;

import vsdk.toolkit.gui.music.PianoKeyboard;
import vsdk.toolkit.gui.music.PianoTypingKeys;
import vsdk.toolkit.gui.music.pianoroll.PianoRollBox;
import vsdk.toolkit.media.music.GeneralMidi;
import vsdk.toolkit.media.music.synthesis.FmInstrument;
import vsdk.toolkit.media.music.synthesis.FmInstrumentBank;
import vsdk.toolkit.media.music.synthesis.FmInstrumentPart;
import vsdk.toolkit.media.music.synthesis.FmInstrumentSection;
import vsdk.toolkit.media.music.synthesis.FmSynthesizer;
import vsdk.toolkit.media.music.synthesis.FmVoice;
import vsdk.toolkit.media.music.synthesis.FmVoiceMonitor;
import vsdk.toolkit.media.music.synthesis.OplRegisterText;
import vsdk.toolkit.media.music.synthesis.OplRegisters;

/**
The state of a view that shows how an instrument of FM synthesis works and plays it. It has two halves:
- the upper one has a list of the instruments of a bank, the programs or the percussion, and the diagram of a voice of
  the one chosen: its modulator and its carrier, each one with its wave, its envelope and its registers, how the first
  one moves its own phase and the one of the second one, and the wave that they make. While a note plays, the waves are
  the ones of that moment of their envelopes.
- the lower one has the wave of what is heard, and under it the piano that plays it.

It decides where everything is, in pixels from the upper left corner of the surface, and what is under a point, and
knows nothing about how the sound is made or how it is drawn: `FmInstrumentViewController` takes the events of the user
to it, and `FmInstrumentViewPainter` gives what to draw.
*/
public class FmInstrumentView
{
    public static final double BAR_HEIGHT = 34.0;
    public static final double ROW_HEIGHT = 18.0;
    public static final double SCROLL_SIZE = 12.0;
    public static final double GAP = 6.0;
    public static final double TITLE_HEIGHT = 20.0;
    /// The height of the register of an operator, or of a text of the sound
    public static final double FIELD_HEIGHT = 16.0;
    /// The seconds that the envelopes are drawn with the key pressed, and after it is released
    public static final double PRESSED_SECONDS = 1.0;
    public static final double RELEASED_SECONDS = 0.6;
    /// The samples of the wave of what is heard that are taken, and the ones that are drawn
    public static final int WAVE_SAMPLES = 4096;
    public static final int SHOWN_SAMPLES = 2048;
    /// The key whose waves and envelopes are seen before any other one is played
    public static final int FIRST_KEY = 60;

    private static final double BUTTON_HEIGHT = 24.0;
    private static final double SMALL_BUTTON = 24.0;
    private static final double TAB_WIDTH = 84.0;
    private static final double VOICE_WIDTH = 62.0;
    private static final double LIST_WIDTH = 200.0;
    private static final double NARROW_LIST_WIDTH = 130.0;
    private static final double NARROW_WIDTH = 640.0;
    /// The pixels between the boxes of the diagram, for the arrows
    private static final double ARROW_WIDTH = 46.0;
    private static final double NARROW_ARROW_WIDTH = 22.0;
    /// The pixels over the boxes of the diagram, for the feedback, and under them, for a modulator that is heard
    private static final double FEEDBACK_HEIGHT = 26.0;
    private static final double BELOW_BOXES = 18.0;
    private static final double MAXIMUM_PIANO_HEIGHT = 130.0;
    private static final double PIANO_PART = 0.42;
    private static final double MINIMUM_THUMB = 24.0;
    private static final int KEYS_OF_OCTAVE = 12;
    private static final int FIRST_OCTAVE = 24;
    private static final int LAST_OCTAVE = 84;
    private static final int FIRST_TYPING_OCTAVE = 48;
    private static final FmInstrumentViewPartKind[] BUTTONS = {
        FmInstrumentViewPartKind.PROGRAMS, FmInstrumentViewPartKind.PERCUSSIONS, FmInstrumentViewPartKind.PREVIOUS,
        FmInstrumentViewPartKind.NEXT, FmInstrumentViewPartKind.OCTAVE_DOWN, FmInstrumentViewPartKind.OCTAVE_UP
    };
    private static final String[] FIELD_TITLES = {
        "Flags", "Attack, decay", "Sustain, release", "Waveform", "Scaling", "Level"
    };

    private final FmInstrumentBank bank;
    private final String title;
    private double width;
    private double height;
    private int instrumentIndex;
    private int voiceIndex;
    private FmInstrumentPart selected;
    private FmInstrumentViewPart hovered;
    /// The first instrument seen in the list, among the programs or the percussions
    private int firstRow;
    private boolean revealing;
    /// The C that the first key of the keyboard of the computer plays
    private int typingOctave;
    private final boolean[] sounding;
    /// The last key played, whose note the diagram shows
    private int shownKey;
    private final FmVoiceMonitor monitor;
    private final double[] wave;
    private int waveRate;

    public FmInstrumentView(FmInstrumentBank inBank, String inTitle)
    {
        bank = inBank;
        title = inTitle;
        width = 0.0;
        height = 0.0;
        instrumentIndex = 0;
        voiceIndex = 0;
        selected = FmInstrumentPart.ofInstrument();
        hovered = FmInstrumentViewPart.of(FmInstrumentViewPartKind.NONE, -1);
        firstRow = 0;
        revealing = true;
        typingOctave = FIRST_TYPING_OCTAVE;
        sounding = new boolean[GeneralMidi.KEYS];
        shownKey = FIRST_KEY;
        monitor = new FmVoiceMonitor();
        wave = new double[WAVE_SAMPLES];
        waveRate = 44100;
    }

    //= What it shows ==========================================================

    public FmInstrumentBank getBank()
    {
        return bank;
    }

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

    public FmInstrument getInstrument()
    {
        return bank.getInstrument(instrumentIndex);
    }

    /**
    The voice shown: 0 for the first one and 1 for the second one
    */
    public int getVoiceIndex()
    {
        return voiceIndex;
    }

    public FmVoice getVoice()
    {
        return getInstrument().getVoice(voiceIndex);
    }

    /**
    Whether the voice shown is heard in the notes of the instrument
    */
    public boolean isVoicePlayed()
    {
        return voiceIndex == 0 || getInstrument().isDoubleVoice();
    }

    /**
    Whether the instrument shown is one of the percussion, which has one for each key
    */
    public boolean isPercussion()
    {
        return instrumentIndex >= bank.getProgramCount();
    }

    /**
    The key that plays an instrument of the percussion
    */
    public int getPercussionKey()
    {
        return bank.getFirstPercussionKey() + instrumentIndex - bank.getProgramCount();
    }

    /**
    The part of the instrument shown as selected
    */
    public FmInstrumentPart getSelected()
    {
        return selected;
    }

    public FmInstrumentViewPart getHovered()
    {
        return hovered;
    }

    public void setHovered(FmInstrumentViewPart part)
    {
        hovered = part;
    }

    /**
    Shows an instrument, and the voice of the part selected in it
    */
    public void select(int inInstrument, FmInstrumentPart part)
    {
        if ( inInstrument < 0 || inInstrument >= bank.getInstrumentCount() ) {
            return;
        }
        if ( inInstrument != instrumentIndex ) {
            instrumentIndex = inInstrument;
            voiceIndex = 0;
            monitor.stop();
            shownKey = isPercussion() ? getPercussionKey() : FIRST_KEY;
            revealing = true;
        }
        selected = part;
        if ( part.getVoice() != FmInstrumentPart.NONE ) {
            setVoice(part.getVoice());
        }
    }

    public void setVoice(int index)
    {
        if ( index == voiceIndex ) {
            return;
        }
        voiceIndex = index;
        // The envelopes of the other voice are not the ones of the note that plays
        monitor.stop();
    }

    //= The list ===============================================================

    /**
    The index in the bank of the first instrument of the list, which has the programs or the percussions
    */
    public int getListStart()
    {
        return isPercussion() ? bank.getProgramCount() : 0;
    }

    public int getListSize()
    {
        return isPercussion() ? bank.getPercussionCount() : bank.getProgramCount();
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
        final int programs = bank.getProgramCount();
        final String number = "" + (index < programs ? index : bank.getFirstPercussionKey() + index - programs);
        return number + "  " + bank.getInstrument(index).getName();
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
        return key >= 0 && key < GeneralMidi.KEYS && (!isPercussion() || bank.hasPercussion(key));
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
        if ( isPercussion() && bank.hasPercussion(key) ) {
            final int struck = bank.getProgramCount() + key - bank.getFirstPercussionKey();
            if ( struck != instrumentIndex ) {
                select(struck, FmInstrumentPart.ofInstrument());
            }
        }
        sounding[key] = true;
        shownKey = key;
        monitor.start(getInstrument(), voiceIndex, key);
    }

    public void releaseKey(int key)
    {
        sounding[key] = false;
        if ( key == shownKey ) {
            monitor.release();
        }
    }

    /**
    The key whose note the diagram shows
    */
    public int getShownKey()
    {
        return shownKey;
    }

    public FmVoiceMonitor getMonitor()
    {
        return monitor;
    }

    /**
    The pitch of the voice shown in the key shown, in semitones from the key 0
    */
    public double getPitch()
    {
        return FmSynthesizer.pitchOf(getInstrument(), voiceIndex, shownKey);
    }

    /**
    The last samples of what is heard, from the oldest one, for who plays it to write them
    */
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

    private static PianoRollBox boxOf(double x, double y, double boxWidth, double boxHeight)
    {
        return new PianoRollBox(x, y, Math.max(0.0, boxWidth), Math.max(0.0, boxHeight));
    }

    private double getListWidth()
    {
        return width < NARROW_WIDTH ? NARROW_LIST_WIDTH : LIST_WIDTH;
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
    public PianoRollBox getButtonBox(FmInstrumentViewPartKind kind)
    {
        final double y = 0.5 * (BAR_HEIGHT - BUTTON_HEIGHT);
        switch ( kind ) {
          case PROGRAMS:
            return new PianoRollBox(GAP, y, TAB_WIDTH, BUTTON_HEIGHT);
          case PERCUSSIONS:
            return new PianoRollBox(GAP + TAB_WIDTH + 2.0, y, TAB_WIDTH, BUTTON_HEIGHT);
          case PREVIOUS:
            return new PianoRollBox(3.0 * GAP + 2.0 * TAB_WIDTH, y, SMALL_BUTTON, BUTTON_HEIGHT);
          case NEXT:
            return new PianoRollBox(3.0 * GAP + 2.0 * TAB_WIDTH + SMALL_BUTTON + 2.0, y, SMALL_BUTTON, BUTTON_HEIGHT);
          case OCTAVE_DOWN:
            return new PianoRollBox(GAP, getMiddle() + y, SMALL_BUTTON, BUTTON_HEIGHT);
          case OCTAVE_UP:
            return new PianoRollBox(GAP + SMALL_BUTTON + 2.0, getMiddle() + y, SMALL_BUTTON, BUTTON_HEIGHT);
          default:
            return new PianoRollBox(0.0, 0.0, 0.0, 0.0);
        }
    }

    public PianoRollBox getVoiceButtonBox(int index)
    {
        return new PianoRollBox(width - GAP - (2 - index) * (VOICE_WIDTH + 2.0), 0.5 * (BAR_HEIGHT - BUTTON_HEIGHT),
            VOICE_WIDTH, BUTTON_HEIGHT);
    }

    /**
    The place of the diagram, with its arrows
    */
    public PianoRollBox getDiagramBox()
    {
        return boxOf(getListWidth(), BAR_HEIGHT, width - getListWidth(), getMiddle() - BAR_HEIGHT);
    }

    private double getArrowWidth()
    {
        return width < NARROW_WIDTH ? NARROW_ARROW_WIDTH : ARROW_WIDTH;
    }

    /**
    The box of a column of the diagram: MODULATOR, CARRIER or, for the sound that both make, VOICE
    */
    public PianoRollBox getColumnBox(FmInstrumentSection section)
    {
        final PianoRollBox area = getDiagramBox();
        final double column = Math.max(0.0, (area.getWidth() - 2.0 * getArrowWidth() - 4.0 * GAP) / 3.0);
        final int index = section == FmInstrumentSection.MODULATOR ? 0 : section == FmInstrumentSection.CARRIER ? 1 : 2;
        return boxOf(area.getX() + 2.0 * GAP + index * (column + getArrowWidth()), area.getY() + FEEDBACK_HEIGHT, column,
            area.getHeight() - FEEDBACK_HEIGHT - BELOW_BOXES);
    }

    /**
    Where the feedback is written, over the modulator
    */
    public PianoRollBox getFeedbackBox()
    {
        final PianoRollBox modulator = getColumnBox(FmInstrumentSection.MODULATOR);
        return boxOf(modulator.getX(), getDiagramBox().getY() + 4.0, modulator.getWidth() + getArrowWidth(),
            FEEDBACK_HEIGHT - 8.0);
    }

    /**
    The plot of the wave of a column, under its title
    */
    public PianoRollBox getWaveBox(FmInstrumentSection section)
    {
        final PianoRollBox column = getColumnBox(section);
        final double free = column.getHeight() - TITLE_HEIGHT - FmInstrumentPart.FIELDS * FIELD_HEIGHT - GAP;
        final double part = section == FmInstrumentSection.VOICE ? free : 0.5 * (free - GAP);
        return boxOf(column.getX() + GAP, column.getY() + TITLE_HEIGHT, column.getWidth() - 2.0 * GAP, part);
    }

    /**
    The plot of the envelope of an operator, under its wave
    */
    public PianoRollBox getEnvelopeBox(FmInstrumentSection section)
    {
        final PianoRollBox above = getWaveBox(section);
        return boxOf(above.getX(), above.getBottom() + GAP, above.getWidth(), above.getHeight());
    }

    /**
    The line of a register of an operator, or of one of the texts of the sound, under the plots
    */
    public PianoRollBox getFieldBox(FmInstrumentSection section, int field)
    {
        final PianoRollBox column = getColumnBox(section);
        return new PianoRollBox(column.getX() + 2.0, column.getBottom() - 2.0 - (FmInstrumentPart.FIELDS - field) *
            FIELD_HEIGHT, Math.max(0.0, column.getWidth() - 4.0), FIELD_HEIGHT);
    }

    /**
    The line of the sound that has the offset of the key
    */
    public PianoRollBox getKeyOffsetBox()
    {
        return getFieldBox(FmInstrumentSection.VOICE, 1);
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

    public FmInstrumentViewPart findPart(double x, double y)
    {
        for ( int i = 0; i < BUTTONS.length; i++ ) {
            if ( getButtonBox(BUTTONS[i]).contains(x, y) ) {
                return FmInstrumentViewPart.of(BUTTONS[i], -1);
            }
        }
        for ( int i = 0; i < 2; i++ ) {
            if ( getVoiceButtonBox(i).contains(x, y) ) {
                return FmInstrumentViewPart.of(FmInstrumentViewPartKind.VOICE, i);
            }
        }
        if ( getListScrollBox().contains(x, y) ) {
            return FmInstrumentViewPart.of(FmInstrumentViewPartKind.LIST_SCROLL, -1);
        }
        if ( getListBox().contains(x, y) ) {
            final int row = firstRow + (int)Math.floor((y - getListBox().getY()) / ROW_HEIGHT);
            return row < getListSize() && getRowBox(getListStart() + row).getBottom() <= getMiddle() ?
                FmInstrumentViewPart.of(FmInstrumentViewPartKind.INSTRUMENT, getListStart() + row) :
                FmInstrumentViewPart.of(FmInstrumentViewPartKind.NONE, -1);
        }
        if ( getDiagramBox().contains(x, y) ) {
            return findElement(x, y);
        }
        if ( getSoundBox().contains(x, y) ) {
            return FmInstrumentViewPart.of(FmInstrumentViewPartKind.WAVE, -1);
        }
        final int key = getKeyboard().findKey(x, y);
        return key >= 0 ? FmInstrumentViewPart.of(FmInstrumentViewPartKind.KEY, key) :
            FmInstrumentViewPart.of(FmInstrumentViewPartKind.NONE, -1);
    }

    private FmInstrumentViewPart findElement(double x, double y)
    {
        FmInstrumentPart element = FmInstrumentPart.ofInstrument();
        if ( getFeedbackBox().contains(x, y) ) {
            element = new FmInstrumentPart(FmInstrumentSection.FEEDBACK, voiceIndex, FmInstrumentPart.NONE);
        }
        else if ( getKeyOffsetBox().contains(x, y) ) {
            element = new FmInstrumentPart(FmInstrumentSection.KEY_OFFSET, voiceIndex, FmInstrumentPart.NONE);
        }
        else if ( getColumnBox(FmInstrumentSection.VOICE).contains(x, y) ) {
            element = new FmInstrumentPart(FmInstrumentSection.VOICE, voiceIndex, FmInstrumentPart.NONE);
        }
        else if ( getColumnBox(FmInstrumentSection.MODULATOR).contains(x, y) ) {
            element = new FmInstrumentPart(FmInstrumentSection.MODULATOR, voiceIndex,
                findField(FmInstrumentSection.MODULATOR, x, y));
        }
        else if ( getColumnBox(FmInstrumentSection.CARRIER).contains(x, y) ) {
            element = new FmInstrumentPart(FmInstrumentSection.CARRIER, voiceIndex,
                findField(FmInstrumentSection.CARRIER, x, y));
        }
        return new FmInstrumentViewPart(element.getSection() == FmInstrumentSection.INSTRUMENT ?
            FmInstrumentViewPartKind.NONE : FmInstrumentViewPartKind.DIAGRAM, -1, element);
    }

    private int findField(FmInstrumentSection section, double x, double y)
    {
        for ( int i = 0; i < FmInstrumentPart.FIELDS; i++ ) {
            if ( getFieldBox(section, i).contains(x, y) ) {
                return i;
            }
        }
        return FmInstrumentPart.NONE;
    }

    //= Texts ==================================================================

    public static String getFieldTitle(int field)
    {
        return FIELD_TITLES[field];
    }

    /**
    The value of a register of an operator of the voice shown
    */
    private int registerOf(FmInstrumentSection section, int field)
    {
        final boolean first = section == FmInstrumentSection.MODULATOR;
        switch ( field ) {
          case FmInstrumentPart.TREMOLO_VIBRATO:
            return OplRegisters.flagsOf(first ? getVoice().getModulator() : getVoice().getCarrier());
          case FmInstrumentPart.ATTACK_DECAY:
            return OplRegisters.attackAndDecayOf(first ? getVoice().getModulator() : getVoice().getCarrier());
          case FmInstrumentPart.SUSTAIN_RELEASE:
            return OplRegisters.sustainAndReleaseOf(first ? getVoice().getModulator() : getVoice().getCarrier());
          case FmInstrumentPart.WAVEFORM:
            return OplRegisters.waveformOf(first ? getVoice().getModulator() : getVoice().getCarrier());
          default:
            return OplRegisters.levelsOf(first ? getVoice().getModulator() : getVoice().getCarrier());
        }
    }

    /**
    What a register of an operator of the voice shown says
    */
    public String getFieldText(FmInstrumentSection section, int field)
    {
        final int value = registerOf(section, field);
        switch ( field ) {
          case FmInstrumentPart.TREMOLO_VIBRATO:
            return OplRegisterText.describeFlags(value);
          case FmInstrumentPart.ATTACK_DECAY:
            return OplRegisterText.describeAttackAndDecay(value);
          case FmInstrumentPart.SUSTAIN_RELEASE:
            return OplRegisterText.describeSustainAndRelease(value);
          case FmInstrumentPart.WAVEFORM:
            return OplRegisterText.describeWaveform(value);
          case FmInstrumentPart.SCALE:
            return OplRegisterText.describeScaling(value);
          default:
            return OplRegisterText.describeLevel(value);
        }
    }

    /**
    The lines under the wave of the sound, up to the ones of an operator; the second one is the offset of the key
    */
    public String getSoundText(int line)
    {
        final FmInstrument shown = getInstrument();
        final double pitch = getPitch();
        switch ( line ) {
          case 0:
            return GeneralMidi.getNoteName(shownKey) + " sounds " + GeneralMidi.getNoteName((int)Math.round(pitch)) +
                ", " + Math.round(FmSynthesizer.frequencyOf(pitch)) + " Hz";
          case 1:
            return "Key " + (getVoice().getKeyOffset() < 0 ? "" : "+") + getVoice().getKeyOffset() + " semitones";
          case 2:
            return shown.hasFixedKey() ? "Every key plays " + GeneralMidi.getNoteName(shown.getFixedKey()) : "";
          case 3:
            return !shown.isDoubleVoice() ? voiceIndex == 0 ? "" : "This voice is not played" :
                "Voice 2 at " + Math.round(100.0 * shown.getDetune()) + " cents";
          default:
            return "";
        }
    }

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
            return describeElement(hovered.getElement());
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
        return bank.hasPercussion(key) ? getInstrumentText(bank.getProgramCount() + key - bank.getFirstPercussionKey()) :
            "key " + key + ", without an instrument";
    }

    private String describeElement(FmInstrumentPart element)
    {
        switch ( element.getSection() ) {
          case FEEDBACK:
            return OplRegisterText.withByte(OplRegisters.connectionOf(getVoice()),
                OplRegisterText.describeConnection(OplRegisters.connectionOf(getVoice())));
          case KEY_OFFSET:
            return "The semitones from the key of the note to the one that sounds";
          case VOICE:
            return getVoice().isAdditive() ? "The sum of both operators" :
                "The carrier, with its phase moved by the modulator";
          default:
            return (element.getSection() == FmInstrumentSection.MODULATOR ? "Modulator" : "Carrier") +
                (element.getField() == FmInstrumentPart.NONE ?
                    ": its wave, and its envelope with the key pressed for a second" :
                    ", " + getFieldTitle(element.getField()).toLowerCase() + " " +
                    OplRegisterText.withByte(registerOf(element.getSection(), element.getField()),
                        getFieldText(element.getSection(), element.getField())));
        }
    }
}
