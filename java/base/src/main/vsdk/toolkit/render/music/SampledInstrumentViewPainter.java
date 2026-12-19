package vsdk.toolkit.render.music;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.gui.music.InstrumentViewPartKind;
import vsdk.toolkit.gui.music.sampledsynthesis.SampledInstrumentView;
import vsdk.toolkit.gui.music.pianoroll.PianoRollBox;
import vsdk.toolkit.media.music.GeneralMidi;
import vsdk.toolkit.media.music.synthesis.SampledEnvelopeCurve;
import vsdk.toolkit.media.music.synthesis.SampledInstrumentPart;
import vsdk.toolkit.media.music.synthesis.SampledInstrumentSection;
import vsdk.toolkit.media.music.synthesis.SampledOscillation;
import vsdk.toolkit.media.music.synthesis.SampledRegion;
import vsdk.toolkit.media.music.synthesis.SampledVoiceMonitor;
import vsdk.toolkit.render.gizmo.Gizmo2DDrawList;
import vsdk.toolkit.render.gizmo.InputGizmo2DPainter;

/**
Draws a `SampledInstrumentView`. What was recorded is orange, with its loop over a lighter place, how it changes along
the note is blue, and what is heard is green; the part selected has a white frame.
*/
public final class SampledInstrumentViewPainter extends InstrumentViewPainter
{
    /// The decibels from the top to the bottom of the plot of the envelope
    private static final double ENVELOPE_RANGE = 60.0;
    private static final double FULL_SCALE = 32768.0;
    /// The turns of the loop in its plot
    private static final double LOOP_TURNS = 2.0;
    private static final double TALL_PLOT = 30.0;
    private static final double NOTE_WIDTH = 34.0;

    private static final ColorRgb RECORDING = new ColorRgb(0.97, 0.66, 0.36);
    private static final ColorRgb LOOP = new ColorRgb(0.26, 0.21, 0.16);
    private static final ColorRgb ALONG = new ColorRgb(0.45, 0.70, 1.0);

    private SampledInstrumentViewPainter()
    {
    }

    /**
    @param measurer measures the texts as the backend draws them
    */
    public static void paint(Gizmo2DDrawList out, SampledInstrumentView view,
                             InputGizmo2DPainter.TextMeasurer measurer)
    {
        paintFrame(out, view, measurer);
        final SampledRegion region = view.getRegion();
        if ( view.getDiagramBox().getWidth() <= 0.0 || view.getColumnBox(0).getWidth() <= 0.0 ) {
            return;
        }
        if ( region == null ) {
            addCenteredText(out, view.getMissingText(), view.getDiagramBox(), DIM_TEXT, FONT_SIZE);
            return;
        }
        paintRegions(out, view, measurer);
        for ( int i = 0; i < SampledInstrumentView.COLUMNS; i++ ) {
            paintColumn(out, view, i, measurer);
        }
        paintRecording(out, view, region, measurer);
        paintEnvelope(out, view, region, measurer);
        paintOscillation(out, view.getTremoloBox(), region.getTremolo(), true, measurer);
        paintOscillation(out, view.getVibratoBox(), region.getVibrato(), false, measurer);
        paintHeard(out, view, region, measurer);
    }

    private static boolean isSelected(SampledInstrumentView view, SampledInstrumentSection section)
    {
        return view.getSelected().getSection() == section && view.getSelected().getRegion() == view.getRegionIndex();
    }

    private static boolean isPointed(SampledInstrumentView view, SampledInstrumentSection section)
    {
        return isHovered(view, InstrumentViewPartKind.DIAGRAM,
            new SampledInstrumentPart(section, view.getRegionIndex()).getNumber());
    }

    private static ColorRgb colorOf(int column)
    {
        return column == SampledInstrumentView.RECORDING ? RECORDING :
            column == SampledInstrumentView.ENVELOPE ? ALONG : SOUND;
    }

    private static boolean isDrawn(PianoRollBox box)
    {
        return box.getHeight() >= SMALLEST_PLOT && box.getWidth() >= SMALLEST_PLOT;
    }

    /**
    The regions over their keys, with the one shown in orange, and the key shown as a line
    */
    private static void paintRegions(Gizmo2DDrawList out, SampledInstrumentView view,
                                     InputGizmo2DPainter.TextMeasurer measurer)
    {
        fill(out, view.getRegionsBox(), PANEL);
        for ( int i = 0; i < view.getInstrument().getRegionCount(); i++ ) {
            final PianoRollBox box = view.getRegionBox(i);
            final boolean shown = i == view.getRegionIndex();
            final boolean pointed = isHovered(view, InstrumentViewPartKind.DIAGRAM,
                new SampledInstrumentPart(SampledInstrumentSection.REGION, i).getNumber());
            fill(out, box, shown ? mix(PANEL, RECORDING, 0.65) : pointed ? HOVERED_BUTTON : BUTTON);
            frame(out, box, 1.0, shown && isSelected(view, SampledInstrumentSection.REGION) ? WHITE : BACKGROUND);
            final String note = GeneralMidi.getNoteName((int)Math.max(0.0, Math.round(
                view.getInstrument().getRegion(i).getRootPitch())));
            if ( box.getWidth() >= NOTE_WIDTH ) {
                addText(out, note, box.getX() + 5.0, box.getY() + 0.5 * box.getHeight(), box.getWidth() - 8.0,
                    shown ? WHITE : DIM_TEXT, SMALL_FONT_SIZE, measurer);
            }
        }
        fillArea(out, view.getPitchX(view.getShownKey()), view.getRegionsBox().getY(), 2.0,
            view.getRegionsBox().getHeight(), view.isMonitorActive() ? SOUND : DIM_TEXT);
    }

