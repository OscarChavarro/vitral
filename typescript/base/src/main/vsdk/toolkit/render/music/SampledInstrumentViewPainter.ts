import { ColorRgb } from "../../common/color/ColorRgb.js";
import { GeneralMidi } from "../../media/music/GeneralMidi.js";
import type { Gizmo2DDrawList } from "../gizmo/Gizmo2DDrawList.js";
import type { InputGizmo2DPainter } from "../gizmo/InputGizmo2DPainter.js";
import { InstrumentViewPainter } from "./InstrumentViewPainter.js";
import { InstrumentViewPartKind } from "../../gui/music/InstrumentViewPartKind.js";
import type { PianoRollBox } from "../../gui/music/pianoroll/PianoRollBox.js";
import { SampledEnvelopeCurve } from "../../media/music/synthesis/SampledEnvelopeCurve.js";
import { SampledInstrumentPart } from "../../media/music/synthesis/SampledInstrumentPart.js";
import { SampledInstrumentSection } from "../../media/music/synthesis/SampledInstrumentSection.js";
import { SampledInstrumentView } from "../../gui/music/sampledsynthesis/SampledInstrumentView.js";
import type { SampledOscillation } from "../../media/music/synthesis/SampledOscillation.js";
import type { SampledRegion } from "../../media/music/synthesis/SampledRegion.js";
import { SampledVoiceMonitor } from "../../media/music/synthesis/SampledVoiceMonitor.js";

/**
Port of `vsdk.toolkit.render.music.SampledInstrumentViewPainter`.

Draws a `SampledInstrumentView`. What was recorded is orange, with its loop over a lighter place, how it changes along
the note is blue, and what is heard is green; the part selected has a white frame.
*/
export class SampledInstrumentViewPainter extends InstrumentViewPainter {
    /// The decibels from the top to the bottom of the plot of the envelope
    private static readonly ENVELOPE_RANGE = 60.0;
    private static readonly FULL_SCALE = 32768.0;
    /// The turns of the loop in its plot
    private static readonly LOOP_TURNS = 2.0;
    private static readonly TALL_PLOT = 30.0;
    private static readonly NOTE_WIDTH = 34.0;

    private static readonly RECORDING = new ColorRgb(0.97, 0.66, 0.36);
    private static readonly LOOP = new ColorRgb(0.26, 0.21, 0.16);
    private static readonly ALONG = new ColorRgb(0.45, 0.7, 1.0);

    private constructor() {
        super();
    }

    /**
    @param measurer measures the texts as the backend draws them
    */
    public static paint(
        out: Gizmo2DDrawList,
        view: SampledInstrumentView,
        measurer: InputGizmo2DPainter.TextMeasurer,
    ): void {
        InstrumentViewPainter.paintFrame(out, view, measurer);
        const region = view.getRegion();
        if (view.getDiagramBox().getWidth() <= 0.0 || view.getColumnBox(0).getWidth() <= 0.0) {
            return;
        }
        if (region === null) {
            InstrumentViewPainter.addCenteredText(
                out,
                view.getMissingText(),
                view.getDiagramBox(),
                InstrumentViewPainter.DIM_TEXT,
                InstrumentViewPainter.FONT_SIZE,
            );
            return;
        }
        SampledInstrumentViewPainter.paintRegions(out, view, measurer);
        for (let i = 0; i < SampledInstrumentView.COLUMNS; i++) {
            SampledInstrumentViewPainter.paintColumn(out, view, i, measurer);
        }
        SampledInstrumentViewPainter.paintRecording(out, view, region, measurer);
        SampledInstrumentViewPainter.paintEnvelope(out, view, region, measurer);
        SampledInstrumentViewPainter.paintOscillation(out, view.getTremoloBox(), region.getTremolo(), true, measurer);
        SampledInstrumentViewPainter.paintOscillation(out, view.getVibratoBox(), region.getVibrato(), false, measurer);
        SampledInstrumentViewPainter.paintHeard(out, view, region, measurer);
    }

