import { ColorRgb } from "../../common/color/ColorRgb.js";
import { FmEnvelopeCurve } from "../../media/music/synthesis/FmEnvelopeCurve.js";
import { FmInstrumentPart } from "../../media/music/synthesis/FmInstrumentPart.js";
import { FmInstrumentSection } from "../../media/music/synthesis/FmInstrumentSection.js";
import { FmInstrumentView } from "../../gui/music/fmsynthesis/FmInstrumentView.js";
import { FmInstrumentViewPartKind } from "../../gui/music/fmsynthesis/FmInstrumentViewPartKind.js";
import type { FmOperator } from "../../media/music/synthesis/FmOperator.js";
import { FmSynthesizer } from "../../media/music/synthesis/FmSynthesizer.js";
import { FmVoice } from "../../media/music/synthesis/FmVoice.js";
import { FmVoiceWave } from "../../media/music/synthesis/FmVoiceWave.js";
import { GeneralMidi } from "../../media/music/GeneralMidi.js";
import { Gizmo2DDrawList } from "../gizmo/Gizmo2DDrawList.js";
import type { InputGizmo2DPainter } from "../gizmo/InputGizmo2DPainter.js";
import { PianoRollBox } from "../../gui/music/pianoroll/PianoRollBox.js";

/**
Port of `vsdk.toolkit.render.music.FmInstrumentViewPainter`.

Draws an `FmInstrumentView` in a `Gizmo2DDrawList`, in pixels from the upper left corner of the surface, for any backend
that draws those lists. What is of the modulator is orange, what is of the carrier is blue, and what is heard is green;
the part selected has a white frame, and a voice that the instrument does not play is pale.
*/
export class FmInstrumentViewPainter {
    private static readonly FONT_SIZE = 12;
    private static readonly SMALL_FONT_SIZE = 10;
    /// The periods of the note in the plots of the waves, and the samples of each one
    private static readonly TURNS = 2;
    private static readonly SAMPLES_PER_TURN = 256;
    /// The decibels from the top to the bottom of the plot of an envelope
    private static readonly ENVELOPE_RANGE = 60.0;
    /// The sample of what is heard that reaches the side of its plot
    private static readonly FULL_SAMPLE = 0.5;
    private static readonly ARROW_HEAD = 5.0;
    private static readonly SMALLEST_PLOT = 12.0;

    private static readonly BACKGROUND = new ColorRgb(0.08, 0.085, 0.1);
    private static readonly PANEL = new ColorRgb(0.16, 0.17, 0.2);
    private static readonly PANEL_LINE = new ColorRgb(0.28, 0.3, 0.35);
    private static readonly BUTTON = new ColorRgb(0.27, 0.29, 0.34);
    private static readonly HOVERED_BUTTON = new ColorRgb(0.36, 0.39, 0.46);
    private static readonly EMPTY_BUTTON = new ColorRgb(0.2, 0.21, 0.24);
    private static readonly ACTIVE = new ColorRgb(0.36, 0.78, 0.89);
    private static readonly TEXT = new ColorRgb(0.9, 0.91, 0.93);
    private static readonly DIM_TEXT = new ColorRgb(0.62, 0.65, 0.7);
    private static readonly FAINT_TEXT = new ColorRgb(0.38, 0.4, 0.45);
    private static readonly DARK_TEXT = new ColorRgb(0.08, 0.09, 0.11);
    private static readonly WHITE = new ColorRgb(1.0, 1.0, 1.0);
    private static readonly WHITE_KEY = new ColorRgb(0.92, 0.92, 0.9);
    private static readonly BLACK_KEY = new ColorRgb(0.12, 0.12, 0.13);
    private static readonly MODULATOR = new ColorRgb(0.97, 0.66, 0.36);
    private static readonly CARRIER = new ColorRgb(0.45, 0.7, 1.0);
    private static readonly SOUND = new ColorRgb(0.52, 0.88, 0.56);

    private constructor() {}

