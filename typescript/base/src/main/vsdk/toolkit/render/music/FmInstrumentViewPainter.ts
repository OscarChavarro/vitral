import { ColorRgb } from "../../common/color/ColorRgb.js";
import { FmEnvelopeCurve } from "../../media/music/synthesis/FmEnvelopeCurve.js";
import { FmInstrumentPart } from "../../media/music/synthesis/FmInstrumentPart.js";
import { FmInstrumentSection } from "../../media/music/synthesis/FmInstrumentSection.js";
import { FmInstrumentView } from "../../gui/music/fmsynthesis/FmInstrumentView.js";
import type { FmOperator } from "../../media/music/synthesis/FmOperator.js";
import { FmSynthesizer } from "../../media/music/synthesis/FmSynthesizer.js";
import { FmVoice } from "../../media/music/synthesis/FmVoice.js";
import { FmVoiceWave } from "../../media/music/synthesis/FmVoiceWave.js";
import type { Gizmo2DDrawList } from "../gizmo/Gizmo2DDrawList.js";
import type { InputGizmo2DPainter } from "../gizmo/InputGizmo2DPainter.js";
import { InstrumentViewPainter } from "./InstrumentViewPainter.js";
import { InstrumentViewPartKind } from "../../gui/music/InstrumentViewPartKind.js";
import { PianoRollBox } from "../../gui/music/pianoroll/PianoRollBox.js";

/**
Port of `vsdk.toolkit.render.music.FmInstrumentViewPainter`.

Draws an `FmInstrumentView`. What is of the modulator is orange, what is of the carrier is blue, and what is heard is
green; the part selected has a white frame, and a voice that the instrument does not play is pale.
*/
export class FmInstrumentViewPainter extends InstrumentViewPainter {
    /// The periods of the note in the plots of the waves, and the samples of each one
    private static readonly TURNS = 2;
    private static readonly SAMPLES_PER_TURN = 256;
    /// The decibels from the top to the bottom of the plot of an envelope
    private static readonly ENVELOPE_RANGE = 60.0;
    private static readonly ARROW_HEAD = 5.0;

    private static readonly MODULATOR = new ColorRgb(0.97, 0.66, 0.36);
    private static readonly CARRIER = new ColorRgb(0.45, 0.7, 1.0);

    private constructor() {
        super();
    }

    /**
    @param measurer measures the texts as the backend draws them
    */
    public static paint(
        out: Gizmo2DDrawList,
        view: FmInstrumentView,
        measurer: InputGizmo2DPainter.TextMeasurer,
    ): void {
        InstrumentViewPainter.paintFrame(out, view, measurer);
        FmInstrumentViewPainter.paintDiagram(out, view, measurer);
    }

    private static paintArrow(out: Gizmo2DDrawList, x0: number, x1: number, y: number, color: ColorRgb): void {
        out.addOverlayLine(x0, y, x1 - FmInstrumentViewPainter.ARROW_HEAD, y, color, 2.0);
        out.addOverlayPolygon(
            [x1 - 2.0 * FmInstrumentViewPainter.ARROW_HEAD, x1, x1 - 2.0 * FmInstrumentViewPainter.ARROW_HEAD],
            [y - FmInstrumentViewPainter.ARROW_HEAD, y, y + FmInstrumentViewPainter.ARROW_HEAD],
            color,
        );
    }

    //= The diagram ============================================================

    private static paintDiagram(
        out: Gizmo2DDrawList,
        view: FmInstrumentView,
        measurer: InputGizmo2DPainter.TextMeasurer,
    ): void {
        if (view.getDiagramBox().getWidth() <= 0.0 || view.getColumnBox(FmInstrumentSection.VOICE).getWidth() <= 0.0) {
            return;
        }
        const voice = view.getVoice();
        const monitor = view.getMonitor();
        const wave = monitor.isActive()
            ? new FmVoiceWave(
                  voice,
                  monitor.getModulatorLoss(),
                  monitor.getCarrierLoss(),
                  FmInstrumentViewPainter.TURNS,
                  FmInstrumentViewPainter.SAMPLES_PER_TURN,
              )
            : FmVoiceWave.atTheTop(voice, FmInstrumentViewPainter.TURNS, FmInstrumentViewPainter.SAMPLES_PER_TURN);
        FmInstrumentViewPainter.paintConnections(out, view, measurer);
        FmInstrumentViewPainter.paintOperator(
            out,
            view,
            FmInstrumentSection.MODULATOR,
            voice.getModulator(),
            wave,
            measurer,
        );
        FmInstrumentViewPainter.paintOperator(
            out,
            view,
            FmInstrumentSection.CARRIER,
            voice.getCarrier(),
            wave,
            measurer,
        );
        FmInstrumentViewPainter.paintVoice(out, view, wave, measurer);
    }

