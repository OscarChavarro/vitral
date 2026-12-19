package vsdk.toolkit.render.music;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.gui.music.PianoKeyboard;
import vsdk.toolkit.gui.music.fmsynthesis.FmInstrumentView;
import vsdk.toolkit.gui.music.fmsynthesis.FmInstrumentViewPart;
import vsdk.toolkit.gui.music.fmsynthesis.FmInstrumentViewPartKind;
import vsdk.toolkit.gui.music.pianoroll.PianoRollBox;
import vsdk.toolkit.media.music.GeneralMidi;
import vsdk.toolkit.media.music.synthesis.FmEnvelopeCurve;
import vsdk.toolkit.media.music.synthesis.FmInstrumentPart;
import vsdk.toolkit.media.music.synthesis.FmInstrumentSection;
import vsdk.toolkit.media.music.synthesis.FmOperator;
import vsdk.toolkit.media.music.synthesis.FmSynthesizer;
import vsdk.toolkit.media.music.synthesis.FmVoice;
import vsdk.toolkit.media.music.synthesis.FmVoiceMonitor;
import vsdk.toolkit.media.music.synthesis.FmVoiceWave;
import vsdk.toolkit.render.gizmo.Gizmo2DDrawList;
import vsdk.toolkit.render.gizmo.InputGizmo2DPainter;

/**
Draws an `FmInstrumentView` in a `Gizmo2DDrawList`, in pixels from the upper left corner of the surface, for any backend
that draws those lists. What is of the modulator is orange, what is of the carrier is blue, and what is heard is green;
the part selected has a white frame, and a voice that the instrument does not play is pale.
*/
public final class FmInstrumentViewPainter
{
    private static final int FONT_SIZE = 12;
    private static final int SMALL_FONT_SIZE = 10;
    /// The periods of the note in the plots of the waves, and the samples of each one
    private static final int TURNS = 2;
    private static final int SAMPLES_PER_TURN = 256;
    /// The decibels from the top to the bottom of the plot of an envelope
    private static final double ENVELOPE_RANGE = 60.0;
    /// The sample of what is heard that reaches the side of its plot
    private static final double FULL_SAMPLE = 0.5;
    private static final double ARROW_HEAD = 5.0;
    private static final double SMALLEST_PLOT = 12.0;

    private static final ColorRgb BACKGROUND = new ColorRgb(0.08, 0.085, 0.10);
    private static final ColorRgb PANEL = new ColorRgb(0.16, 0.17, 0.20);
    private static final ColorRgb PANEL_LINE = new ColorRgb(0.28, 0.30, 0.35);
    private static final ColorRgb BUTTON = new ColorRgb(0.27, 0.29, 0.34);
    private static final ColorRgb HOVERED_BUTTON = new ColorRgb(0.36, 0.39, 0.46);
    private static final ColorRgb EMPTY_BUTTON = new ColorRgb(0.20, 0.21, 0.24);
    private static final ColorRgb ACTIVE = new ColorRgb(0.36, 0.78, 0.89);
    private static final ColorRgb TEXT = new ColorRgb(0.90, 0.91, 0.93);
    private static final ColorRgb DIM_TEXT = new ColorRgb(0.62, 0.65, 0.70);
    private static final ColorRgb FAINT_TEXT = new ColorRgb(0.38, 0.40, 0.45);
    private static final ColorRgb DARK_TEXT = new ColorRgb(0.08, 0.09, 0.11);
    private static final ColorRgb WHITE = new ColorRgb(1.0, 1.0, 1.0);
    private static final ColorRgb WHITE_KEY = new ColorRgb(0.92, 0.92, 0.90);
    private static final ColorRgb BLACK_KEY = new ColorRgb(0.12, 0.12, 0.13);
    private static final ColorRgb MODULATOR = new ColorRgb(0.97, 0.66, 0.36);
    private static final ColorRgb CARRIER = new ColorRgb(0.45, 0.70, 1.0);
    private static final ColorRgb SOUND = new ColorRgb(0.52, 0.88, 0.56);