    /**
    @param measurer measures the texts as the backend draws them
    */
    public static paint(
        out: Gizmo2DDrawList,
        view: FmInstrumentView,
        measurer: InputGizmo2DPainter.TextMeasurer,
    ): void {
        FmInstrumentViewPainter.fillArea(
            out,
            0.0,
            0.0,
            view.getWidth(),
            view.getHeight(),
            FmInstrumentViewPainter.BACKGROUND,
        );
        FmInstrumentViewPainter.paintList(out, view, measurer);
        FmInstrumentViewPainter.paintInstrumentBar(out, view, measurer);
        FmInstrumentViewPainter.paintDiagram(out, view, measurer);
        FmInstrumentViewPainter.paintPianoBar(out, view, measurer);
        FmInstrumentViewPainter.paintSound(out, view);
        FmInstrumentViewPainter.paintPiano(out, view);
    }

    //= Drawing ================================================================

    private static fill(out: Gizmo2DDrawList, box: PianoRollBox, color: ColorRgb): void {
        if (box.getWidth() > 0.0 && box.getHeight() > 0.0) {
            out.addOverlayRectangle(box.getX(), box.getY(), box.getWidth(), box.getHeight(), color);
        }
    }

    private static fillArea(
        out: Gizmo2DDrawList,
        x: number,
        y: number,
        width: number,
        height: number,
        color: ColorRgb,
    ): void {
        FmInstrumentViewPainter.fill(out, new PianoRollBox(x, y, width, height), color);
    }

    private static frame(out: Gizmo2DDrawList, box: PianoRollBox, width: number, color: ColorRgb): void {
        FmInstrumentViewPainter.fillArea(out, box.getX(), box.getY(), box.getWidth(), width, color);
        FmInstrumentViewPainter.fillArea(out, box.getX(), box.getBottom() - width, box.getWidth(), width, color);
        FmInstrumentViewPainter.fillArea(out, box.getX(), box.getY(), width, box.getHeight(), color);
        FmInstrumentViewPainter.fillArea(out, box.getRight() - width, box.getY(), width, box.getHeight(), color);
    }

    /**
    A text from its left side, centered on a height, without its last letters when it is wider than its place
    */
    private static addText(
        out: Gizmo2DDrawList,
        text: string,
        left: number,
        middle: number,
        width: number,
        color: ColorRgb,
        fontSize: number,
        measurer: InputGizmo2DPainter.TextMeasurer,
    ): void {
        let shown = text;
        let length = text.length;
        while (length > 0 && measurer.getTextWidth(shown, fontSize) > width) {
            length--;
            shown = text.substring(0, length) + "...";
        }
        if (length > 0) {
            out.addOverlayLabel(
                left + 0.5 * measurer.getTextWidth(shown, fontSize),
                middle,
                shown,
                color,
                fontSize,
                Gizmo2DDrawList.Alignment.CENTER,
            );
        }
    }

    private static addCenteredText(
        out: Gizmo2DDrawList,
        text: string,
        box: PianoRollBox,
        color: ColorRgb,
        fontSize: number,
    ): void {
        out.addOverlayLabel(
            box.getX() + 0.5 * box.getWidth(),
            box.getY() + 0.5 * box.getHeight(),
            text,
            color,
            fontSize,
            Gizmo2DDrawList.Alignment.CENTER,
        );
    }

    private static mix(first: ColorRgb, second: ColorRgb, part: number): ColorRgb {
        return new ColorRgb(
            first.r() + (second.r() - first.r()) * part,
            first.g() + (second.g() - first.g()) * part,
            first.b() + (second.b() - first.b()) * part,
        );
    }

    private static isHovered(view: FmInstrumentView, kind: FmInstrumentViewPartKind, index: number): boolean {
        return view.getHovered().getKind() === kind && view.getHovered().getIndex() === index;
    }