    private static isSelected(view: SampledInstrumentView, section: SampledInstrumentSection): boolean {
        return view.getSelected().getSection() === section && view.getSelected().getRegion() === view.getRegionIndex();
    }

    private static isPointed(view: SampledInstrumentView, section: SampledInstrumentSection): boolean {
        return InstrumentViewPainter.isHovered(
            view,
            InstrumentViewPartKind.DIAGRAM,
            new SampledInstrumentPart(section, view.getRegionIndex()).getNumber(),
        );
    }

    private static colorOf(column: number): ColorRgb {
        return column === SampledInstrumentView.RECORDING
            ? SampledInstrumentViewPainter.RECORDING
            : column === SampledInstrumentView.ENVELOPE
              ? SampledInstrumentViewPainter.ALONG
              : InstrumentViewPainter.SOUND;
    }

    private static isDrawn(box: PianoRollBox): boolean {
        return (
            box.getHeight() >= InstrumentViewPainter.SMALLEST_PLOT &&
            box.getWidth() >= InstrumentViewPainter.SMALLEST_PLOT
        );
    }

    /**
    The regions over their keys, with the one shown in orange, and the key shown as a line
    */
    private static paintRegions(
        out: Gizmo2DDrawList,
        view: SampledInstrumentView,
        measurer: InputGizmo2DPainter.TextMeasurer,
    ): void {
        InstrumentViewPainter.fill(out, view.getRegionsBox(), InstrumentViewPainter.PANEL);
        for (let i = 0; i < view.getInstrument()!.getRegionCount(); i++) {
            const box = view.getRegionBox(i);
            const shown = i === view.getRegionIndex();
            const pointed = InstrumentViewPainter.isHovered(
                view,
                InstrumentViewPartKind.DIAGRAM,
                new SampledInstrumentPart(SampledInstrumentSection.REGION, i).getNumber(),
            );
            InstrumentViewPainter.fill(
                out,
                box,
                shown
                    ? InstrumentViewPainter.mix(
                          InstrumentViewPainter.PANEL,
                          SampledInstrumentViewPainter.RECORDING,
                          0.65,
                      )
                    : pointed
                      ? InstrumentViewPainter.HOVERED_BUTTON
                      : InstrumentViewPainter.BUTTON,
            );
            InstrumentViewPainter.frame(
                out,
                box,
                1.0,
                shown && SampledInstrumentViewPainter.isSelected(view, SampledInstrumentSection.REGION)
                    ? InstrumentViewPainter.WHITE
                    : InstrumentViewPainter.BACKGROUND,
            );
            const note = GeneralMidi.getNoteName(
                Math.trunc(Math.max(0.0, Math.round(view.getInstrument()!.getRegion(i).getRootPitch()))),
            );
            if (box.getWidth() >= SampledInstrumentViewPainter.NOTE_WIDTH) {
                InstrumentViewPainter.addText(
                    out,
                    note,
                    box.getX() + 5.0,
                    box.getY() + 0.5 * box.getHeight(),
                    box.getWidth() - 8.0,
                    shown ? InstrumentViewPainter.WHITE : InstrumentViewPainter.DIM_TEXT,
                    InstrumentViewPainter.SMALL_FONT_SIZE,
                    measurer,
                );
            }
        }
        InstrumentViewPainter.fillArea(
            out,
            view.getPitchX(view.getShownKey()),
            view.getRegionsBox().getY(),
            2.0,
            view.getRegionsBox().getHeight(),
            view.isMonitorActive() ? InstrumentViewPainter.SOUND : InstrumentViewPainter.DIM_TEXT,
        );
    }