    private FmInstrumentViewPainter()
    {
    }

    /**
    @param measurer measures the texts as the backend draws them
    */
    public static void paint(Gizmo2DDrawList out, FmInstrumentView view, InputGizmo2DPainter.TextMeasurer measurer)
    {
        fillArea(out, 0.0, 0.0, view.getWidth(), view.getHeight(), BACKGROUND);
        paintList(out, view, measurer);
        paintInstrumentBar(out, view, measurer);
        paintDiagram(out, view, measurer);
        paintPianoBar(out, view, measurer);
        paintSound(out, view);
        paintPiano(out, view);
    }

    //= Drawing ================================================================

    private static void fill(Gizmo2DDrawList out, PianoRollBox box, ColorRgb color)
    {
        if ( box.getWidth() > 0.0 && box.getHeight() > 0.0 ) {
            out.addOverlayRectangle(box.getX(), box.getY(), box.getWidth(), box.getHeight(), color);
        }
    }

    private static void fillArea(Gizmo2DDrawList out, double x, double y, double width, double height, ColorRgb color)
    {
        fill(out, new PianoRollBox(x, y, width, height), color);
    }

    private static void frame(Gizmo2DDrawList out, PianoRollBox box, double width, ColorRgb color)
    {
        fillArea(out, box.getX(), box.getY(), box.getWidth(), width, color);
        fillArea(out, box.getX(), box.getBottom() - width, box.getWidth(), width, color);
        fillArea(out, box.getX(), box.getY(), width, box.getHeight(), color);
        fillArea(out, box.getRight() - width, box.getY(), width, box.getHeight(), color);
    }

    /**
    A text from its left side, centered on a height, without its last letters when it is wider than its place
    */
    private static void addText(Gizmo2DDrawList out, String text, double left, double middle, double width,
                                ColorRgb color, int fontSize, InputGizmo2DPainter.TextMeasurer measurer)
    {
        String shown = text;
        int length = text.length();
        while ( length > 0 && measurer.getTextWidth(shown, fontSize) > width ) {
            length--;
            shown = text.substring(0, length) + "...";
        }
        if ( length > 0 ) {
            out.addOverlayLabel(left + 0.5 * measurer.getTextWidth(shown, fontSize), middle, shown, color, fontSize,
                Gizmo2DDrawList.Alignment.CENTER);
        }
    }

    private static void addCenteredText(Gizmo2DDrawList out, String text, PianoRollBox box, ColorRgb color,
                                        int fontSize)
    {
        out.addOverlayLabel(box.getX() + 0.5 * box.getWidth(), box.getY() + 0.5 * box.getHeight(), text, color,
            fontSize, Gizmo2DDrawList.Alignment.CENTER);
    }

    private static ColorRgb mix(ColorRgb first, ColorRgb second, double part)
    {
        return new ColorRgb(first.r() + (second.r() - first.r()) * part, first.g() + (second.g() - first.g()) * part,
            first.b() + (second.b() - first.b()) * part);
    }

    private static boolean isHovered(FmInstrumentView view, FmInstrumentViewPartKind kind, int index)
    {
        return view.getHovered().getKind() == kind && view.getHovered().getIndex() == index;
    }

    private static void paintButton(Gizmo2DDrawList out, FmInstrumentView view, FmInstrumentViewPartKind kind,
                                    String text, boolean active)
    {
        final PianoRollBox box = view.getButtonBox(kind);
        fill(out, box, active ? ACTIVE : isHovered(view, kind, -1) ? HOVERED_BUTTON : BUTTON);
        addCenteredText(out, text, box, active ? DARK_TEXT : TEXT, FONT_SIZE);
    }