    /**
    The color of a section, paler when its voice is not played
    */
    private static colorOf(view: FmInstrumentView, section: FmInstrumentSection): ColorRgb {
        const color =
            section === FmInstrumentSection.CARRIER
                ? FmInstrumentViewPainter.CARRIER
                : section === FmInstrumentSection.VOICE || section === FmInstrumentSection.KEY_OFFSET
                  ? InstrumentViewPainter.SOUND
                  : FmInstrumentViewPainter.MODULATOR;
        return view.isVoicePlayed() ? color : InstrumentViewPainter.mix(color, InstrumentViewPainter.PANEL, 0.55);
    }

    /**
    What the modulator does: it moves its own phase, over it, and either the one of the carrier, by the arrow between
    them, or nothing more, and then it goes under the carrier to the sound
    */
    private static paintConnections(
        out: Gizmo2DDrawList,
        view: FmInstrumentView,
        measurer: InputGizmo2DPainter.TextMeasurer,
    ): void {
        const modulator = view.getColumnBox(FmInstrumentSection.MODULATOR);
        const carrier = view.getColumnBox(FmInstrumentSection.CARRIER);
        const sound = view.getColumnBox(FmInstrumentSection.VOICE);
        const plot = view.getWaveBox(FmInstrumentSection.CARRIER);
        const y = plot.getY() + 0.5 * plot.getHeight();
        const color = FmInstrumentViewPainter.colorOf(view, FmInstrumentSection.MODULATOR);
        FmInstrumentViewPainter.paintArrow(
            out,
            carrier.getRight(),
            sound.getX(),
            y,
            FmInstrumentViewPainter.colorOf(view, FmInstrumentSection.CARRIER),
        );
        if (view.getVoice().isAdditive()) {
            const low = modulator.getBottom() + 9.0;
            const to = sound.getX() + 0.5 * sound.getWidth();
            const from = modulator.getX() + 0.5 * modulator.getWidth();
            out.addOverlayLine(from, modulator.getBottom(), from, low, color, 2.0);
            out.addOverlayLine(from, low, to, low, color, 2.0);
            out.addOverlayLine(to, low, to, sound.getBottom() + FmInstrumentViewPainter.ARROW_HEAD, color, 2.0);
            out.addOverlayPolygon(
                [to - FmInstrumentViewPainter.ARROW_HEAD, to, to + FmInstrumentViewPainter.ARROW_HEAD],
                [
                    sound.getBottom() + 2.0 * FmInstrumentViewPainter.ARROW_HEAD,
                    sound.getBottom(),
                    sound.getBottom() + 2.0 * FmInstrumentViewPainter.ARROW_HEAD,
                ],
                color,
            );
        } else {
            FmInstrumentViewPainter.paintArrow(out, modulator.getRight(), carrier.getX(), y, color);
            InstrumentViewPainter.addCenteredText(
                out,
                "phase",
                new PianoRollBox(modulator.getRight(), y - 18.0, carrier.getX() - modulator.getRight(), 12.0),
                color,
                InstrumentViewPainter.SMALL_FONT_SIZE,
            );
        }
        FmInstrumentViewPainter.paintFeedback(out, view, modulator, color, measurer);
    }