    /**
    The box of a column, its title and its lines
    */
    private static paintColumn(
        out: Gizmo2DDrawList,
        view: SampledInstrumentView,
        column: number,
        measurer: InputGizmo2DPainter.TextMeasurer,
    ): void {
        const box = view.getColumnBox(column);
        InstrumentViewPainter.fill(out, box, InstrumentViewPainter.PANEL);
        InstrumentViewPainter.addText(
            out,
            SampledInstrumentView.getColumnTitle(column),
            box.getX() + SampledInstrumentView.GAP,
            box.getY() + 0.5 * SampledInstrumentView.TITLE_HEIGHT,
            box.getWidth() - 2.0 * SampledInstrumentView.GAP,
            SampledInstrumentViewPainter.colorOf(column),
            InstrumentViewPainter.FONT_SIZE,
            measurer,
        );
        InstrumentViewPainter.frame(
            out,
            box,
            1.0,
            InstrumentViewPainter.mix(InstrumentViewPainter.PANEL, SampledInstrumentViewPainter.colorOf(column), 0.5),
        );
        for (let i = 0; i < SampledInstrumentView.LINES; i++) {
            const section = SampledInstrumentView.getLineSection(column, i);
            const ofRegion = section === SampledInstrumentSection.REGION;
            InstrumentViewPainter.paintField(
                out,
                view.getLineBox(column, i),
                SampledInstrumentView.getLineTitle(column, i),
                view.getLineText(column, i),
                !ofRegion && SampledInstrumentViewPainter.isSelected(view, section),
                !ofRegion && SampledInstrumentViewPainter.isPointed(view, section),
                measurer,
            );
        }
    }

    private static paintPlotName(
        out: Gizmo2DDrawList,
        box: PianoRollBox,
        left: number,
        name: string,
        measurer: InputGizmo2DPainter.TextMeasurer,
    ): void {
        if (box.getHeight() >= SampledInstrumentViewPainter.TALL_PLOT) {
            InstrumentViewPainter.addText(
                out,
                name,
                left + 4.0,
                box.getY() + 8.0,
                box.getRight() - left - 6.0,
                InstrumentViewPainter.DIM_TEXT,
                InstrumentViewPainter.SMALL_FONT_SIZE,
                measurer,
            );
        }
    }

    //= The recording ==========================================================

    private static paintRecording(
        out: Gizmo2DDrawList,
        view: SampledInstrumentView,
        region: SampledRegion,
        measurer: InputGizmo2DPainter.TextMeasurer,
    ): void {
        const whole = view.getSamplesBox();
        if (!SampledInstrumentViewPainter.isDrawn(whole)) {
            return;
        }
        const frames = region.getSamples().length;
        const loopLeft = whole.getX() + (whole.getWidth() * region.getLoopStart()) / frames;
        InstrumentViewPainter.fill(out, whole, InstrumentViewPainter.BACKGROUND);
        if (region.hasLoop()) {
            InstrumentViewPainter.fillArea(
                out,
                loopLeft,
                whole.getY(),
                whole.getX() + (whole.getWidth() * region.getLoopEnd()) / frames - loopLeft,
                whole.getHeight(),
                SampledInstrumentViewPainter.LOOP,
            );
        }
        SampledInstrumentViewPainter.paintSamples(
            out,
            whole,
            region,
            0.0,
            frames,
            1.0,
            SampledInstrumentViewPainter.RECORDING,
        );
        const monitor = view.getMonitor();
        if (monitor.isActive()) {
            const x =
                whole.getX() + (whole.getWidth() * region.getPlayedFrame(Math.trunc(monitor.getPosition()))) / frames;
            InstrumentViewPainter.fillArea(
                out,
                Math.min(x, whole.getRight() - 1.0),
                whole.getY(),
                1.0,
                whole.getHeight(),
                InstrumentViewPainter.WHITE,
            );
        }
        const part = view.getLoopBox();
        InstrumentViewPainter.fill(
            out,
            part,
            region.hasLoop() ? SampledInstrumentViewPainter.LOOP : InstrumentViewPainter.BACKGROUND,
        );
        SampledInstrumentViewPainter.paintSamples(
            out,
            part,
            region,
            region.hasLoop() ? region.getLoopStart() : 0.0,
            region.hasLoop()
                ? SampledInstrumentViewPainter.LOOP_TURNS * region.getLoopLength()
                : SampledInstrumentView.START_SECONDS * region.getSampleRate(),
            1.0,
            SampledInstrumentViewPainter.RECORDING,
        );
        SampledInstrumentViewPainter.paintPlotName(
            out,
            part,
            part.getX(),
            region.hasLoop() ? "the loop, twice" : "the start",
            measurer,
        );
    }

