package vsdk.toolkit.gui.music.fmsynthesis;

import vsdk.toolkit.gui.music.InstrumentView;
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
The `InstrumentView` of an `FmInstrumentBank`, which shows how an instrument of FM synthesis works: the diagram of a
voice of the one chosen has its modulator and its carrier, each one with its wave, its envelope and its registers, how
the first one moves its own phase and the one of the second one, and the wave that they make. While a note plays, the
waves are the ones of that moment of their envelopes. The tabs choose the voice, and the elements of the diagram are the
numbers of `FmInstrumentPart`. `FmInstrumentViewPainter` gives what to draw.
*/
public class FmInstrumentView extends InstrumentView
{
    /// The seconds that the envelopes are drawn with the key pressed, and after it is released
    public static final double PRESSED_SECONDS = 1.0;
    public static final double RELEASED_SECONDS = 0.6;

    private static final int VOICES = 2;
    /// The pixels between the boxes of the diagram, for the arrows
    private static final double ARROW_WIDTH = 46.0;
    private static final double NARROW_ARROW_WIDTH = 22.0;
    /// The pixels over the boxes of the diagram, for the feedback, and under them, for a modulator that is heard
    private static final double FEEDBACK_HEIGHT = 26.0;
    private static final double BELOW_BOXES = 18.0;
    /// BORROW: constant.
    private static final String[] FIELD_TITLES = {
        "Flags", "Attack, decay", "Sustain, release", "Waveform", "Scaling", "Level"
    };

    private final FmInstrumentBank bank;
    private int tab;
    private FmInstrumentPart selected;
    private final FmVoiceMonitor monitor;

    public FmInstrumentView(FmInstrumentBank inBank, String inTitle)
    {
        super(inTitle);
        bank = inBank;
        tab = 0;
        selected = FmInstrumentPart.ofInstrument();
        monitor = new FmVoiceMonitor();
    }

    //= The instruments ========================================================

    @Override
    public int getProgramCount()
    {
        return bank.getProgramCount();
    }

    @Override
    public int getPercussionCount()
    {
        return bank.getPercussionCount();
    }

    @Override
    public int getFirstPercussionKey()
    {
        return bank.getFirstPercussionKey();
    }

    @Override
    public boolean hasPercussion(int key)
    {
        return bank.hasPercussion(key);
    }

    @Override
    public String getInstrumentName(int index)
    {
        return bank.getInstrument(index).getName();
    }

    public FmInstrument getInstrument()
    {
        return bank.getInstrument(getInstrumentIndex());
    }

    /**
    Shows an instrument, and the voice of the part selected in it
    */
    public void select(int instrument, FmInstrumentPart part)
    {
        selectElement(instrument, part.getNumber());
    }

    @Override
    protected void showInstrument()
    {
        tab = 0;
        monitor.stop();
    }

    @Override
    protected void showElement(int element)
    {
        selected = FmInstrumentPart.ofNumber(element);
        if ( selected.getVoice() != FmInstrumentPart.NONE ) {
            setTab(selected.getVoice());
        }
    }

    /**
    The part of the instrument shown as selected
    */
    public FmInstrumentPart getSelected()
    {
        return selected;
    }

    //= The voices =============================================================

    @Override
    public int getTabCount()
    {
        return VOICES;
    }

    @Override
    public String getTabText(int index)
    {
        return "Voice " + (index + 1);
    }

    /**
    The voice shown: 0 for the first one and 1 for the second one
    */
    @Override
    public int getTab()
    {
        return tab;
    }

    @Override
    public void setTab(int inTab)
    {
        if ( inTab == tab ) {
            return;
        }
        tab = inTab;
        // The envelopes of the other voice are not the ones of the note that plays
        monitor.stop();
    }

    @Override
    public boolean isTabPlayed(int index)
    {
        return index == 0 || getInstrument().isDoubleVoice();
    }

    public FmVoice getVoice()
    {
        return getInstrument().getVoice(tab);
    }

    /**
    Whether the voice shown is heard in the notes of the instrument
    */
    public boolean isVoicePlayed()
    {
        return isTabPlayed(tab);
    }

    //= The notes ==============================================================

    @Override
    protected void startMonitor(int key)
    {
        monitor.start(getInstrument(), tab, key);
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

    public FmVoiceMonitor getMonitor()
    {
        return monitor;
    }

    /**
    The pitch of the voice shown in the key shown, in semitones from the key 0
    */
    public double getPitch()
    {
        return FmSynthesizer.pitchOf(getInstrument(), tab, getShownKey());
    }

    //= Where the diagram is ===================================================

    private double getArrowWidth()
    {
        return isNarrow() ? NARROW_ARROW_WIDTH : ARROW_WIDTH;
    }

    /**
    The box of a column of the diagram: MODULATOR, CARRIER or, for the sound that both make, VOICE
    */
    public PianoRollBox getColumnBox(FmInstrumentSection section)
    {
        final PianoRollBox area = getDiagramBox();
        final double column = Math.max(0.0, (area.getWidth() - 2.0 * getArrowWidth() - 4.0 * GAP) / 3.0);
        final int index = section == FmInstrumentSection.MODULATOR ? 0 : section == FmInstrumentSection.CARRIER ? 1 : 2;
        return boxOf(area.getX() + 2.0 * GAP + index * (column + getArrowWidth()), area.getY() + FEEDBACK_HEIGHT,
            column,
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

    @Override
    protected int findElement(double x, double y)
    {
        FmInstrumentPart element = FmInstrumentPart.ofInstrument();
        if ( getFeedbackBox().contains(x, y) ) {
            element = new FmInstrumentPart(FmInstrumentSection.FEEDBACK, tab, FmInstrumentPart.NONE);
        }
        else if ( getKeyOffsetBox().contains(x, y) ) {
            element = new FmInstrumentPart(FmInstrumentSection.KEY_OFFSET, tab, FmInstrumentPart.NONE);
        }
        else if ( getColumnBox(FmInstrumentSection.VOICE).contains(x, y) ) {
            element = new FmInstrumentPart(FmInstrumentSection.VOICE, tab, FmInstrumentPart.NONE);
        }
        else if ( getColumnBox(FmInstrumentSection.MODULATOR).contains(x, y) ) {
            element = new FmInstrumentPart(FmInstrumentSection.MODULATOR, tab,
                findField(FmInstrumentSection.MODULATOR, x, y));
        }
        else if ( getColumnBox(FmInstrumentSection.CARRIER).contains(x, y) ) {
            element = new FmInstrumentPart(FmInstrumentSection.CARRIER, tab,
                findField(FmInstrumentSection.CARRIER, x, y));
        }
        return element.getNumber();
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
            return GeneralMidi.getNoteName(getShownKey()) + " sounds " +
                GeneralMidi.getNoteName((int)Math.round(pitch)) +
                ", " + Math.round(FmSynthesizer.frequencyOf(pitch)) + " Hz";
          case 1:
            return "Key " + (getVoice().getKeyOffset() < 0 ? "" : "+") + getVoice().getKeyOffset() + " semitones";
          case 2:
            return shown.hasFixedKey() ? "Every key plays " + GeneralMidi.getNoteName(shown.getFixedKey()) : "";
          case 3:
            return !shown.isDoubleVoice() ? tab == 0 ? "" : "This voice is not played" :
                "Voice 2 at " + Math.round(100.0 * shown.getDetune()) + " cents";
          default:
            return "";
        }
    }

    @Override
    protected String describeElement(int number)
    {
        final FmInstrumentPart element = FmInstrumentPart.ofNumber(number);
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