    private static void paintArrow(Gizmo2DDrawList out, double x0, double x1, double y, ColorRgb color)
    {
        out.addOverlayLine(x0, y, x1 - ARROW_HEAD, y, color, 2.0);
        out.addOverlayPolygon(new double[] { x1 - 2.0 * ARROW_HEAD, x1, x1 - 2.0 * ARROW_HEAD },
            new double[] { y - ARROW_HEAD, y, y + ARROW_HEAD }, color);
    }

    //= The instruments ========================================================

    private static void paintInstrumentBar(Gizmo2DDrawList out, FmInstrumentView view,
                                           InputGizmo2DPainter.TextMeasurer measurer)
    {
        fillArea(out, 0.0, 0.0, view.getWidth(), FmInstrumentView.BAR_HEIGHT, PANEL);
        paintButton(out, view, FmInstrumentViewPartKind.PROGRAMS, "Programs", !view.isPercussion());
        paintButton(out, view, FmInstrumentViewPartKind.PERCUSSIONS, "Percussion", view.isPercussion());
        paintButton(out, view, FmInstrumentViewPartKind.PREVIOUS, "<", false);
        paintButton(out, view, FmInstrumentViewPartKind.NEXT, ">", false);
        for ( int i = 0; i < 2; i++ ) {
            final PianoRollBox box = view.getVoiceButtonBox(i);
            final boolean active = view.getVoiceIndex() == i;
            final boolean played = i == 0 || view.getInstrument().isDoubleVoice();
            fill(out, box, active ? ACTIVE : isHovered(view, FmInstrumentViewPartKind.VOICE, i) ? HOVERED_BUTTON :
                played ? BUTTON : EMPTY_BUTTON);
            addCenteredText(out, "Voice " + (i + 1), box, active ? DARK_TEXT : played ? TEXT : FAINT_TEXT, FONT_SIZE);
        }
        final double left = view.getButtonBox(FmInstrumentViewPartKind.NEXT).getRight() + 2.0 * FmInstrumentView.GAP;
        addText(out, view.getInstrumentText(view.getInstrumentIndex()), left, 0.5 * FmInstrumentView.BAR_HEIGHT,
            view.getVoiceButtonBox(0).getX() - left - FmInstrumentView.GAP, TEXT, FONT_SIZE, measurer);
    }

    private static void paintList(Gizmo2DDrawList out, FmInstrumentView view,
                                  InputGizmo2DPainter.TextMeasurer measurer)
    {
        final PianoRollBox list = view.getListBox();
        fill(out, list, PANEL);
        for ( int i = view.getFirstRow(); i < view.getListSize(); i++ ) {
            final int index = view.getListStart() + i;
            final PianoRollBox row = view.getRowBox(index);
            if ( row.getBottom() > list.getBottom() ) {
                break;
            }
            final boolean shown = index == view.getInstrumentIndex();
            if ( shown || isHovered(view, FmInstrumentViewPartKind.INSTRUMENT, index) ) {
                fill(out, row, shown ? ACTIVE : HOVERED_BUTTON);
            }
            addText(out, view.getInstrumentText(index), row.getX() + FmInstrumentView.GAP,
                row.getY() + 0.5 * row.getHeight(), row.getWidth() - 2.0 * FmInstrumentView.GAP,
                shown ? DARK_TEXT : TEXT, FONT_SIZE, measurer);
        }
        fill(out, view.getListScrollBox(), EMPTY_BUTTON);
        final PianoRollBox thumb = view.getListThumbBox();
        fillArea(out, thumb.getX() + 2.0, thumb.getY() + 1.0, thumb.getWidth() - 4.0, thumb.getHeight() - 2.0,
            isHovered(view, FmInstrumentViewPartKind.LIST_SCROLL, -1) ? DIM_TEXT : FAINT_TEXT);
    }

    //= The diagram ============================================================