    private static paintFeedback(
        out: Gizmo2DDrawList,
        view: FmInstrumentView,
        modulator: PianoRollBox,
        color: ColorRgb,
        measurer: InputGizmo2DPainter.TextMeasurer,
    ): void {
        const box = view.getFeedbackBox();
        const feedback = view.getVoice().getFeedback();
        const y = box.getY() + 0.5 * box.getHeight();
        const shortText = feedback === 0 ? "no feedback" : "feedback " + feedback;
        const longText = feedback === 0 ? shortText : shortText + " of " + FmVoice.LAST_FEEDBACK;
        const fits = measurer.getTextWidth(longText, InstrumentViewPainter.FONT_SIZE) < modulator.getWidth() - 40.0;
        const text = fits ? longText : shortText;
        const textWidth = measurer.getTextWidth(text, InstrumentViewPainter.FONT_SIZE);
        const left = modulator.getX() + 0.5 * (modulator.getWidth() - textWidth);
        if (feedback > 0) {
            const front = modulator.getX() + 12.0;
            const back = modulator.getRight() - 12.0;
            out.addOverlayLine(back, modulator.getY(), back, y, color, 2.0);
            out.addOverlayLine(back, y, Math.min(back, left + textWidth + 4.0), y, color, 2.0);
            out.addOverlayLine(Math.max(front, left - 4.0), y, front, y, color, 2.0);
            out.addOverlayLine(front, y, front, modulator.getY() - FmInstrumentViewPainter.ARROW_HEAD, color, 2.0);
            out.addOverlayPolygon(
                [front - FmInstrumentViewPainter.ARROW_HEAD, front, front + FmInstrumentViewPainter.ARROW_HEAD],
                [
                    modulator.getY() - 2.0 * FmInstrumentViewPainter.ARROW_HEAD,
                    modulator.getY(),
                    modulator.getY() - 2.0 * FmInstrumentViewPainter.ARROW_HEAD,
                ],
                color,
            );
        }
        InstrumentViewPainter.addText(
            out,
            text,
            left,
            y,
            textWidth,
            FmInstrumentViewPainter.isSelected(view, FmInstrumentSection.FEEDBACK)
                ? InstrumentViewPainter.WHITE
                : feedback === 0
                  ? InstrumentViewPainter.DIM_TEXT
                  : color,
            InstrumentViewPainter.FONT_SIZE,
            measurer,
        );
        if (
            FmInstrumentViewPainter.isSelected(view, FmInstrumentSection.FEEDBACK) ||
            FmInstrumentViewPainter.isPointed(view, FmInstrumentSection.FEEDBACK)
        ) {
            InstrumentViewPainter.frame(
                out,
                new PianoRollBox(left - 5.0, box.getY(), textWidth + 10.0, box.getHeight()),
                1.0,
                FmInstrumentViewPainter.isSelected(view, FmInstrumentSection.FEEDBACK)
                    ? InstrumentViewPainter.WHITE
                    : InstrumentViewPainter.DIM_TEXT,
            );
        }
    }

    private static isSelected(view: FmInstrumentView, section: FmInstrumentSection): boolean {
        return view.getSelected().isSection(section, view.getTab());
    }

    private static isPointed(view: FmInstrumentView, section: FmInstrumentSection): boolean {
        const hovered = view.getHovered();
        return (
            hovered.getKind() === InstrumentViewPartKind.DIAGRAM &&
            FmInstrumentPart.ofNumber(hovered.getIndex()).isSection(section, view.getTab())
        );
    }

    /**
    The box of a column with its title, framed in white when it is selected and no register of it is
    */
    private static paintColumn(
        out: Gizmo2DDrawList,
        view: FmInstrumentView,
        section: FmInstrumentSection,
        title: string,
        measurer: InputGizmo2DPainter.TextMeasurer,
    ): void {
        const box = view.getColumnBox(section);
        const color = FmInstrumentViewPainter.colorOf(view, section);
        InstrumentViewPainter.fill(out, box, InstrumentViewPainter.PANEL);
        InstrumentViewPainter.addText(
            out,
            title,
            box.getX() + FmInstrumentView.GAP,
            box.getY() + 0.5 * FmInstrumentView.TITLE_HEIGHT,
            box.getWidth() - 2.0 * FmInstrumentView.GAP,
            color,
            InstrumentViewPainter.FONT_SIZE,
            measurer,
        );
        const selected =
            FmInstrumentViewPainter.isSelected(view, section) &&
            view.getSelected().getField() === FmInstrumentPart.NONE;
        InstrumentViewPainter.frame(
            out,
            box,
            selected ? 2.0 : 1.0,
            selected
                ? InstrumentViewPainter.WHITE
                : FmInstrumentViewPainter.isPointed(view, section)
                  ? color
                  : InstrumentViewPainter.mix(InstrumentViewPainter.PANEL, color, 0.5),
        );
    }