    /**
    The box of a column, its title and its lines
    */
    private static void paintColumn(Gizmo2DDrawList out, SampledInstrumentView view, int column,
                                    InputGizmo2DPainter.TextMeasurer measurer)
    {
        final PianoRollBox box = view.getColumnBox(column);
        fill(out, box, PANEL);
        addText(out, SampledInstrumentView.getColumnTitle(column), box.getX() + SampledInstrumentView.GAP,
            box.getY() + 0.5 * SampledInstrumentView.TITLE_HEIGHT, box.getWidth() - 2.0 * SampledInstrumentView.GAP,
            colorOf(column), FONT_SIZE, measurer);
        frame(out, box, 1.0, mix(PANEL, colorOf(column), 0.5));
        for ( int i = 0; i < SampledInstrumentView.LINES; i++ ) {
            final SampledInstrumentSection section = SampledInstrumentView.getLineSection(column, i);
            final boolean ofRegion = section == SampledInstrumentSection.REGION;
            paintField(out, view.getLineBox(column, i), SampledInstrumentView.getLineTitle(column, i),
                view.getLineText(column, i), !ofRegion && isSelected(view, section),
                !ofRegion && isPointed(view, section), measurer);
        }
    }

    private static void paintPlotName(Gizmo2DDrawList out, PianoRollBox box, double left, String name,
                                      InputGizmo2DPainter.TextMeasurer measurer)
    {
        if ( box.getHeight() >= TALL_PLOT ) {
            addText(out, name, left + 4.0, box.getY() + 8.0, box.getRight() - left - 6.0, DIM_TEXT, SMALL_FONT_SIZE,
                measurer);
        }
    }

    //= The recording ==========================================================

    private static void paintRecording(Gizmo2DDrawList out, SampledInstrumentView view, SampledRegion region,
                                       InputGizmo2DPainter.TextMeasurer measurer)
    {
        final PianoRollBox whole = view.getSamplesBox();
        if ( !isDrawn(whole) ) {
            return;
        }
        final double frames = region.getSamples().length;
        final double loopLeft = whole.getX() + whole.getWidth() * region.getLoopStart() / frames;
        fill(out, whole, BACKGROUND);
        if ( region.hasLoop() ) {
            fillArea(out, loopLeft, whole.getY(), whole.getX() + whole.getWidth() * region.getLoopEnd() / frames -
                loopLeft, whole.getHeight(), LOOP);
        }
        paintSamples(out, whole, region, 0.0, frames, 1.0, RECORDING);
        final SampledVoiceMonitor monitor = view.getMonitor();
        if ( monitor.isActive() ) {
            final double x = whole.getX() + whole.getWidth() * region.getPlayedFrame((int)monitor.getPosition()) /
                frames;
            fillArea(out, Math.min(x, whole.getRight() - 1.0), whole.getY(), 1.0, whole.getHeight(), WHITE);
        }
        final PianoRollBox part = view.getLoopBox();
        fill(out, part, region.hasLoop() ? LOOP : BACKGROUND);
        paintSamples(out, part, region, region.hasLoop() ? region.getLoopStart() : 0.0, region.hasLoop() ?
            LOOP_TURNS * region.getLoopLength() : SampledInstrumentView.START_SECONDS * region.getSampleRate(), 1.0,
            RECORDING);
        paintPlotName(out, part, part.getX(), region.hasLoop() ? "the loop, twice" : "the start", measurer);
    }

    /**
    Some frames of a region as they are played: a line when they have room, and else what each pixel goes through
    @param loudness the part of it that is heard
    */
    private static void paintSamples(Gizmo2DDrawList out, PianoRollBox box, SampledRegion region, double firstFrame,
                                     double frames, double loudness, ColorRgb color)
    {
        final double middle = box.getY() + 0.5 * box.getHeight();
        final double scale = (0.5 * box.getHeight() - 1.0) * loudness / FULL_SCALE;
        fillArea(out, box.getX(), middle, box.getWidth(), 1.0, PANEL_LINE);
        final int columns = (int)Math.floor(box.getWidth());
        double lastX = 0.0;
        double lastY = 0.0;
        for ( int i = 0; i < columns; i++ ) {
            final int from = (int)(firstFrame + frames * i / columns);
            final int to = Math.max(from + 1, (int)(firstFrame + frames * (i + 1) / columns));
            int lowest = region.getPlayedSample(from);
            int highest = lowest;
            for ( int frame = from + 1; frame < to; frame++ ) {
                final int sample = region.getPlayedSample(frame);
                lowest = Math.min(lowest, sample);
                highest = Math.max(highest, sample);
            }
            final double x = box.getX() + i;
            if ( frames > 2.0 * columns ) {
                fillArea(out, x, middle - highest * scale, 1.0, Math.max(1.0, (highest - lowest) * scale), color);
                continue;
            }
            final double y = middle - highest * scale;
            if ( i > 0 ) {
                out.addOverlayLine(lastX, lastY, x, y, color, 1.5);
            }
            lastX = x;
            lastY = y;
        }
    }