    private static paintButton(
        out: Gizmo2DDrawList,
        view: FmInstrumentView,
        kind: FmInstrumentViewPartKind,
        text: string,
        active: boolean,
    ): void {
        const box = view.getButtonBox(kind);
        FmInstrumentViewPainter.fill(
            out,
            box,
            active
                ? FmInstrumentViewPainter.ACTIVE
                : FmInstrumentViewPainter.isHovered(view, kind, -1)
                  ? FmInstrumentViewPainter.HOVERED_BUTTON
                  : FmInstrumentViewPainter.BUTTON,
        );
        FmInstrumentViewPainter.addCenteredText(
            out,
            text,
            box,
            active ? FmInstrumentViewPainter.DARK_TEXT : FmInstrumentViewPainter.TEXT,
            FmInstrumentViewPainter.FONT_SIZE,
        );
    }

    private static paintArrow(out: Gizmo2DDrawList, x0: number, x1: number, y: number, color: ColorRgb): void {
        out.addOverlayLine(x0, y, x1 - FmInstrumentViewPainter.ARROW_HEAD, y, color, 2.0);
        out.addOverlayPolygon(
            [x1 - 2.0 * FmInstrumentViewPainter.ARROW_HEAD, x1, x1 - 2.0 * FmInstrumentViewPainter.ARROW_HEAD],
            [y - FmInstrumentViewPainter.ARROW_HEAD, y, y + FmInstrumentViewPainter.ARROW_HEAD],
            color,
        );
    }

    //= The instruments ========================================================

    private static paintInstrumentBar(
        out: Gizmo2DDrawList,
        view: FmInstrumentView,
        measurer: InputGizmo2DPainter.TextMeasurer,
    ): void {
        FmInstrumentViewPainter.fillArea(
            out,
            0.0,
            0.0,
            view.getWidth(),
            FmInstrumentView.BAR_HEIGHT,
            FmInstrumentViewPainter.PANEL,
        );
        FmInstrumentViewPainter.paintButton(
            out,
            view,
            FmInstrumentViewPartKind.PROGRAMS,
            "Programs",
            !view.isPercussion(),
        );
        FmInstrumentViewPainter.paintButton(
            out,
            view,
            FmInstrumentViewPartKind.PERCUSSIONS,
            "Percussion",
            view.isPercussion(),
        );
        FmInstrumentViewPainter.paintButton(out, view, FmInstrumentViewPartKind.PREVIOUS, "<", false);
        FmInstrumentViewPainter.paintButton(out, view, FmInstrumentViewPartKind.NEXT, ">", false);
        for (let i = 0; i < 2; i++) {
            const box = view.getVoiceButtonBox(i);
            const active = view.getVoiceIndex() === i;
            const played = i === 0 || view.getInstrument().isDoubleVoice();
            FmInstrumentViewPainter.fill(
                out,
                box,
                active
                    ? FmInstrumentViewPainter.ACTIVE
                    : FmInstrumentViewPainter.isHovered(view, FmInstrumentViewPartKind.VOICE, i)
                      ? FmInstrumentViewPainter.HOVERED_BUTTON
                      : played
                        ? FmInstrumentViewPainter.BUTTON
                        : FmInstrumentViewPainter.EMPTY_BUTTON,
            );
            FmInstrumentViewPainter.addCenteredText(
                out,
                "Voice " + (i + 1),
                box,
                active
                    ? FmInstrumentViewPainter.DARK_TEXT
                    : played
                      ? FmInstrumentViewPainter.TEXT
                      : FmInstrumentViewPainter.FAINT_TEXT,
                FmInstrumentViewPainter.FONT_SIZE,
            );
        }
        const left = view.getButtonBox(FmInstrumentViewPartKind.NEXT).getRight() + 2.0 * FmInstrumentView.GAP;
        FmInstrumentViewPainter.addText(
            out,
            view.getInstrumentText(view.getInstrumentIndex()),
            left,
            0.5 * FmInstrumentView.BAR_HEIGHT,
            view.getVoiceButtonBox(0).getX() - left - FmInstrumentView.GAP,
            FmInstrumentViewPainter.TEXT,
            FmInstrumentViewPainter.FONT_SIZE,
            measurer,
        );
    }