    private static void paintDiagram(Gizmo2DDrawList out, FmInstrumentView view,
                                     InputGizmo2DPainter.TextMeasurer measurer)
    {
        if ( view.getDiagramBox().getWidth() <= 0.0 || view.getColumnBox(FmInstrumentSection.VOICE).getWidth() <= 0.0 ) {
            return;
        }
        final FmVoice voice = view.getVoice();
        final FmVoiceMonitor monitor = view.getMonitor();
        final FmVoiceWave wave = monitor.isActive() ?
            new FmVoiceWave(voice, monitor.getModulatorLoss(), monitor.getCarrierLoss(), TURNS, SAMPLES_PER_TURN) :
            FmVoiceWave.atTheTop(voice, TURNS, SAMPLES_PER_TURN);
        paintConnections(out, view, measurer);
        paintOperator(out, view, FmInstrumentSection.MODULATOR, voice.getModulator(), wave, measurer);
        paintOperator(out, view, FmInstrumentSection.CARRIER, voice.getCarrier(), wave, measurer);
        paintVoice(out, view, wave, measurer);
    }

    /**
    The color of a section, paler when its voice is not played
    */
    private static ColorRgb colorOf(FmInstrumentView view, FmInstrumentSection section)
    {
        final ColorRgb color = section == FmInstrumentSection.CARRIER ? CARRIER :
            section == FmInstrumentSection.VOICE || section == FmInstrumentSection.KEY_OFFSET ? SOUND : MODULATOR;
        return view.isVoicePlayed() ? color : mix(color, PANEL, 0.55);
    }

    /**
    What the modulator does: it moves its own phase, over it, and either the one of the carrier, by the arrow between
    them, or nothing more, and then it goes under the carrier to the sound
    */
    private static void paintConnections(Gizmo2DDrawList out, FmInstrumentView view,
                                         InputGizmo2DPainter.TextMeasurer measurer)
    {
        final PianoRollBox modulator = view.getColumnBox(FmInstrumentSection.MODULATOR);
        final PianoRollBox carrier = view.getColumnBox(FmInstrumentSection.CARRIER);
        final PianoRollBox sound = view.getColumnBox(FmInstrumentSection.VOICE);
        final PianoRollBox plot = view.getWaveBox(FmInstrumentSection.CARRIER);
        final double y = plot.getY() + 0.5 * plot.getHeight();
        final ColorRgb color = colorOf(view, FmInstrumentSection.MODULATOR);
        paintArrow(out, carrier.getRight(), sound.getX(), y, colorOf(view, FmInstrumentSection.CARRIER));
        if ( view.getVoice().isAdditive() ) {
            final double low = modulator.getBottom() + 9.0;
            final double to = sound.getX() + 0.5 * sound.getWidth();
            final double from = modulator.getX() + 0.5 * modulator.getWidth();
            out.addOverlayLine(from, modulator.getBottom(), from, low, color, 2.0);
            out.addOverlayLine(from, low, to, low, color, 2.0);
            out.addOverlayLine(to, low, to, sound.getBottom() + ARROW_HEAD, color, 2.0);
            out.addOverlayPolygon(new double[] { to - ARROW_HEAD, to, to + ARROW_HEAD },
                new double[] { sound.getBottom() + 2.0 * ARROW_HEAD, sound.getBottom(),
                               sound.getBottom() + 2.0 * ARROW_HEAD }, color);
        }
        else {
            paintArrow(out, modulator.getRight(), carrier.getX(), y, color);
            addCenteredText(out, "phase", new PianoRollBox(modulator.getRight(), y - 18.0,
                carrier.getX() - modulator.getRight(), 12.0), color, SMALL_FONT_SIZE);
        }
        paintFeedback(out, view, modulator, color, measurer);
    }