    private static paintOperator(
        out: Gizmo2DDrawList,
        view: FmInstrumentView,
        section: FmInstrumentSection,
        operator: FmOperator,
        wave: FmVoiceWave,
        measurer: InputGizmo2DPainter.TextMeasurer,
    ): void {
        const first = section === FmInstrumentSection.MODULATOR;
        const color = FmInstrumentViewPainter.colorOf(view, section);
        FmInstrumentViewPainter.paintColumn(out, view, section, first ? "Modulator" : "Carrier", measurer);
        FmInstrumentViewPainter.paintWave(out, view.getWaveBox(section), wave, section, 1.0, color);
        FmInstrumentViewPainter.paintEnvelope(out, view, section, operator, color, measurer);
        for (let i = 0; i < FmInstrumentPart.FIELDS; i++) {
            const selected = FmInstrumentViewPainter.isSelected(view, section) && view.getSelected().getField() === i;
            const pointed =
                FmInstrumentViewPainter.isPointed(view, section) &&
                FmInstrumentPart.ofNumber(view.getHovered().getIndex()).getField() === i;
            InstrumentViewPainter.paintField(
                out,
                view.getFieldBox(section, i),
                FmInstrumentView.getFieldTitle(i),
                view.getFieldText(section, i),
                selected,
                pointed,
                measurer,
            );
        }
    }

    private static paintVoice(
        out: Gizmo2DDrawList,
        view: FmInstrumentView,
        wave: FmVoiceWave,
        measurer: InputGizmo2DPainter.TextMeasurer,
    ): void {
        const section = FmInstrumentSection.VOICE;
        const additive = view.getVoice().isAdditive();
        FmInstrumentViewPainter.paintColumn(
            out,
            view,
            section,
            additive ? "Sound: both added" : "Sound: the carrier moved",
            measurer,
        );
        FmInstrumentViewPainter.paintWave(
            out,
            view.getWaveBox(section),
            wave,
            section,
            additive ? 2.0 : 1.0,
            FmInstrumentViewPainter.colorOf(view, section),
        );
        for (let i = 0; i < FmInstrumentPart.FIELDS; i++) {
            const text = view.getSoundText(i);
            if (text !== "") {
                InstrumentViewPainter.paintField(
                    out,
                    view.getFieldBox(section, i),
                    "",
                    text,
                    i === 1 && FmInstrumentViewPainter.isSelected(view, FmInstrumentSection.KEY_OFFSET),
                    i === 1 && FmInstrumentViewPainter.isPointed(view, FmInstrumentSection.KEY_OFFSET),
                    measurer,
                );
            }
        }
    }

    /**
    @param section MODULATOR, CARRIER or VOICE, for the sound
    @param limit the sample that reaches the side of the plot
    */
    private static paintWave(
        out: Gizmo2DDrawList,
        box: PianoRollBox,
        wave: FmVoiceWave,
        section: FmInstrumentSection,
        limit: number,
        color: ColorRgb,
    ): void {
        if (
            box.getHeight() < InstrumentViewPainter.SMALLEST_PLOT ||
            box.getWidth() < InstrumentViewPainter.SMALLEST_PLOT
        ) {
            return;
        }
        InstrumentViewPainter.fill(out, box, InstrumentViewPainter.BACKGROUND);
        const middle = box.getY() + 0.5 * box.getHeight();
        const scale = (0.5 * box.getHeight() - 2.0) / limit;
        InstrumentViewPainter.fillArea(out, box.getX(), middle, box.getWidth(), 1.0, InstrumentViewPainter.PANEL_LINE);
        InstrumentViewPainter.fillArea(
            out,
            box.getX() + 0.5 * box.getWidth(),
            box.getY(),
            1.0,
            box.getHeight(),
            InstrumentViewPainter.PANEL_LINE,
        );
        let lastX = 0.0;
        let lastY = 0.0;
        for (let i = 0; i < wave.getSampleCount(); i++) {
            const sample =
                section === FmInstrumentSection.MODULATOR
                    ? wave.getModulator(i)
                    : section === FmInstrumentSection.CARRIER
                      ? wave.getCarrier(i)
                      : wave.getSound(i);
            const x = box.getX() + (box.getWidth() * i) / (wave.getSampleCount() - 1);
            const y = middle - sample * scale;
            if (i > 0) {
                out.addOverlayLine(lastX, lastY, x, y, color, 1.5);
            }
            lastX = x;
            lastY = y;
        }
    }