    /**
    Some frames of a region as they are played: a line when they have room, and else what each pixel goes through
    @param loudness the part of it that is heard
    */
    private static paintSamples(
        out: Gizmo2DDrawList,
        box: PianoRollBox,
        region: SampledRegion,
        firstFrame: number,
        frames: number,
        loudness: number,
        color: ColorRgb,
    ): void {
        const middle = box.getY() + 0.5 * box.getHeight();
        const scale = ((0.5 * box.getHeight() - 1.0) * loudness) / SampledInstrumentViewPainter.FULL_SCALE;
        InstrumentViewPainter.fillArea(out, box.getX(), middle, box.getWidth(), 1.0, InstrumentViewPainter.PANEL_LINE);
        const columns = Math.floor(box.getWidth());
        let lastX = 0.0;
        let lastY = 0.0;
        for (let i = 0; i < columns; i++) {
            const from = Math.trunc(firstFrame + (frames * i) / columns);
            const to = Math.max(from + 1, Math.trunc(firstFrame + (frames * (i + 1)) / columns));
            let lowest = region.getPlayedSample(from);
            let highest = lowest;
            for (let frame = from + 1; frame < to; frame++) {
                const sample = region.getPlayedSample(frame);
                lowest = Math.min(lowest, sample);
                highest = Math.max(highest, sample);
            }
            const x = box.getX() + i;
            if (frames > 2.0 * columns) {
                InstrumentViewPainter.fillArea(
                    out,
                    x,
                    middle - highest * scale,
                    1.0,
                    Math.max(1.0, (highest - lowest) * scale),
                    color,
                );
                continue;
            }
            const y = middle - highest * scale;
            if (i > 0) {
                out.addOverlayLine(lastX, lastY, x, y, color, 1.5);
            }
            lastX = x;
            lastY = y;
        }
    }

    //= Along the note =========================================================

    private static heightOf(box: PianoRollBox, loss: number): number {
        return (
            box.getY() +
            2.0 +
            (box.getHeight() - 4.0) * Math.min(1.0, loss / SampledInstrumentViewPainter.ENVELOPE_RANGE)
        );
    }

    private static paintEnvelope(
        out: Gizmo2DDrawList,
        view: SampledInstrumentView,
        region: SampledRegion,
        measurer: InputGizmo2DPainter.TextMeasurer,
    ): void {
        const box = view.getEnvelopeBox();
        if (!SampledInstrumentViewPainter.isDrawn(box)) {
            return;
        }
        InstrumentViewPainter.fill(out, box, InstrumentViewPainter.BACKGROUND);
        const pressed = SampledInstrumentView.PRESSED_SECONDS;
        const seconds = pressed + SampledInstrumentView.RELEASED_SECONDS;
        const release = box.getX() + (box.getWidth() * pressed) / seconds;
        InstrumentViewPainter.fillArea(
            out,
            release,
            box.getY(),
            1.0,
            box.getHeight(),
            InstrumentViewPainter.PANEL_LINE,
        );
        const points = Math.max(2, Math.floor(box.getWidth()));
        const curve = new SampledEnvelopeCurve(
            region.getEnvelope(),
            pressed,
            SampledInstrumentView.RELEASED_SECONDS,
            SampledVoiceMonitor.endsWithKey(region, view.isPercussion()),
            points,
        );
        for (let i = 1; i < points; i++) {
            out.addOverlayLine(
                box.getX() + i - 1.0,
                SampledInstrumentViewPainter.heightOf(box, curve.getLoss(i - 1)),
                box.getX() + i,
                SampledInstrumentViewPainter.heightOf(box, curve.getLoss(i)),
                SampledInstrumentViewPainter.ALONG,
                1.5,
            );
        }
        SampledInstrumentViewPainter.paintPlotName(out, box, release, "released", measurer);
        const monitor = view.getMonitor();
        if (monitor.isActive()) {
            const moment = monitor.isReleased()
                ? Math.min(seconds, pressed + monitor.getReleasedSeconds())
                : Math.min(pressed, monitor.getPressedSeconds());
            const x = box.getX() + (box.getWidth() * moment) / seconds;
            InstrumentViewPainter.fillArea(out, x, box.getY(), 1.0, box.getHeight(), InstrumentViewPainter.FAINT_TEXT);
            InstrumentViewPainter.fillArea(
                out,
                Math.min(x, box.getRight() - 3.0) - 3.0,
                SampledInstrumentViewPainter.heightOf(box, monitor.getLoss()) - 3.0,
                6.0,
                6.0,
                InstrumentViewPainter.WHITE,
            );
        }
    }