    private static void paintFeedback(Gizmo2DDrawList out, FmInstrumentView view, PianoRollBox modulator,
                                      ColorRgb color, InputGizmo2DPainter.TextMeasurer measurer)
    {
        final PianoRollBox box = view.getFeedbackBox();
        final int feedback = view.getVoice().getFeedback();
        final double y = box.getY() + 0.5 * box.getHeight();
        final String shortText = feedback == 0 ? "no feedback" : "feedback " + feedback;
        final String longText = feedback == 0 ? shortText : shortText + " of " + FmVoice.LAST_FEEDBACK;
        final boolean fits = measurer.getTextWidth(longText, FONT_SIZE) < modulator.getWidth() - 40.0;
        final String text = fits ? longText : shortText;
        final double textWidth = measurer.getTextWidth(text, FONT_SIZE);
        final double left = modulator.getX() + 0.5 * (modulator.getWidth() - textWidth);
        if ( feedback > 0 ) {
            final double front = modulator.getX() + 12.0;
            final double back = modulator.getRight() - 12.0;
            out.addOverlayLine(back, modulator.getY(), back, y, color, 2.0);
            out.addOverlayLine(back, y, Math.min(back, left + textWidth + 4.0), y, color, 2.0);
            out.addOverlayLine(Math.max(front, left - 4.0), y, front, y, color, 2.0);
            out.addOverlayLine(front, y, front, modulator.getY() - ARROW_HEAD, color, 2.0);
            out.addOverlayPolygon(new double[] { front - ARROW_HEAD, front, front + ARROW_HEAD },
                new double[] { modulator.getY() - 2.0 * ARROW_HEAD, modulator.getY(),
                               modulator.getY() - 2.0 * ARROW_HEAD }, color);
        }
        addText(out, text, left, y, textWidth, isSelected(view, FmInstrumentSection.FEEDBACK) ? WHITE :
            feedback == 0 ? DIM_TEXT : color, FONT_SIZE, measurer);
        if ( isSelected(view, FmInstrumentSection.FEEDBACK) || isPointed(view, FmInstrumentSection.FEEDBACK) ) {
            frame(out, new PianoRollBox(left - 5.0, box.getY(), textWidth + 10.0, box.getHeight()), 1.0,
                isSelected(view, FmInstrumentSection.FEEDBACK) ? WHITE : DIM_TEXT);
        }
    }

    private static boolean isSelected(FmInstrumentView view, FmInstrumentSection section)
    {
        return view.getSelected().isSection(section, view.getVoiceIndex());
    }

    private static boolean isPointed(FmInstrumentView view, FmInstrumentSection section)
    {
        final FmInstrumentViewPart hovered = view.getHovered();
        return hovered.getKind() == FmInstrumentViewPartKind.DIAGRAM &&
            hovered.getElement().isSection(section, view.getVoiceIndex());
    }

    /**
    The box of a column with its title, framed in white when it is selected and no register of it is
    */
    private static void paintColumn(Gizmo2DDrawList out, FmInstrumentView view, FmInstrumentSection section,
                                    String title, InputGizmo2DPainter.TextMeasurer measurer)
    {
        final PianoRollBox box = view.getColumnBox(section);
        final ColorRgb color = colorOf(view, section);
        fill(out, box, PANEL);
        addText(out, title, box.getX() + FmInstrumentView.GAP, box.getY() + 0.5 * FmInstrumentView.TITLE_HEIGHT,
            box.getWidth() - 2.0 * FmInstrumentView.GAP, color, FONT_SIZE, measurer);
        final boolean selected = isSelected(view, section) &&
            view.getSelected().getField() == FmInstrumentPart.NONE;
        frame(out, box, selected ? 2.0 : 1.0, selected ? WHITE : isPointed(view, section) ? color :
            mix(PANEL, color, 0.5));
    }

    private static void paintOperator(Gizmo2DDrawList out, FmInstrumentView view, FmInstrumentSection section,
                                      FmOperator operator, FmVoiceWave wave,
                                      InputGizmo2DPainter.TextMeasurer measurer)
    {
        final boolean first = section == FmInstrumentSection.MODULATOR;
        final ColorRgb color = colorOf(view, section);
        paintColumn(out, view, section, first ? "Modulator" : "Carrier", measurer);
        paintWave(out, view.getWaveBox(section), wave, section, 1.0, color);
        paintEnvelope(out, view, section, operator, color, measurer);
        for ( int i = 0; i < FmInstrumentPart.FIELDS; i++ ) {
            final boolean selected = isSelected(view, section) && view.getSelected().getField() == i;
            final boolean pointed = isPointed(view, section) && view.getHovered().getElement().getField() == i;
            paintField(out, view.getFieldBox(section, i), FmInstrumentView.getFieldTitle(i),
                view.getFieldText(section, i), selected, pointed, measurer);
        }
    }