    /**
    The loudness of an operator in a note of a second, in decibels, and the moment of the note that plays
    */
    private static paintEnvelope(
        out: Gizmo2DDrawList,
        view: FmInstrumentView,
        section: FmInstrumentSection,
        operator: FmOperator,
        color: ColorRgb,
        measurer: InputGizmo2DPainter.TextMeasurer,
    ): void {
        const box = view.getEnvelopeBox(section);
        if (
            box.getHeight() < InstrumentViewPainter.SMALLEST_PLOT ||
            box.getWidth() < InstrumentViewPainter.SMALLEST_PLOT
        ) {
            return;
        }
        InstrumentViewPainter.fill(out, box, InstrumentViewPainter.BACKGROUND);
        const seconds = FmInstrumentView.PRESSED_SECONDS + FmInstrumentView.RELEASED_SECONDS;
        const release = box.getX() + (box.getWidth() * FmInstrumentView.PRESSED_SECONDS) / seconds;
        InstrumentViewPainter.fillArea(
            out,
            release,
            box.getY(),
            1.0,
            box.getHeight(),
            InstrumentViewPainter.PANEL_LINE,
        );
        const points = Math.max(2, Math.floor(box.getWidth()));
        const curve = new FmEnvelopeCurve(
            operator,
            FmSynthesizer.frequencyOf(view.getPitch()),
            FmInstrumentView.PRESSED_SECONDS,
            FmInstrumentView.RELEASED_SECONDS,
            points,
        );
        let lastY = 0.0;
        for (let i = 0; i < points; i++) {
            const y = FmInstrumentViewPainter.heightOf(box, curve.getLoss(i));
            if (i > 0) {
                out.addOverlayLine(box.getX() + i - 1.0, lastY, box.getX() + i, y, color, 1.5);
            }
            lastY = y;
        }
        if (box.getHeight() >= 30.0) {
            InstrumentViewPainter.addText(
                out,
                "released",
                release + 4.0,
                box.getY() + 8.0,
                box.getRight() - release - 6.0,
                InstrumentViewPainter.FAINT_TEXT,
                InstrumentViewPainter.SMALL_FONT_SIZE,
                measurer,
            );
        }
        const monitor = view.getMonitor();
        if (monitor.isActive()) {
            const moment = monitor.isReleased()
                ? FmInstrumentView.PRESSED_SECONDS + monitor.getReleasedSeconds()
                : monitor.getPressedSeconds();
            const limit = monitor.isReleased() ? seconds : FmInstrumentView.PRESSED_SECONDS;
            const x = box.getX() + (box.getWidth() * Math.min(limit, moment)) / seconds;
            const y = FmInstrumentViewPainter.heightOf(
                box,
                section === FmInstrumentSection.MODULATOR ? monitor.getModulatorLoss() : monitor.getCarrierLoss(),
            );
            InstrumentViewPainter.fillArea(out, x, box.getY(), 1.0, box.getHeight(), InstrumentViewPainter.FAINT_TEXT);
            InstrumentViewPainter.fillArea(
                out,
                Math.min(x, box.getRight() - 3.0) - 3.0,
                y - 3.0,
                6.0,
                6.0,
                InstrumentViewPainter.WHITE,
            );
        }
    }

    private static heightOf(box: PianoRollBox, loss: number): number {
        return (
            box.getY() + 2.0 + (box.getHeight() - 4.0) * Math.min(1.0, loss / FmInstrumentViewPainter.ENVELOPE_RANGE)
        );
    }
}
