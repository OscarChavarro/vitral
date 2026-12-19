package vsdk.toolkit.render.music;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.gui.music.InstrumentViewPart;
import vsdk.toolkit.gui.music.InstrumentViewPartKind;
import vsdk.toolkit.gui.music.fmsynthesis.FmInstrumentView;
import vsdk.toolkit.gui.music.pianoroll.PianoRollBox;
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
Draws an `FmInstrumentView`. What is of the modulator is orange, what is of the carrier is blue, and what is heard is
green; the part selected has a white frame, and a voice that the instrument does not play is pale.
*/
public final class FmInstrumentViewPainter extends InstrumentViewPainter
{
    /// The periods of the note in the plots of the waves, and the samples of each one
    private static final int TURNS = 2;
    private static final int SAMPLES_PER_TURN = 256;
    /// The decibels from the top to the bottom of the plot of an envelope
    private static final double ENVELOPE_RANGE = 60.0;
    private static final double ARROW_HEAD = 5.0;

    private static final ColorRgb MODULATOR = new ColorRgb(0.97, 0.66, 0.36);
    private static final ColorRgb CARRIER = new ColorRgb(0.45, 0.70, 1.0);

    private FmInstrumentViewPainter()
    {
    }

    /**
    @param measurer measures the texts as the backend draws them
    */
    public static void paint(Gizmo2DDrawList out, FmInstrumentView view, InputGizmo2DPainter.TextMeasurer measurer)
    {
        paintFrame(out, view, measurer);
        paintDiagram(out, view, measurer);
    }

    private static void paintArrow(Gizmo2DDrawList out, double x0, double x1, double y, ColorRgb color)
    {
        out.addOverlayLine(x0, y, x1 - ARROW_HEAD, y, color, 2.0);
        out.addOverlayPolygon(new double[] { x1 - 2.0 * ARROW_HEAD, x1, x1 - 2.0 * ARROW_HEAD },
            new double[] { y - ARROW_HEAD, y, y + ARROW_HEAD }, color);
    }

    //= The diagram ============================================================

    private static void paintDiagram(Gizmo2DDrawList out, FmInstrumentView view,
                                     InputGizmo2DPainter.TextMeasurer measurer)
    {
        if ( view.getDiagramBox().getWidth() <= 0.0 ||
            view.getColumnBox(FmInstrumentSection.VOICE).getWidth() <= 0.0 ) {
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
        return view.getSelected().isSection(section, view.getTab());
    }

    private static boolean isPointed(FmInstrumentView view, FmInstrumentSection section)
    {
        final InstrumentViewPart hovered = view.getHovered();
        return hovered.getKind() == InstrumentViewPartKind.DIAGRAM &&
            FmInstrumentPart.ofNumber(hovered.getIndex()).isSection(section, view.getTab());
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
            final boolean pointed = isPointed(view, section) &&
                FmInstrumentPart.ofNumber(view.getHovered().getIndex()).getField() == i;
            paintField(out, view.getFieldBox(section, i), FmInstrumentView.getFieldTitle(i),
                view.getFieldText(section, i), selected, pointed, measurer);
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
}