    private static void paintField(Gizmo2DDrawList out, PianoRollBox box, String name, String text, boolean selected,
                                   boolean pointed, InputGizmo2DPainter.TextMeasurer measurer)
    {
        if ( pointed ) {
            fill(out, box, HOVERED_BUTTON);
        }
        final double middle = box.getY() + 0.5 * box.getHeight();
        final double nameWidth = name.isEmpty() ? 0.0 : Math.min(0.5 * box.getWidth(), 88.0);
        addText(out, name, box.getX() + 4.0, middle, nameWidth - 4.0, DIM_TEXT, SMALL_FONT_SIZE, measurer);
        addText(out, text, box.getX() + 4.0 + nameWidth, middle, box.getWidth() - nameWidth - 8.0, TEXT,
            SMALL_FONT_SIZE, measurer);
        if ( selected ) {
            frame(out, box, 1.0, WHITE);
        }
    }

    private static void paintVoice(Gizmo2DDrawList out, FmInstrumentView view, FmVoiceWave wave,
                                   InputGizmo2DPainter.TextMeasurer measurer)
    {
        final FmInstrumentSection section = FmInstrumentSection.VOICE;
        final boolean additive = view.getVoice().isAdditive();
        paintColumn(out, view, section, additive ? "Sound: both added" : "Sound: the carrier moved", measurer);
        paintWave(out, view.getWaveBox(section), wave, section, additive ? 2.0 : 1.0, colorOf(view, section));
        for ( int i = 0; i < FmInstrumentPart.FIELDS; i++ ) {
            final String text = view.getSoundText(i);
            if ( !text.isEmpty() ) {
                paintField(out, view.getFieldBox(section, i), "", text,
                    i == 1 && isSelected(view, FmInstrumentSection.KEY_OFFSET),
                    i == 1 && isPointed(view, FmInstrumentSection.KEY_OFFSET), measurer);
            }
        }
    }

    /**
    @param section MODULATOR, CARRIER or VOICE, for the sound
    @param limit the sample that reaches the side of the plot
    */
    private static void paintWave(Gizmo2DDrawList out, PianoRollBox box, FmVoiceWave wave, FmInstrumentSection section,
                                  double limit, ColorRgb color)
    {
        if ( box.getHeight() < SMALLEST_PLOT || box.getWidth() < SMALLEST_PLOT ) {
            return;
        }
        fill(out, box, BACKGROUND);
        final double middle = box.getY() + 0.5 * box.getHeight();
        final double scale = (0.5 * box.getHeight() - 2.0) / limit;
        fillArea(out, box.getX(), middle, box.getWidth(), 1.0, PANEL_LINE);
        fillArea(out, box.getX() + 0.5 * box.getWidth(), box.getY(), 1.0, box.getHeight(), PANEL_LINE);
        double lastX = 0.0;
        double lastY = 0.0;
        for ( int i = 0; i < wave.getSampleCount(); i++ ) {
            final double sample = section == FmInstrumentSection.MODULATOR ? wave.getModulator(i) :
                section == FmInstrumentSection.CARRIER ? wave.getCarrier(i) : wave.getSound(i);
            final double x = box.getX() + box.getWidth() * i / (wave.getSampleCount() - 1);
            final double y = middle - sample * scale;
            if ( i > 0 ) {
                out.addOverlayLine(lastX, lastY, x, y, color, 1.5);
            }
            lastX = x;
            lastY = y;
        }
    }