    private static paintOscillation(
        out: Gizmo2DDrawList,
        box: PianoRollBox,
        oscillation: SampledOscillation,
        tremolo: boolean,
        measurer: InputGizmo2DPainter.TextMeasurer,
    ): void {
        if (!SampledInstrumentViewPainter.isDrawn(box)) {
            return;
        }
        InstrumentViewPainter.fill(out, box, InstrumentViewPainter.BACKGROUND);
        const middle = box.getY() + 0.5 * box.getHeight();
        InstrumentViewPainter.fillArea(out, box.getX(), middle, box.getWidth(), 1.0, InstrumentViewPainter.PANEL_LINE);
        const points = Math.max(2, Math.floor(box.getWidth()));
        let lastY = middle;
        for (let i = 0; !oscillation.isStill() && i < points; i++) {
            const value = oscillation.valueAt((SampledInstrumentView.OSCILLATION_SECONDS * i) / (points - 1));
            const y = middle - value * (0.35 * box.getHeight());
            if (i > 0) {
                out.addOverlayLine(
                    box.getX() + i - 1.0,
                    lastY,
                    box.getX() + i,
                    y,
                    SampledInstrumentViewPainter.ALONG,
                    1.5,
                );
            }
            lastY = y;
        }
        SampledInstrumentViewPainter.paintPlotName(
            out,
            box,
            box.getX(),
            (oscillation.isStill() ? "no " : "") + (tremolo ? "tremolo" : "vibrato"),
            measurer,
        );
    }

    //= The sound ==============================================================

    /**
    Some milliseconds of the note of the key shown, at its pitch: from the moment that is heard, at its loudness, or
    from the loop when no note plays
    */
    private static paintHeard(
        out: Gizmo2DDrawList,
        view: SampledInstrumentView,
        region: SampledRegion,
        measurer: InputGizmo2DPainter.TextMeasurer,
    ): void {
        const box = view.getHeardBox();
        if (!SampledInstrumentViewPainter.isDrawn(box)) {
            return;
        }
        InstrumentViewPainter.fill(out, box, InstrumentViewPainter.BACKGROUND);
        const monitor = view.getMonitor();
        const loudness = monitor.isActive() ? Math.pow(10.0, -monitor.getLoss() / 20.0) : 1.0;
        SampledInstrumentViewPainter.paintSamples(
            out,
            box,
            region,
            monitor.isActive() ? monitor.getPosition() : region.getLoopStart(),
            SampledInstrumentView.HEARD_SECONDS * SampledVoiceMonitor.speedOf(region, view.getShownKey()),
            loudness,
            view.isMonitorActive()
                ? InstrumentViewPainter.SOUND
                : InstrumentViewPainter.mix(InstrumentViewPainter.PANEL, InstrumentViewPainter.SOUND, 0.6),
        );
        SampledInstrumentViewPainter.paintPlotName(
            out,
            box,
            box.getX(),
            Math.round(1000.0 * SampledInstrumentView.HEARD_SECONDS) + " ms",
            measurer,
        );
    }
}
