import { ColorRgb } from "../../common/color/ColorRgb.js";
import { GeneralMidi } from "../../media/music/GeneralMidi.js";
import { Gizmo2DDrawList } from "../gizmo/Gizmo2DDrawList.js";
import type { InputGizmo2DPainter } from "../gizmo/InputGizmo2DPainter.js";
import { InstrumentView } from "../../gui/music/InstrumentView.js";
import { InstrumentViewPartKind } from "../../gui/music/InstrumentViewPartKind.js";
import { PianoRollBox } from "../../gui/music/pianoroll/PianoRollBox.js";

/**
Port of `vsdk.toolkit.render.music.InstrumentViewPainter`.

Draws what every `InstrumentView` has, all but its diagram, in a `Gizmo2DDrawList`, in pixels from the upper left corner
of the surface, for any backend that draws those lists: the list of the instruments, the bars, the wave of what is
heard, in green, and the piano. The painter of each kind of synthesis extends this one to draw its diagram with the same
colors.
*/
export class InstrumentViewPainter {
    protected static readonly FONT_SIZE = 12;
    protected static readonly SMALL_FONT_SIZE = 10;
    /// The sample of what is heard that reaches the side of its plot
    protected static readonly FULL_SAMPLE = 0.5;
    protected static readonly SMALLEST_PLOT = 12.0;

    protected static readonly BACKGROUND = new ColorRgb(0.08, 0.085, 0.1);
    protected static readonly PANEL = new ColorRgb(0.16, 0.17, 0.2);
    protected static readonly PANEL_LINE = new ColorRgb(0.28, 0.3, 0.35);
    protected static readonly BUTTON = new ColorRgb(0.27, 0.29, 0.34);
    protected static readonly HOVERED_BUTTON = new ColorRgb(0.36, 0.39, 0.46);
    protected static readonly EMPTY_BUTTON = new ColorRgb(0.2, 0.21, 0.24);
    protected static readonly ACTIVE = new ColorRgb(0.36, 0.78, 0.89);
    protected static readonly TEXT = new ColorRgb(0.9, 0.91, 0.93);
    protected static readonly DIM_TEXT = new ColorRgb(0.62, 0.65, 0.7);
    protected static readonly FAINT_TEXT = new ColorRgb(0.38, 0.4, 0.45);
    protected static readonly DARK_TEXT = new ColorRgb(0.08, 0.09, 0.11);
    protected static readonly WHITE = new ColorRgb(1.0, 1.0, 1.0);
    protected static readonly WHITE_KEY = new ColorRgb(0.92, 0.92, 0.9);
    protected static readonly BLACK_KEY = new ColorRgb(0.12, 0.12, 0.13);
    protected static readonly SOUND = new ColorRgb(0.52, 0.88, 0.56);

    protected constructor() {}

    /**
    @param measurer measures the texts as the backend draws them
    */
    protected static paintFrame(
        out: Gizmo2DDrawList,
        view: InstrumentView,
        measurer: InputGizmo2DPainter.TextMeasurer,
    ): void {
        InstrumentViewPainter.fillArea(
            out,
            0.0,
            0.0,
            view.getWidth(),
            view.getHeight(),
            InstrumentViewPainter.BACKGROUND,
        );
        InstrumentViewPainter.paintList(out, view, measurer);
        InstrumentViewPainter.paintInstrumentBar(out, view, measurer);
        InstrumentViewPainter.paintPianoBar(out, view, measurer);
        InstrumentViewPainter.paintSound(out, view);
        InstrumentViewPainter.paintPiano(out, view);
    }

    //= Drawing ================================================================

    protected static fill(out: Gizmo2DDrawList, box: PianoRollBox, color: ColorRgb): void {
        if (box.getWidth() > 0.0 && box.getHeight() > 0.0) {
            out.addOverlayRectangle(box.getX(), box.getY(), box.getWidth(), box.getHeight(), color);
        }
    }

    protected static fillArea(
        out: Gizmo2DDrawList,
        x: number,
        y: number,
        width: number,
        height: number,
        color: ColorRgb,
    ): void {
        InstrumentViewPainter.fill(out, new PianoRollBox(x, y, width, height), color);
    }

    protected static frame(out: Gizmo2DDrawList, box: PianoRollBox, width: number, color: ColorRgb): void {
        InstrumentViewPainter.fillArea(out, box.getX(), box.getY(), box.getWidth(), width, color);
        InstrumentViewPainter.fillArea(out, box.getX(), box.getBottom() - width, box.getWidth(), width, color);
        InstrumentViewPainter.fillArea(out, box.getX(), box.getY(), width, box.getHeight(), color);
        InstrumentViewPainter.fillArea(out, box.getRight() - width, box.getY(), width, box.getHeight(), color);
    }