    //= Along the note =========================================================

    private static double heightOf(PianoRollBox box, double loss)
    {
        return box.getY() + 2.0 + (box.getHeight() - 4.0) * Math.min(1.0, loss / ENVELOPE_RANGE);
    }

    private static void paintEnvelope(Gizmo2DDrawList out, SampledInstrumentView view, SampledRegion region,
                                      InputGizmo2DPainter.TextMeasurer measurer)
    {
        final PianoRollBox box = view.getEnvelopeBox();
        if ( !isDrawn(box) ) {
            return;
        }
        fill(out, box, BACKGROUND);
        final double pressed = SampledInstrumentView.PRESSED_SECONDS;
        final double seconds = pressed + SampledInstrumentView.RELEASED_SECONDS;
        final double release = box.getX() + box.getWidth() * pressed / seconds;
        fillArea(out, release, box.getY(), 1.0, box.getHeight(), PANEL_LINE);
        final int points = Math.max(2, (int)Math.floor(box.getWidth()));
        final SampledEnvelopeCurve curve = new SampledEnvelopeCurve(region.getEnvelope(), pressed,
            SampledInstrumentView.RELEASED_SECONDS, SampledVoiceMonitor.endsWithKey(region, view.isPercussion()),
            points);
        for ( int i = 1; i < points; i++ ) {
            out.addOverlayLine(box.getX() + i - 1.0, heightOf(box, curve.getLoss(i - 1)), box.getX() + i,
                heightOf(box, curve.getLoss(i)), ALONG, 1.5);
        }
        paintPlotName(out, box, release, "released", measurer);
        final SampledVoiceMonitor monitor = view.getMonitor();
        if ( monitor.isActive() ) {
            final double moment = monitor.isReleased() ?
                Math.min(seconds, pressed + monitor.getReleasedSeconds()) :
                Math.min(pressed, monitor.getPressedSeconds());
            final double x = box.getX() + box.getWidth() * moment / seconds;
            fillArea(out, x, box.getY(), 1.0, box.getHeight(), FAINT_TEXT);
            fillArea(out, Math.min(x, box.getRight() - 3.0) - 3.0, heightOf(box, monitor.getLoss()) - 3.0, 6.0, 6.0,
                WHITE);
        }
    }

    private static void paintOscillation(Gizmo2DDrawList out, PianoRollBox box, SampledOscillation oscillation,
                                         boolean tremolo, InputGizmo2DPainter.TextMeasurer measurer)
    {
        if ( !isDrawn(box) ) {
            return;
        }
        fill(out, box, BACKGROUND);
        final double middle = box.getY() + 0.5 * box.getHeight();
        fillArea(out, box.getX(), middle, box.getWidth(), 1.0, PANEL_LINE);
        final int points = Math.max(2, (int)Math.floor(box.getWidth()));
        double lastY = middle;
        for ( int i = 0; !oscillation.isStill() && i < points; i++ ) {
            final double value = oscillation.valueAt(SampledInstrumentView.OSCILLATION_SECONDS * i / (points - 1));
            final double y = middle - value * (0.35 * box.getHeight());
            if ( i > 0 ) {
                out.addOverlayLine(box.getX() + i - 1.0, lastY, box.getX() + i, y, ALONG, 1.5);
            }
            lastY = y;
        }
        paintPlotName(out, box, box.getX(), (oscillation.isStill() ? "no " : "") + (tremolo ? "tremolo" : "vibrato"),
            measurer);
    }

    //= The sound ==============================================================

    /**
    Some milliseconds of the note of the key shown, at its pitch: from the moment that is heard, at its loudness, or
    from the loop when no note plays
    */
    private static void paintHeard(Gizmo2DDrawList out, SampledInstrumentView view, SampledRegion region,
                                   InputGizmo2DPainter.TextMeasurer measurer)
    {
        final PianoRollBox box = view.getHeardBox();
        if ( !isDrawn(box) ) {
            return;
        }
        fill(out, box, BACKGROUND);
        final SampledVoiceMonitor monitor = view.getMonitor();
        final double loudness = monitor.isActive() ? Math.pow(10.0, -monitor.getLoss() / 20.0) : 1.0;
        paintSamples(out, box, region, monitor.isActive() ? monitor.getPosition() : region.getLoopStart(),
            SampledInstrumentView.HEARD_SECONDS * SampledVoiceMonitor.speedOf(region, view.getShownKey()), loudness,
            view.isMonitorActive() ? SOUND : mix(PANEL, SOUND, 0.6));
        paintPlotName(out, box, box.getX(), Math.round(1000.0 * SampledInstrumentView.HEARD_SECONDS) + " ms", measurer);
    }
}