    /**
    The loudness of an operator in a note of a second, in decibels, and the moment of the note that plays
    */
    private static void paintEnvelope(Gizmo2DDrawList out, FmInstrumentView view, FmInstrumentSection section,
                                      FmOperator operator, ColorRgb color, InputGizmo2DPainter.TextMeasurer measurer)
    {
        final PianoRollBox box = view.getEnvelopeBox(section);
        if ( box.getHeight() < SMALLEST_PLOT || box.getWidth() < SMALLEST_PLOT ) {
            return;
        }
        fill(out, box, BACKGROUND);
        final double seconds = FmInstrumentView.PRESSED_SECONDS + FmInstrumentView.RELEASED_SECONDS;
        final double release = box.getX() + box.getWidth() * FmInstrumentView.PRESSED_SECONDS / seconds;
        fillArea(out, release, box.getY(), 1.0, box.getHeight(), PANEL_LINE);
        final int points = Math.max(2, (int)Math.floor(box.getWidth()));
        final FmEnvelopeCurve curve = new FmEnvelopeCurve(operator, FmSynthesizer.frequencyOf(view.getPitch()),
            FmInstrumentView.PRESSED_SECONDS, FmInstrumentView.RELEASED_SECONDS, points);
        double lastY = 0.0;
        for ( int i = 0; i < points; i++ ) {
            final double y = heightOf(box, curve.getLoss(i));
            if ( i > 0 ) {
                out.addOverlayLine(box.getX() + i - 1.0, lastY, box.getX() + i, y, color, 1.5);
            }
            lastY = y;
        }
        if ( box.getHeight() >= 30.0 ) {
            addText(out, "released", release + 4.0, box.getY() + 8.0, box.getRight() - release - 6.0, FAINT_TEXT,
                SMALL_FONT_SIZE, measurer);
        }
        final FmVoiceMonitor monitor = view.getMonitor();
        if ( monitor.isActive() ) {
            final double moment = monitor.isReleased() ?
                FmInstrumentView.PRESSED_SECONDS + monitor.getReleasedSeconds() : monitor.getPressedSeconds();
            final double limit = monitor.isReleased() ? seconds : FmInstrumentView.PRESSED_SECONDS;
            final double x = box.getX() + box.getWidth() * Math.min(limit, moment) / seconds;
            final double y = heightOf(box, section == FmInstrumentSection.MODULATOR ? monitor.getModulatorLoss() :
                monitor.getCarrierLoss());
            fillArea(out, x, box.getY(), 1.0, box.getHeight(), FAINT_TEXT);
            fillArea(out, Math.min(x, box.getRight() - 3.0) - 3.0, y - 3.0, 6.0, 6.0, WHITE);
        }
    }

    private static double heightOf(PianoRollBox box, double loss)
    {
        return box.getY() + 2.0 + (box.getHeight() - 4.0) * Math.min(1.0, loss / ENVELOPE_RANGE);
    }

    //= The piano ==============================================================

    private static void paintPianoBar(Gizmo2DDrawList out, FmInstrumentView view,
                                      InputGizmo2DPainter.TextMeasurer measurer)
    {
        final double top = view.getMiddle();
        final double middle = top + 0.5 * FmInstrumentView.BAR_HEIGHT;
        fillArea(out, 0.0, top, view.getWidth(), FmInstrumentView.BAR_HEIGHT, PANEL);
        fillArea(out, 0.0, top, view.getWidth(), 1.0, PANEL_LINE);
        paintButton(out, view, FmInstrumentViewPartKind.OCTAVE_DOWN, "<", false);
        paintButton(out, view, FmInstrumentViewPartKind.OCTAVE_UP, ">", false);
        final double left = view.getButtonBox(FmInstrumentViewPartKind.OCTAVE_UP).getRight() + FmInstrumentView.GAP;
        addText(out, "Z plays " + GeneralMidi.getNoteName(view.getTypingOctave()), left, middle, 80.0, TEXT, FONT_SIZE,
            measurer);
        addText(out, view.describe(), left + 86.0, middle, view.getWidth() - left - 86.0 - FmInstrumentView.GAP,
            DIM_TEXT, FONT_SIZE, measurer);
    }