    /**
    A text from its left side, centered on a height, without its last letters when it is wider than its place
    */
    protected static addText(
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

    protected static addCenteredText(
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

    protected static mix(first: ColorRgb, second: ColorRgb, part: number): ColorRgb {
        return new ColorRgb(
            first.r() + (second.r() - first.r()) * part,
            first.g() + (second.g() - first.g()) * part,
            first.b() + (second.b() - first.b()) * part,
        );
    }

    protected static isHovered(view: InstrumentView, kind: InstrumentViewPartKind, index: number): boolean {
        return view.getHovered().getKind() === kind && view.getHovered().getIndex() === index;
    }

    private static paintButton(
        out: Gizmo2DDrawList,
        view: InstrumentView,
        kind: InstrumentViewPartKind,
        text: string,
        active: boolean,
    ): void {
        const box = view.getButtonBox(kind);
        InstrumentViewPainter.fill(
            out,
            box,
            active
                ? InstrumentViewPainter.ACTIVE
                : InstrumentViewPainter.isHovered(view, kind, -1)
                  ? InstrumentViewPainter.HOVERED_BUTTON
                  : InstrumentViewPainter.BUTTON,
        );
        InstrumentViewPainter.addCenteredText(
            out,
            text,
            box,
            active ? InstrumentViewPainter.DARK_TEXT : InstrumentViewPainter.TEXT,
            InstrumentViewPainter.FONT_SIZE,
        );
    }

    /**
    A line of the diagram: a name and what it is
    */
    protected static paintField(
        out: Gizmo2DDrawList,
        box: PianoRollBox,
        name: string,
        text: string,
        selected: boolean,
        pointed: boolean,
        measurer: InputGizmo2DPainter.TextMeasurer,
    ): void {
        if (pointed) {
            InstrumentViewPainter.fill(out, box, InstrumentViewPainter.HOVERED_BUTTON);
        }
        const middle = box.getY() + 0.5 * box.getHeight();
        const nameWidth = name === "" ? 0.0 : Math.min(0.5 * box.getWidth(), 88.0);
        InstrumentViewPainter.addText(
            out,
            name,
            box.getX() + 4.0,
            middle,
            nameWidth - 4.0,
            InstrumentViewPainter.DIM_TEXT,
            InstrumentViewPainter.SMALL_FONT_SIZE,
            measurer,
        );
        InstrumentViewPainter.addText(
            out,
            text,
            box.getX() + 4.0 + nameWidth,
            middle,
            box.getWidth() - nameWidth - 8.0,
            InstrumentViewPainter.TEXT,
            InstrumentViewPainter.SMALL_FONT_SIZE,
            measurer,
        );
        if (selected) {
            InstrumentViewPainter.frame(out, box, 1.0, InstrumentViewPainter.WHITE);
        }
    }

    //= The instruments ========================================================

    private static paintInstrumentBar(
        out: Gizmo2DDrawList,
        view: InstrumentView,
        measurer: InputGizmo2DPainter.TextMeasurer,
    ): void {
        InstrumentViewPainter.fillArea(
            out,
            0.0,
            0.0,
            view.getWidth(),
            InstrumentView.BAR_HEIGHT,
            InstrumentViewPainter.PANEL,
        );
        InstrumentViewPainter.paintButton(out, view, InstrumentViewPartKind.PROGRAMS, "Programs", !view.isPercussion());
        InstrumentViewPainter.paintButton(
            out,
            view,
            InstrumentViewPartKind.PERCUSSIONS,
            "Percussion",
            view.isPercussion(),
        );
        InstrumentViewPainter.paintButton(out, view, InstrumentViewPartKind.PREVIOUS, "<", false);
        InstrumentViewPainter.paintButton(out, view, InstrumentViewPartKind.NEXT, ">", false);
        for (let i = 0; i < view.getTabCount(); i++) {
            const box = view.getTabBox(i);
            const active = view.getTab() === i;
            const played = view.isTabPlayed(i);
            InstrumentViewPainter.fill(
                out,
                box,
                active
                    ? InstrumentViewPainter.ACTIVE
                    : InstrumentViewPainter.isHovered(view, InstrumentViewPartKind.TAB, i)
                      ? InstrumentViewPainter.HOVERED_BUTTON
                      : played
                        ? InstrumentViewPainter.BUTTON
                        : InstrumentViewPainter.EMPTY_BUTTON,
            );
            InstrumentViewPainter.addCenteredText(
                out,
                view.getTabText(i),
                box,
                active
                    ? InstrumentViewPainter.DARK_TEXT
                    : played
                      ? InstrumentViewPainter.TEXT
                      : InstrumentViewPainter.FAINT_TEXT,
                InstrumentViewPainter.FONT_SIZE,
            );
        }
        const left = view.getButtonBox(InstrumentViewPartKind.NEXT).getRight() + 2.0 * InstrumentView.GAP;
        InstrumentViewPainter.addText(
            out,
            view.getInstrumentTitle(),
            left,
            0.5 * InstrumentView.BAR_HEIGHT,
            view.getTabBox(0).getX() - left - InstrumentView.GAP,
            InstrumentViewPainter.TEXT,
            InstrumentViewPainter.FONT_SIZE,
            measurer,
        );
    }

    private static paintList(
        out: Gizmo2DDrawList,
        view: InstrumentView,
        measurer: InputGizmo2DPainter.TextMeasurer,
    ): void {
        const list = view.getListBox();
        InstrumentViewPainter.fill(out, list, InstrumentViewPainter.PANEL);
        for (let i = view.getFirstRow(); i < view.getListSize(); i++) {
            const index = view.getListStart() + i;
            const row = view.getRowBox(index);
            if (row.getBottom() > list.getBottom()) {
                break;
            }
            const shown = index === view.getInstrumentIndex();
            if (shown || InstrumentViewPainter.isHovered(view, InstrumentViewPartKind.INSTRUMENT, index)) {
                InstrumentViewPainter.fill(
                    out,
                    row,
                    shown ? InstrumentViewPainter.ACTIVE : InstrumentViewPainter.HOVERED_BUTTON,
                );
            }
            InstrumentViewPainter.addText(
                out,
                view.getInstrumentText(index),
                row.getX() + InstrumentView.GAP,
                row.getY() + 0.5 * row.getHeight(),
                row.getWidth() - 2.0 * InstrumentView.GAP,
                shown ? InstrumentViewPainter.DARK_TEXT : InstrumentViewPainter.TEXT,
                InstrumentViewPainter.FONT_SIZE,
                measurer,
            );
        }
        InstrumentViewPainter.fill(out, view.getListScrollBox(), InstrumentViewPainter.EMPTY_BUTTON);
        const thumb = view.getListThumbBox();
        InstrumentViewPainter.fillArea(
            out,
            thumb.getX() + 2.0,
            thumb.getY() + 1.0,
            thumb.getWidth() - 4.0,
            thumb.getHeight() - 2.0,
            InstrumentViewPainter.isHovered(view, InstrumentViewPartKind.LIST_SCROLL, -1)
                ? InstrumentViewPainter.DIM_TEXT
                : InstrumentViewPainter.FAINT_TEXT,
        );
    }

    //= The piano ==============================================================

    private static paintPianoBar(
        out: Gizmo2DDrawList,
        view: InstrumentView,
        measurer: InputGizmo2DPainter.TextMeasurer,
    ): void {
        const top = view.getMiddle();
        const middle = top + 0.5 * InstrumentView.BAR_HEIGHT;
        InstrumentViewPainter.fillArea(
            out,
            0.0,
            top,
            view.getWidth(),
            InstrumentView.BAR_HEIGHT,
            InstrumentViewPainter.PANEL,
        );
        InstrumentViewPainter.fillArea(out, 0.0, top, view.getWidth(), 1.0, InstrumentViewPainter.PANEL_LINE);
        InstrumentViewPainter.paintButton(out, view, InstrumentViewPartKind.OCTAVE_DOWN, "<", false);
        InstrumentViewPainter.paintButton(out, view, InstrumentViewPartKind.OCTAVE_UP, ">", false);
        const left = view.getButtonBox(InstrumentViewPartKind.OCTAVE_UP).getRight() + InstrumentView.GAP;
        InstrumentViewPainter.addText(
            out,
            "Z plays " + GeneralMidi.getNoteName(view.getTypingOctave()),
            left,
            middle,
            80.0,
            InstrumentViewPainter.TEXT,
            InstrumentViewPainter.FONT_SIZE,
            measurer,
        );
        InstrumentViewPainter.addText(
            out,
            view.describe(),
            left + 86.0,
            middle,
            view.getWidth() - left - 86.0 - InstrumentView.GAP,
            InstrumentViewPainter.DIM_TEXT,
            InstrumentViewPainter.FONT_SIZE,
            measurer,
        );
    }

    /**
    The wave of what is heard, between two crossings of zero that keep it still
    */
    private static paintSound(out: Gizmo2DDrawList, view: InstrumentView): void {
        const box = view.getSoundBox();
        if (
            box.getHeight() < InstrumentViewPainter.SMALLEST_PLOT ||
            box.getWidth() < InstrumentViewPainter.SMALLEST_PLOT
        ) {
            return;
        }
        const middle = box.getY() + 0.5 * box.getHeight();
        InstrumentViewPainter.fillArea(out, box.getX(), middle, box.getWidth(), 1.0, InstrumentViewPainter.PANEL_LINE);
        /// BORROW: result of `InstrumentView.getWave`; valid in this function
        const waveRef = view.getWave();
        const first = view.getFirstShownSample();
        const scale = (0.5 * box.getHeight() - 2.0) / InstrumentViewPainter.FULL_SAMPLE;
        let lastX = 0.0;
        let lastY = 0.0;
        for (let i = 0; i < InstrumentView.SHOWN_SAMPLES; i++) {
            const sample = Math.max(
                -InstrumentViewPainter.FULL_SAMPLE,
                Math.min(InstrumentViewPainter.FULL_SAMPLE, waveRef[first + i]!),
            );
            const x = box.getX() + (box.getWidth() * i) / (InstrumentView.SHOWN_SAMPLES - 1);
            const y = middle - sample * scale;
            if (i > 0) {
                out.addOverlayLine(lastX, lastY, x, y, InstrumentViewPainter.SOUND, 1.5);
            }
            lastX = x;
            lastY = y;
        }
    }

    private static paintPiano(out: Gizmo2DDrawList, view: InstrumentView): void {
        const keyboard = view.getKeyboard();
        if (
            keyboard.getBox().getHeight() < InstrumentViewPainter.SMALLEST_PLOT ||
            keyboard.getBox().getWidth() < InstrumentViewPainter.SMALLEST_PLOT
        ) {
            return;
        }
        for (let pass = 0; pass < 2; pass++) {
            for (let key = keyboard.getFirstKey(); key <= keyboard.getLastKey(); key++) {
                if (GeneralMidi.isBlackKey(key) === (pass === 1)) {
                    InstrumentViewPainter.paintKey(out, view, key, keyboard.getKeyBox(key));
                }
            }
        }
    }

    private static paintKey(out: Gizmo2DDrawList, view: InstrumentView, key: number, box: PianoRollBox): void {
        const black = GeneralMidi.isBlackKey(key);
        let color = black ? InstrumentViewPainter.BLACK_KEY : InstrumentViewPainter.WHITE_KEY;
        if (!view.hasSound(key)) {
            color = InstrumentViewPainter.mix(color, InstrumentViewPainter.FAINT_TEXT, 0.7);
        } else if (view.isSounding(key)) {
            color = InstrumentViewPainter.SOUND;
        } else if (view.isPercussion() && key === view.getPercussionKey()) {
            color = InstrumentViewPainter.ACTIVE;
        } else if (InstrumentViewPainter.isHovered(view, InstrumentViewPartKind.KEY, key)) {
            color = InstrumentViewPainter.mix(color, InstrumentViewPainter.ACTIVE, 0.35);
        }
        InstrumentViewPainter.fill(out, box, color);
        if (!black) {
            InstrumentViewPainter.fillArea(
                out,
                box.getRight() - 1.0,
                box.getY(),
                1.0,
                box.getHeight(),
                InstrumentViewPainter.FAINT_TEXT,
            );
        }
        const letter = view.getTypingLetter(key);
        if (letter !== "" && box.getHeight() > 40.0 && box.getWidth() >= 8.0) {
            InstrumentViewPainter.addCenteredText(
                out,
                letter,
                new PianoRollBox(box.getX(), box.getBottom() - 30.0, box.getWidth(), 12.0),
                view.isSounding(key) || !black ? InstrumentViewPainter.DARK_TEXT : InstrumentViewPainter.DIM_TEXT,
                InstrumentViewPainter.SMALL_FONT_SIZE,
            );
        }
        if (key % 12 === 0 && box.getHeight() > 24.0) {
            InstrumentViewPainter.addCenteredText(
                out,
                GeneralMidi.getNoteName(key),
                new PianoRollBox(box.getX(), box.getBottom() - 15.0, box.getWidth(), 12.0),
                InstrumentViewPainter.DARK_TEXT,
                InstrumentViewPainter.SMALL_FONT_SIZE,
            );
        }
    }
}