    private static paintList(
        out: Gizmo2DDrawList,
        view: FmInstrumentView,
        measurer: InputGizmo2DPainter.TextMeasurer,
    ): void {
        const list = view.getListBox();
        FmInstrumentViewPainter.fill(out, list, FmInstrumentViewPainter.PANEL);
        for (let i = view.getFirstRow(); i < view.getListSize(); i++) {
            const index = view.getListStart() + i;
            const row = view.getRowBox(index);
            if (row.getBottom() > list.getBottom()) {
                break;
            }
            const shown = index === view.getInstrumentIndex();
            if (shown || FmInstrumentViewPainter.isHovered(view, FmInstrumentViewPartKind.INSTRUMENT, index)) {
                FmInstrumentViewPainter.fill(
                    out,
                    row,
                    shown ? FmInstrumentViewPainter.ACTIVE : FmInstrumentViewPainter.HOVERED_BUTTON,
                );
            }
            FmInstrumentViewPainter.addText(
                out,
                view.getInstrumentText(index),
                row.getX() + FmInstrumentView.GAP,
                row.getY() + 0.5 * row.getHeight(),
                row.getWidth() - 2.0 * FmInstrumentView.GAP,
                shown ? FmInstrumentViewPainter.DARK_TEXT : FmInstrumentViewPainter.TEXT,
                FmInstrumentViewPainter.FONT_SIZE,
                measurer,
            );
        }
        FmInstrumentViewPainter.fill(out, view.getListScrollBox(), FmInstrumentViewPainter.EMPTY_BUTTON);
        const thumb = view.getListThumbBox();
        FmInstrumentViewPainter.fillArea(
            out,
            thumb.getX() + 2.0,
            thumb.getY() + 1.0,
            thumb.getWidth() - 4.0,
            thumb.getHeight() - 2.0,
            FmInstrumentViewPainter.isHovered(view, FmInstrumentViewPartKind.LIST_SCROLL, -1)
                ? FmInstrumentViewPainter.DIM_TEXT
                : FmInstrumentViewPainter.FAINT_TEXT,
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
                  ? FmInstrumentViewPainter.SOUND
                  : FmInstrumentViewPainter.MODULATOR;
        return view.isVoicePlayed() ? color : FmInstrumentViewPainter.mix(color, FmInstrumentViewPainter.PANEL, 0.55);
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
            FmInstrumentViewPainter.addCenteredText(
                out,
                "phase",
                new PianoRollBox(modulator.getRight(), y - 18.0, carrier.getX() - modulator.getRight(), 12.0),
                color,
                FmInstrumentViewPainter.SMALL_FONT_SIZE,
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
        const fits = measurer.getTextWidth(longText, FmInstrumentViewPainter.FONT_SIZE) < modulator.getWidth() - 40.0;
        const text = fits ? longText : shortText;
        const textWidth = measurer.getTextWidth(text, FmInstrumentViewPainter.FONT_SIZE);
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
        FmInstrumentViewPainter.addText(
            out,
            text,
            left,
            y,
            textWidth,
            FmInstrumentViewPainter.isSelected(view, FmInstrumentSection.FEEDBACK)
                ? FmInstrumentViewPainter.WHITE
                : feedback === 0
                  ? FmInstrumentViewPainter.DIM_TEXT
                  : color,
            FmInstrumentViewPainter.FONT_SIZE,
            measurer,
        );
        if (
            FmInstrumentViewPainter.isSelected(view, FmInstrumentSection.FEEDBACK) ||
            FmInstrumentViewPainter.isPointed(view, FmInstrumentSection.FEEDBACK)
        ) {
            FmInstrumentViewPainter.frame(
                out,
                new PianoRollBox(left - 5.0, box.getY(), textWidth + 10.0, box.getHeight()),
                1.0,
                FmInstrumentViewPainter.isSelected(view, FmInstrumentSection.FEEDBACK)
                    ? FmInstrumentViewPainter.WHITE
                    : FmInstrumentViewPainter.DIM_TEXT,
            );
        }
    }

    private static isSelected(view: FmInstrumentView, section: FmInstrumentSection): boolean {
        return view.getSelected().isSection(section, view.getVoiceIndex());
    }

    private static isPointed(view: FmInstrumentView, section: FmInstrumentSection): boolean {
        const hovered = view.getHovered();
        return (
            hovered.getKind() === FmInstrumentViewPartKind.DIAGRAM &&
            hovered.getElement().isSection(section, view.getVoiceIndex())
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
        FmInstrumentViewPainter.fill(out, box, FmInstrumentViewPainter.PANEL);
        FmInstrumentViewPainter.addText(
            out,
            title,
            box.getX() + FmInstrumentView.GAP,
            box.getY() + 0.5 * FmInstrumentView.TITLE_HEIGHT,
            box.getWidth() - 2.0 * FmInstrumentView.GAP,
            color,
            FmInstrumentViewPainter.FONT_SIZE,
            measurer,
        );
        const selected =
            FmInstrumentViewPainter.isSelected(view, section) &&
            view.getSelected().getField() === FmInstrumentPart.NONE;
        FmInstrumentViewPainter.frame(
            out,
            box,
            selected ? 2.0 : 1.0,
            selected
                ? FmInstrumentViewPainter.WHITE
                : FmInstrumentViewPainter.isPointed(view, section)
                  ? color
                  : FmInstrumentViewPainter.mix(FmInstrumentViewPainter.PANEL, color, 0.5),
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
                FmInstrumentViewPainter.isPointed(view, section) && view.getHovered().getElement().getField() === i;
            FmInstrumentViewPainter.paintField(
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

    private static paintField(
        out: Gizmo2DDrawList,
        box: PianoRollBox,
        name: string,
        text: string,
        selected: boolean,
        pointed: boolean,
        measurer: InputGizmo2DPainter.TextMeasurer,
    ): void {
        if (pointed) {
            FmInstrumentViewPainter.fill(out, box, FmInstrumentViewPainter.HOVERED_BUTTON);
        }
        const middle = box.getY() + 0.5 * box.getHeight();
        const nameWidth = name === "" ? 0.0 : Math.min(0.5 * box.getWidth(), 88.0);
        FmInstrumentViewPainter.addText(
            out,
            name,
            box.getX() + 4.0,
            middle,
            nameWidth - 4.0,
            FmInstrumentViewPainter.DIM_TEXT,
            FmInstrumentViewPainter.SMALL_FONT_SIZE,
            measurer,
        );
        FmInstrumentViewPainter.addText(
            out,
            text,
            box.getX() + 4.0 + nameWidth,
            middle,
            box.getWidth() - nameWidth - 8.0,
            FmInstrumentViewPainter.TEXT,
            FmInstrumentViewPainter.SMALL_FONT_SIZE,
            measurer,
        );
        if (selected) {
            FmInstrumentViewPainter.frame(out, box, 1.0, FmInstrumentViewPainter.WHITE);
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
                FmInstrumentViewPainter.paintField(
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
    @param section FmInstrumentViewPainter.MODULATOR, FmInstrumentViewPainter.CARRIER or VOICE, for the sound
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
            box.getHeight() < FmInstrumentViewPainter.SMALLEST_PLOT ||
            box.getWidth() < FmInstrumentViewPainter.SMALLEST_PLOT
        ) {
            return;
        }
        FmInstrumentViewPainter.fill(out, box, FmInstrumentViewPainter.BACKGROUND);
        const middle = box.getY() + 0.5 * box.getHeight();
        const scale = (0.5 * box.getHeight() - 2.0) / limit;
        FmInstrumentViewPainter.fillArea(
            out,
            box.getX(),
            middle,
            box.getWidth(),
            1.0,
            FmInstrumentViewPainter.PANEL_LINE,
        );
        FmInstrumentViewPainter.fillArea(
            out,
            box.getX() + 0.5 * box.getWidth(),
            box.getY(),
            1.0,
            box.getHeight(),
            FmInstrumentViewPainter.PANEL_LINE,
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
            box.getHeight() < FmInstrumentViewPainter.SMALLEST_PLOT ||
            box.getWidth() < FmInstrumentViewPainter.SMALLEST_PLOT
        ) {
            return;
        }
        FmInstrumentViewPainter.fill(out, box, FmInstrumentViewPainter.BACKGROUND);
        const seconds = FmInstrumentView.PRESSED_SECONDS + FmInstrumentView.RELEASED_SECONDS;
        const release = box.getX() + (box.getWidth() * FmInstrumentView.PRESSED_SECONDS) / seconds;
        FmInstrumentViewPainter.fillArea(
            out,
            release,
            box.getY(),
            1.0,
            box.getHeight(),
            FmInstrumentViewPainter.PANEL_LINE,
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
            FmInstrumentViewPainter.addText(
                out,
                "released",
                release + 4.0,
                box.getY() + 8.0,
                box.getRight() - release - 6.0,
                FmInstrumentViewPainter.FAINT_TEXT,
                FmInstrumentViewPainter.SMALL_FONT_SIZE,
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
            FmInstrumentViewPainter.fillArea(
                out,
                x,
                box.getY(),
                1.0,
                box.getHeight(),
                FmInstrumentViewPainter.FAINT_TEXT,
            );
            FmInstrumentViewPainter.fillArea(
                out,
                Math.min(x, box.getRight() - 3.0) - 3.0,
                y - 3.0,
                6.0,
                6.0,
                FmInstrumentViewPainter.WHITE,
            );
        }
    }

    private static heightOf(box: PianoRollBox, loss: number): number {
        return (
            box.getY() + 2.0 + (box.getHeight() - 4.0) * Math.min(1.0, loss / FmInstrumentViewPainter.ENVELOPE_RANGE)
        );
    }

    //= The piano ==============================================================

    private static paintPianoBar(
        out: Gizmo2DDrawList,
        view: FmInstrumentView,
        measurer: InputGizmo2DPainter.TextMeasurer,
    ): void {
        const top = view.getMiddle();
        const middle = top + 0.5 * FmInstrumentView.BAR_HEIGHT;
        FmInstrumentViewPainter.fillArea(
            out,
            0.0,
            top,
            view.getWidth(),
            FmInstrumentView.BAR_HEIGHT,
            FmInstrumentViewPainter.PANEL,
        );
        FmInstrumentViewPainter.fillArea(out, 0.0, top, view.getWidth(), 1.0, FmInstrumentViewPainter.PANEL_LINE);
        FmInstrumentViewPainter.paintButton(out, view, FmInstrumentViewPartKind.OCTAVE_DOWN, "<", false);
        FmInstrumentViewPainter.paintButton(out, view, FmInstrumentViewPartKind.OCTAVE_UP, ">", false);
        const left = view.getButtonBox(FmInstrumentViewPartKind.OCTAVE_UP).getRight() + FmInstrumentView.GAP;
        FmInstrumentViewPainter.addText(
            out,
            "Z plays " + GeneralMidi.getNoteName(view.getTypingOctave()),
            left,
            middle,
            80.0,
            FmInstrumentViewPainter.TEXT,
            FmInstrumentViewPainter.FONT_SIZE,
            measurer,
        );
        FmInstrumentViewPainter.addText(
            out,
            view.describe(),
            left + 86.0,
            middle,
            view.getWidth() - left - 86.0 - FmInstrumentView.GAP,
            FmInstrumentViewPainter.DIM_TEXT,
            FmInstrumentViewPainter.FONT_SIZE,
            measurer,
        );
    }

    /**
    The wave of what is heard, between two crossings of zero that keep it still
    */
    private static paintSound(out: Gizmo2DDrawList, view: FmInstrumentView): void {
        const box = view.getSoundBox();
        if (
            box.getHeight() < FmInstrumentViewPainter.SMALLEST_PLOT ||
            box.getWidth() < FmInstrumentViewPainter.SMALLEST_PLOT
        ) {
            return;
        }
        const middle = box.getY() + 0.5 * box.getHeight();
        FmInstrumentViewPainter.fillArea(
            out,
            box.getX(),
            middle,
            box.getWidth(),
            1.0,
            FmInstrumentViewPainter.PANEL_LINE,
        );
        const wave = view.getWave();
        const first = view.getFirstShownSample();
        const scale = (0.5 * box.getHeight() - 2.0) / FmInstrumentViewPainter.FULL_SAMPLE;
        let lastX = 0.0;
        let lastY = 0.0;
        for (let i = 0; i < FmInstrumentView.SHOWN_SAMPLES; i++) {
            const sample = Math.max(
                -FmInstrumentViewPainter.FULL_SAMPLE,
                Math.min(FmInstrumentViewPainter.FULL_SAMPLE, wave[first + i]!),
            );
            const x = box.getX() + (box.getWidth() * i) / (FmInstrumentView.SHOWN_SAMPLES - 1);
            const y = middle - sample * scale;
            if (i > 0) {
                out.addOverlayLine(lastX, lastY, x, y, FmInstrumentViewPainter.SOUND, 1.5);
            }
            lastX = x;
            lastY = y;
        }
    }

    private static paintPiano(out: Gizmo2DDrawList, view: FmInstrumentView): void {
        const keyboard = view.getKeyboard();
        if (
            keyboard.getBox().getHeight() < FmInstrumentViewPainter.SMALLEST_PLOT ||
            keyboard.getBox().getWidth() < FmInstrumentViewPainter.SMALLEST_PLOT
        ) {
            return;
        }
        for (let pass = 0; pass < 2; pass++) {
            for (let key = keyboard.getFirstKey(); key <= keyboard.getLastKey(); key++) {
                if (GeneralMidi.isBlackKey(key) === (pass === 1)) {
                    FmInstrumentViewPainter.paintKey(out, view, key, keyboard.getKeyBox(key));
                }
            }
        }
    }

    private static paintKey(out: Gizmo2DDrawList, view: FmInstrumentView, key: number, box: PianoRollBox): void {
        const black = GeneralMidi.isBlackKey(key);
        let color = black ? FmInstrumentViewPainter.BLACK_KEY : FmInstrumentViewPainter.WHITE_KEY;
        if (!view.hasSound(key)) {
            color = FmInstrumentViewPainter.mix(color, FmInstrumentViewPainter.FAINT_TEXT, 0.7);
        } else if (view.isSounding(key)) {
            color = FmInstrumentViewPainter.SOUND;
        } else if (view.isPercussion() && key === view.getPercussionKey()) {
            color = FmInstrumentViewPainter.ACTIVE;
        } else if (FmInstrumentViewPainter.isHovered(view, FmInstrumentViewPartKind.KEY, key)) {
            color = FmInstrumentViewPainter.mix(color, FmInstrumentViewPainter.ACTIVE, 0.35);
        }
        FmInstrumentViewPainter.fill(out, box, color);
        if (!black) {
            FmInstrumentViewPainter.fillArea(
                out,
                box.getRight() - 1.0,
                box.getY(),
                1.0,
                box.getHeight(),
                FmInstrumentViewPainter.FAINT_TEXT,
            );
        }
        const letter = view.getTypingLetter(key);
        if (letter !== "" && box.getHeight() > 40.0 && box.getWidth() >= 8.0) {
            FmInstrumentViewPainter.addCenteredText(
                out,
                letter,
                new PianoRollBox(box.getX(), box.getBottom() - 30.0, box.getWidth(), 12.0),
                view.isSounding(key) || !black ? FmInstrumentViewPainter.DARK_TEXT : FmInstrumentViewPainter.DIM_TEXT,
                FmInstrumentViewPainter.SMALL_FONT_SIZE,
            );
        }
        if (key % 12 === 0 && box.getHeight() > 24.0) {
            FmInstrumentViewPainter.addCenteredText(
                out,
                GeneralMidi.getNoteName(key),
                new PianoRollBox(box.getX(), box.getBottom() - 15.0, box.getWidth(), 12.0),
                FmInstrumentViewPainter.DARK_TEXT,
                FmInstrumentViewPainter.SMALL_FONT_SIZE,
            );
        }
    }
}