    /**
    The wave of what is heard, between two crossings of zero that keep it still
    */
    private static void paintSound(Gizmo2DDrawList out, FmInstrumentView view)
    {
        final PianoRollBox box = view.getSoundBox();
        if ( box.getHeight() < SMALLEST_PLOT || box.getWidth() < SMALLEST_PLOT ) {
            return;
        }
        final double middle = box.getY() + 0.5 * box.getHeight();
        fillArea(out, box.getX(), middle, box.getWidth(), 1.0, PANEL_LINE);
        final double[] wave = view.getWave();
        final int first = view.getFirstShownSample();
        final double scale = (0.5 * box.getHeight() - 2.0) / FULL_SAMPLE;
        double lastX = 0.0;
        double lastY = 0.0;
        for ( int i = 0; i < FmInstrumentView.SHOWN_SAMPLES; i++ ) {
            final double sample = Math.max(-FULL_SAMPLE, Math.min(FULL_SAMPLE, wave[first + i]));
            final double x = box.getX() + box.getWidth() * i / (FmInstrumentView.SHOWN_SAMPLES - 1);
            final double y = middle - sample * scale;
            if ( i > 0 ) {
                out.addOverlayLine(lastX, lastY, x, y, SOUND, 1.5);
            }
            lastX = x;
            lastY = y;
        }
    }

    private static void paintPiano(Gizmo2DDrawList out, FmInstrumentView view)
    {
        final PianoKeyboard keyboard = view.getKeyboard();
        if ( keyboard.getBox().getHeight() < SMALLEST_PLOT || keyboard.getBox().getWidth() < SMALLEST_PLOT ) {
            return;
        }
        for ( int pass = 0; pass < 2; pass++ ) {
            for ( int key = keyboard.getFirstKey(); key <= keyboard.getLastKey(); key++ ) {
                if ( GeneralMidi.isBlackKey(key) == (pass == 1) ) {
                    paintKey(out, view, key, keyboard.getKeyBox(key));
                }
            }
        }
    }

    private static void paintKey(Gizmo2DDrawList out, FmInstrumentView view, int key, PianoRollBox box)
    {
        final boolean black = GeneralMidi.isBlackKey(key);
        ColorRgb color = black ? BLACK_KEY : WHITE_KEY;
        if ( !view.hasSound(key) ) {
            color = mix(color, FAINT_TEXT, 0.7);
        }
        else if ( view.isSounding(key) ) {
            color = SOUND;
        }
        else if ( view.isPercussion() && key == view.getPercussionKey() ) {
            color = ACTIVE;
        }
        else if ( isHovered(view, FmInstrumentViewPartKind.KEY, key) ) {
            color = mix(color, ACTIVE, 0.35);
        }
        fill(out, box, color);
        if ( !black ) {
            fillArea(out, box.getRight() - 1.0, box.getY(), 1.0, box.getHeight(), FAINT_TEXT);
        }
        final String letter = view.getTypingLetter(key);
        if ( !letter.isEmpty() && box.getHeight() > 40.0 && box.getWidth() >= 8.0 ) {
            addCenteredText(out, letter, new PianoRollBox(box.getX(), box.getBottom() - 30.0, box.getWidth(), 12.0),
                view.isSounding(key) || !black ? DARK_TEXT : DIM_TEXT, SMALL_FONT_SIZE);
        }
        if ( key % 12 == 0 && box.getHeight() > 24.0 ) {
            addCenteredText(out, GeneralMidi.getNoteName(key), new PianoRollBox(box.getX(), box.getBottom() - 15.0,
                box.getWidth(), 12.0), DARK_TEXT, SMALL_FONT_SIZE);
        }
    }
}
