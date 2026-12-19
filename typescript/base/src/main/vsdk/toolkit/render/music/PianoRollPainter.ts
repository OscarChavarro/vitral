import { ColorRgb } from "../../common/color/ColorRgb.js";
import { GeneralMidi } from "../../media/music/GeneralMidi.js";
import { Gizmo2DDrawList } from "../gizmo/Gizmo2DDrawList.js";
import type { InputGizmo2DPainter } from "../gizmo/InputGizmo2DPainter.js";
import { MediaPlayerBar } from "../../gui/media/MediaPlayerBar.js";
import { PianoRoll } from "../../gui/music/pianoroll/PianoRoll.js";
import { PianoRollBox } from "../../gui/music/pianoroll/PianoRollBox.js";
import type { PianoRollNote } from "../../gui/music/pianoroll/PianoRollNote.js";
import { PianoRollPartKind } from "../../gui/music/pianoroll/PianoRollPartKind.js";
import { PianoRollTrack } from "../../gui/music/pianoroll/PianoRollTrack.js";

/**
Port of `vsdk.toolkit.render.music.PianoRollPainter`.

Draws a `PianoRoll` in a `Gizmo2DDrawList`, in pixels from the upper left
corner of the surface, for any backend that draws those lists: the notes in
the color of their track, paler the softer they are and darker when the track
is not heard, what is heard under a white line (no line in the vertical layout,
where it is what touches the piano), and over them the bars, the mixer, the
piano, the ruler and the scroll bars.
*/
export class PianoRollPainter {
    private static readonly FONT_SIZE = 12;
    private static readonly SMALL_FONT_SIZE = 10;
    private static readonly PIANO_WIDTH = PianoRoll.PIANO_WIDTH;

    /// The pixels between two marks of the ruler, at least
    private static readonly RULER_STEP = 64.0;
    /// The height of a key from which its name is drawn
    private static readonly NAMED_KEY_SIZE = 9.0;
    /// The size of a key from which the names of the notes are in the piano of the vertical layout
    private static readonly LETTERED_KEY_SIZE = 8.0;
    private static readonly POINTER_TEXT_HEIGHT = 20.0;
    private static readonly CHECK_SIZE = 14.0;

    private static readonly PANEL = new ColorRgb(0.16, 0.17, 0.2);
    private static readonly PANEL_LINE = new ColorRgb(0.28, 0.3, 0.35);
    private static readonly BUTTON = new ColorRgb(0.27, 0.29, 0.34);
    private static readonly HOVERED_BUTTON = new ColorRgb(0.36, 0.39, 0.46);
    private static readonly EMPTY_BUTTON = new ColorRgb(0.2, 0.21, 0.24);
    private static readonly ACTIVE = new ColorRgb(0.36, 0.78, 0.89);
    private static readonly MUTED = new ColorRgb(0.93, 0.47, 0.42);
    private static readonly SOLOED = new ColorRgb(0.96, 0.82, 0.36);
    private static readonly TEXT = new ColorRgb(0.9, 0.91, 0.93);
    private static readonly DIM_TEXT = new ColorRgb(0.62, 0.65, 0.7);
    private static readonly FAINT_TEXT = new ColorRgb(0.38, 0.4, 0.45);
    private static readonly DARK_TEXT = new ColorRgb(0.08, 0.09, 0.11);
    private static readonly WHITE_ROW = new ColorRgb(0.105, 0.11, 0.13);
    private static readonly BLACK_ROW = new ColorRgb(0.08, 0.085, 0.1);
    private static readonly GRID = new ColorRgb(0.17, 0.18, 0.21);
    private static readonly OCTAVE_LINE = new ColorRgb(0.22, 0.23, 0.27);
    private static readonly WHITE = new ColorRgb(1.0, 1.0, 1.0);
    private static readonly WHITE_KEY = new ColorRgb(0.92, 0.92, 0.9);
    private static readonly BLACK_KEY = new ColorRgb(0.12, 0.12, 0.13);
    private static readonly STEPS: Float64Array = new Float64Array([
        0.05, 0.1, 0.2, 0.5, 1.0, 2.0, 5.0, 10.0, 15.0, 30.0, 60.0, 120.0,
    ]);

    private constructor() {}

    /**
    @param measurer measures the texts as the backend draws them
    */
    public static paint(out: Gizmo2DDrawList, roll: PianoRoll, measurer: InputGizmo2DPainter.TextMeasurer): void {
        PianoRollPainter.paintRows(out, roll);
        PianoRollPainter.paintNotes(out, roll);
        PianoRollPainter.paintMarkers(out, roll);
        if (roll.isVertical()) {
            PianoRollPainter.paintUprightRuler(out, roll, measurer);
            PianoRollPainter.paintPiano(out, roll);
        } else {
            PianoRollPainter.paintPosition(out, roll);
            PianoRollPainter.paintRuler(out, roll);
            PianoRollPainter.paintKeys(out, roll, measurer);
        }
        PianoRollPainter.paintScrollBar(out, roll, PianoRollPartKind.TIME_SCROLL);
        PianoRollPainter.paintScrollBar(out, roll, PianoRollPartKind.KEY_SCROLL);
        PianoRollPainter.paintCorners(out, roll, measurer);
        PianoRollPainter.paintRollBar(out, roll, measurer);
        PianoRollPainter.paintMixer(out, roll, measurer);
        PianoRollPainter.paintTrackBar(out, roll, measurer);
        PianoRollPainter.paintPointerText(out, roll, measurer);
    }

    /**
    The places between the piano, the other events and the scroll bars, with the
    name of these events
    */
    private static paintCorners(
        out: Gizmo2DDrawList,
        roll: PianoRoll,
        measurer: InputGizmo2DPainter.TextMeasurer,
    ): void {
        const notes = roll.getNotesBox();
        PianoRollPainter.fillArea(
            out,
            0.0,
            notes.getBottom(),
            notes.getX(),
            roll.getHeight() - notes.getBottom(),
            PianoRollPainter.PANEL,
        );
        if (!roll.isVertical()) {
            PianoRollPainter.addText(
                out,
                "events",
                PianoRoll.GAP,
                notes.getBottom() + 0.5 * PianoRoll.MARKERS_HEIGHT,
                PianoRollPainter.DIM_TEXT,
                PianoRollPainter.SMALL_FONT_SIZE,
                measurer,
            );
            return;
        }
        const corner = new PianoRollBox(
            notes.getRight(),
            notes.getBottom(),
            roll.getWidth() - notes.getRight(),
            roll.getHeight() - notes.getBottom(),
        );
        PianoRollPainter.fill(out, corner, PianoRollPainter.PANEL);
        PianoRollPainter.addCenteredText(
            out,
            "events",
            new PianoRollBox(corner.getX(), corner.getY() + 4.0, corner.getWidth(), 12.0),
            PianoRollPainter.DIM_TEXT,
            PianoRollPainter.SMALL_FONT_SIZE,
        );
    }

    /**
    The name of the key under the pointer, in a box beside it that stays inside
    the surface
    */
    private static paintPointerText(
        out: Gizmo2DDrawList,
        roll: PianoRoll,
        measurer: InputGizmo2DPainter.TextMeasurer,
    ): void {
        const text = roll.getPointerText();
        if (text.length === 0) {
            return;
        }
        const width = measurer.getTextWidth(text, PianoRollPainter.FONT_SIZE) + 2.0 * PianoRoll.GAP;
        const left = Math.max(0.0, Math.min(roll.getWidth() - width, roll.getPointerX() + 10.0));
        const top = Math.max(0.0, roll.getPointerY() - PianoRollPainter.POINTER_TEXT_HEIGHT - 6.0);
        const box = new PianoRollBox(left, top, width, PianoRollPainter.POINTER_TEXT_HEIGHT);
        PianoRollPainter.fill(out, box, PianoRollPainter.DIM_TEXT);
        PianoRollPainter.fillArea(
            out,
            left + 1.0,
            top + 1.0,
            width - 2.0,
            PianoRollPainter.POINTER_TEXT_HEIGHT - 2.0,
            PianoRollPainter.PANEL,
        );
        PianoRollPainter.addCenteredText(out, text, box, PianoRollPainter.TEXT, PianoRollPainter.FONT_SIZE);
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
        PianoRollPainter.fill(out, new PianoRollBox(x, y, width, height), color);
    }

    /**
    A text from its left side, centered on a height
    */
    private static addText(
        out: Gizmo2DDrawList,
        text: string,
        left: number,
        middle: number,
        color: ColorRgb,
        fontSize: number,
        measurer: InputGizmo2DPainter.TextMeasurer,
    ): void {
        out.addOverlayLabel(
            left + 0.5 * measurer.getTextWidth(text, fontSize),
            middle,
            text,
            color,
            fontSize,
            Gizmo2DDrawList.Alignment.CENTER,
        );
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

    /**
    A text without its last letters, when it is wider than a place
    */
    private static cut(
        text: string,
        width: number,
        fontSize: number,
        measurer: InputGizmo2DPainter.TextMeasurer,
    ): string {
        if (measurer.getTextWidth(text, fontSize) <= width) {
            return text;
        }
        let length = text.length;
        while (length > 0 && measurer.getTextWidth(text.substring(0, length) + "...", fontSize) > width) {
            length--;
        }
        return length === 0 ? "" : text.substring(0, length) + "...";
    }

    private static mix(first: ColorRgb, second: ColorRgb, part: number): ColorRgb {
        return new ColorRgb(
            first.r() + (second.r() - first.r()) * part,
            first.g() + (second.g() - first.g()) * part,
            first.b() + (second.b() - first.b()) * part,
        );
    }

    private static isHovered(roll: PianoRoll, kind: PianoRollPartKind, track: number): boolean {
        return roll.getHovered().getKind() === kind && roll.getHovered().getTrack() === track;
    }

    private static paintButton(
        out: Gizmo2DDrawList,
        roll: PianoRoll,
        kind: PianoRollPartKind,
        text: string,
        active: boolean,
    ): void {
        const box = roll.getBox(kind, -1);
        PianoRollPainter.fill(
            out,
            box,
            active
                ? PianoRollPainter.ACTIVE
                : PianoRollPainter.isHovered(roll, kind, -1)
                  ? PianoRollPainter.HOVERED_BUTTON
                  : PianoRollPainter.BUTTON,
        );
        PianoRollPainter.addCenteredText(
            out,
            text,
            box,
            active ? PianoRollPainter.DARK_TEXT : PianoRollPainter.TEXT,
            PianoRollPainter.FONT_SIZE,
        );
    }

    //= The roll ===============================================================
    private static paintRows(out: Gizmo2DDrawList, roll: PianoRoll): void {
        const area = roll.getNotesBox();
        PianoRollPainter.fill(out, area, PianoRollPainter.WHITE_ROW);
        for (let key = roll.getLowestKey(); key <= roll.getHighestKey(); key++) {
            const row = roll.getKeyBox(key, area);
            if (GeneralMidi.isBlackKey(key)) {
                PianoRollPainter.fill(out, row.clipTo(area), PianoRollPainter.BLACK_ROW);
            }
            if (key % 12 === 0) {
                // Between each C and the key under it
                PianoRollPainter.fill(
                    out,
                    (roll.isVertical()
                        ? new PianoRollBox(row.getX(), row.getY(), 1.0, row.getHeight())
                        : new PianoRollBox(row.getX(), row.getBottom() - 1.0, row.getWidth(), 1.0)
                    ).clipTo(area),
                    PianoRollPainter.OCTAVE_LINE,
                );
            }
        }
        const step = PianoRollPainter.getRulerStep(roll);
        for (let i = Math.ceil(roll.getFirstSecond() / step); i * step < PianoRollPainter.getLastSecond(roll); i++) {
            PianoRollPainter.fill(out, roll.getTimeBox(i * step, 1.0, area).clipTo(area), PianoRollPainter.GRID);
        }
    }

    private static getLastSecond(roll: PianoRoll): number {
        return roll.getFirstSecond() + roll.getTimeSpan();
    }

    private static getRulerStep(roll: PianoRoll): number {
        for (let i = 0; i < PianoRollPainter.STEPS.length; i++) {
            if (PianoRollPainter.STEPS[i]! * roll.getSecondSize() >= PianoRollPainter.RULER_STEP) {
                return PianoRollPainter.STEPS[i]!;
            }
        }
        return 2.0 * PianoRollPainter.STEPS[PianoRollPainter.STEPS.length - 1]!;
    }

    private static isHeard(roll: PianoRoll, note: PianoRollNote): boolean {
        return roll.isPlaying() && note.getStart() <= roll.getPosition() && roll.getPosition() < note.getEnd();
    }

    private static paintNotes(out: Gizmo2DDrawList, roll: PianoRoll): void {
        const area = roll.getNotesBox();
        for (let i = 0; i < roll.getTrackCount(); i++) {
            const track = roll.getTrack(i);
            if (!track.isVisible()) {
                continue;
            }
            const strength = roll.isAudible(i) ? 1.0 : 0.35;
            for (let k = 0; k < track.getNoteCount(); k++) {
                const note = track.getNote(k);
                if (note.getStart() >= PianoRollPainter.getLastSecond(roll)) {
                    break;
                }
                const whole = roll.getNoteBox(note);
                const box = whole.clipTo(area);
                if (box.getWidth() <= 0.0 || box.getHeight() <= 0.0) {
                    continue;
                }
                const part = strength * (0.5 + (0.5 * note.getVelocity()) / 127.0);
                let color = PianoRollPainter.mix(PianoRollPainter.WHITE_ROW, track.getColor(), part);
                if (PianoRollPainter.isHeard(roll, note) && roll.isAudible(i)) {
                    color = PianoRollPainter.mix(color, PianoRollPainter.WHITE, 0.6);
                }
                const marked =
                    note.getEvent() === roll.getSelectedEvent() ||
                    (PianoRollPainter.isHovered(roll, PianoRollPartKind.NOTE, i) &&
                        roll.getHovered().getElement() === k);
                if (marked) {
                    PianoRollPainter.fill(
                        out,
                        new PianoRollBox(
                            whole.getX() - 2.0,
                            whole.getY() - 2.0,
                            whole.getWidth() + 4.0,
                            whole.getHeight() + 4.0,
                        ).clipTo(area),
                        PianoRollPainter.WHITE,
                    );
                }
                PianoRollPainter.fill(out, PianoRollPainter.getNoteBody(roll, whole).clipTo(area), color);
            }
        }
    }

    /**
    The rectangle of a note without the line of the background that tells it apart
    from the next one that touches it, and from the ones of the keys beside it
    */
    private static getNoteBody(roll: PianoRoll, whole: PianoRollBox): PianoRollBox {
        if (roll.isVertical()) {
            const gap = whole.getHeight() > 4.0 ? 1.0 : 0.0;
            return new PianoRollBox(
                whole.getX() + 0.5,
                whole.getY() + gap,
                whole.getWidth() - (whole.getWidth() > 4.0 ? 1.0 : 0.0),
                whole.getHeight() - gap,
            );
        }
        return new PianoRollBox(
            whole.getX(),
            whole.getY() + 0.5,
            whole.getWidth() - (whole.getWidth() > 4.0 ? 1.0 : 0.0),
            whole.getHeight() - (whole.getHeight() > 4.0 ? 1.0 : 0.0),
        );
    }

    private static paintPosition(out: Gizmo2DDrawList, roll: PianoRoll): void {
        const area = roll.getNotesBox();
        PianoRollPainter.fill(
            out,
            new PianoRollBox(roll.getPlaceOf(roll.getPosition()) - 0.75, area.getY(), 1.5, area.getHeight()).clipTo(
                area,
            ),
            PianoRollPainter.WHITE,
        );
    }

    private static paintMarkers(out: Gizmo2DDrawList, roll: PianoRoll): void {
        const area = roll.getBox(PianoRollPartKind.MARKERS, -1);
        PianoRollPainter.fill(out, area, PianoRollPainter.BLACK_ROW);
        PianoRollPainter.fillArea(
            out,
            area.getX(),
            area.getY(),
            roll.isVertical() ? 1.0 : area.getWidth(),
            roll.isVertical() ? area.getHeight() : 1.0,
            PianoRollPainter.PANEL_LINE,
        );
        for (let i = 0; i < roll.getTrackCount(); i++) {
            const track = roll.getTrack(i);
            if (!track.isVisible()) {
                continue;
            }
            for (let k = 0; k < track.getMarkerCount(); k++) {
                if (track.getMarker(k).getTime() > PianoRollPainter.getLastSecond(roll)) {
                    break;
                }
                const place = roll.getPlaceOf(track.getMarker(k).getTime());
                const marked =
                    track.getMarker(k).getEvent() === roll.getSelectedEvent() ||
                    (PianoRollPainter.isHovered(roll, PianoRollPartKind.MARKER, i) &&
                        roll.getHovered().getElement() === k);
                const half = marked ? 2.5 : 1.0;
                const mark = roll.isVertical()
                    ? new PianoRollBox(area.getX() + 4.0, place - half, area.getWidth() - 7.0, 2.0 * half)
                    : new PianoRollBox(place - half, area.getY() + 4.0, 2.0 * half, area.getHeight() - 7.0);
                PianoRollPainter.fill(out, mark.clipTo(area), marked ? PianoRollPainter.WHITE : track.getColor());
            }
        }
    }

    private static paintRuler(out: Gizmo2DDrawList, roll: PianoRoll): void {
        const box = roll.getBox(PianoRollPartKind.RULER, -1);
        PianoRollPainter.fillArea(out, 0.0, box.getY(), roll.getWidth(), box.getHeight(), PianoRollPainter.PANEL);
        const step = PianoRollPainter.getRulerStep(roll);
        for (let i = Math.ceil(roll.getFirstSecond() / step); i * step < PianoRollPainter.getLastSecond(roll); i++) {
            const x = roll.getPlaceOf(i * step);
            PianoRollPainter.fillArea(out, x, box.getBottom() - 6.0, 1.0, 6.0, PianoRollPainter.DIM_TEXT);
            // A text that the right side would cut is left out
            if (x + 40.0 < roll.getWidth()) {
                out.addOverlayLabel(
                    x + 3.0,
                    box.getBottom() - 4.0,
                    PianoRollPainter.getRulerText(i * step, step),
                    PianoRollPainter.DIM_TEXT,
                    PianoRollPainter.SMALL_FONT_SIZE,
                    Gizmo2DDrawList.Alignment.LOWER_LEFT,
                );
            }
        }
        const x = roll.getPlaceOf(roll.getPosition());
        if (x >= box.getX() - 1.0 && x <= box.getRight()) {
            out.addOverlayPolygon(
                [x - 5.0, x + 5.0, x],
                [box.getBottom() - 8.0, box.getBottom() - 8.0, box.getBottom()],
                PianoRollPainter.WHITE,
            );
        }
    }

    /**
    The ruler at the left of the notes that fall
    */
    private static paintUprightRuler(
        out: Gizmo2DDrawList,
        roll: PianoRoll,
        measurer: InputGizmo2DPainter.TextMeasurer,
    ): void {
        const box = roll.getBox(PianoRollPartKind.RULER, -1);
        PianoRollPainter.fill(out, box, PianoRollPainter.PANEL);
        const step = PianoRollPainter.getRulerStep(roll);
        for (let i = Math.ceil(roll.getFirstSecond() / step); i * step < PianoRollPainter.getLastSecond(roll); i++) {
            const y = roll.getPlaceOf(i * step);
            PianoRollPainter.fill(
                out,
                new PianoRollBox(box.getRight() - 6.0, y - 1.0, 6.0, 1.0).clipTo(box),
                PianoRollPainter.DIM_TEXT,
            );
            // A text that the sides would cut is left out
            if (y > box.getY() + 6.0 && y < box.getBottom() - 4.0) {
                const text = PianoRollPainter.getRulerText(i * step, step);
                PianoRollPainter.addText(
                    out,
                    text,
                    box.getRight() - 9.0 - measurer.getTextWidth(text, PianoRollPainter.SMALL_FONT_SIZE),
                    y,
                    PianoRollPainter.DIM_TEXT,
                    PianoRollPainter.SMALL_FONT_SIZE,
                    measurer,
                );
            }
        }
    }

    private static getRulerText(second: number, step: number): string {
        const text = MediaPlayerBar.formatTime(second);
        return step < 1.0 ? text : text.substring(0, text.length - 3);
    }

    /**
    The piano, with the name of each C, and the names that the percussion gives to
    the keys; the keys that are heard have the color of their track
    */
    private static paintKeys(out: Gizmo2DDrawList, roll: PianoRoll, measurer: InputGizmo2DPainter.TextMeasurer): void {
        const area = roll.getBox(PianoRollPartKind.KEYS, -1);
        const piano = area.getRight() - PianoRollPainter.PIANO_WIDTH;
        PianoRollPainter.fill(out, area, PianoRollPainter.PANEL);
        PianoRollPainter.fillArea(
            out,
            piano,
            area.getY(),
            PianoRollPainter.PIANO_WIDTH,
            area.getHeight(),
            PianoRollPainter.WHITE_KEY,
        );
        const keys = new PianoRollBox(piano, area.getY(), PianoRollPainter.PIANO_WIDTH, area.getHeight());
        for (let key = roll.getLowestKey(); key <= roll.getHighestKey(); key++) {
            const row = roll.getKeyBox(key, keys);
            const black = GeneralMidi.isBlackKey(key);
            const track = PianoRollPainter.findTrackHeard(roll, key);
            if (black || track >= 0) {
                PianoRollPainter.fill(
                    out,
                    new PianoRollBox(
                        row.getX(),
                        row.getY(),
                        black ? 0.6 * PianoRollPainter.PIANO_WIDTH : PianoRollPainter.PIANO_WIDTH,
                        row.getHeight(),
                    ).clipTo(area),
                    track >= 0 ? roll.getTrack(track).getColor() : PianoRollPainter.BLACK_KEY,
                );
            } else {
                PianoRollPainter.fill(
                    out,
                    new PianoRollBox(piano, row.getBottom() - 0.5, PianoRollPainter.PIANO_WIDTH, 0.5).clipTo(area),
                    PianoRollPainter.DIM_TEXT,
                );
            }
            const middle = row.getY() + 0.5 * row.getHeight();
            if (middle < area.getY() + 5.0 || middle > area.getBottom() - 5.0) {
                continue;
            }
            if (key % 12 === 0) {
                const name = GeneralMidi.getNoteName(key);
                PianoRollPainter.addText(
                    out,
                    name,
                    area.getRight() - 3.0 - measurer.getTextWidth(name, PianoRollPainter.SMALL_FONT_SIZE),
                    middle,
                    PianoRollPainter.DARK_TEXT,
                    PianoRollPainter.SMALL_FONT_SIZE,
                    measurer,
                );
            }
            if (piano > 0.0 && roll.getKeySize() >= PianoRollPainter.NAMED_KEY_SIZE) {
                PianoRollPainter.addText(
                    out,
                    PianoRollPainter.cut(
                        roll.getOwnKeyName(key),
                        piano - 6.0,
                        PianoRollPainter.SMALL_FONT_SIZE,
                        measurer,
                    ),
                    4.0,
                    middle,
                    PianoRollPainter.DIM_TEXT,
                    PianoRollPainter.SMALL_FONT_SIZE,
                    measurer,
                );
            }
        }
    }

    /**
    The piano under the notes that fall, with the name of each C; the keys that are
    heard have the color of their track, and the one under the pointer is lighter
    or darker
    */
    private static paintPiano(out: Gizmo2DDrawList, roll: PianoRoll): void {
        const area = roll.getBox(PianoRollPartKind.KEYS, -1);
        const highest = Math.min(PianoRoll.KEY_COUNT - 1, roll.getHighestKey() + 1);
        PianoRollPainter.fill(out, area, PianoRollPainter.PANEL);
        for (let pass = 0; pass < 2; pass++) {
            for (let key = Math.max(0, roll.getLowestKey() - 1); key <= highest; key++) {
                if (GeneralMidi.isBlackKey(key) === (pass === 1)) {
                    PianoRollPainter.paintPianoKey(out, roll, key, area);
                }
            }
        }
        PianoRollPainter.fillArea(out, area.getX(), area.getY(), area.getWidth(), 1.0, PianoRollPainter.PANEL_LINE);
    }

    private static paintPianoKey(out: Gizmo2DDrawList, roll: PianoRoll, key: number, area: PianoRollBox): void {
        const box = roll.getPianoKeyBox(key);
        const black = GeneralMidi.isBlackKey(key);
        const track = PianoRollPainter.findTrackHeard(roll, key);
        let color = black ? PianoRollPainter.BLACK_KEY : PianoRollPainter.WHITE_KEY;
        if (track >= 0) {
            color = roll.getTrack(track).getColor();
        } else if (
            PianoRollPainter.isHovered(roll, PianoRollPartKind.KEYS, -1) &&
            roll.getHovered().getElement() === key
        ) {
            color = PianoRollPainter.mix(color, PianoRollPainter.ACTIVE, 0.35);
        }
        PianoRollPainter.fill(out, box.clipTo(area), color);
        if (black) {
            return;
        }
        PianoRollPainter.fill(
            out,
            new PianoRollBox(box.getRight() - 1.0, box.getY(), 1.0, box.getHeight()).clipTo(area),
            PianoRollPainter.FAINT_TEXT,
        );
        if (
            key % 12 === 0 &&
            roll.getKeySize() >= PianoRollPainter.LETTERED_KEY_SIZE &&
            box.getX() >= area.getX() &&
            box.getRight() <= area.getRight()
        ) {
            PianoRollPainter.addCenteredText(
                out,
                GeneralMidi.getNoteName(key),
                new PianoRollBox(box.getX(), box.getBottom() - 15.0, box.getWidth(), 12.0),
                PianoRollPainter.DARK_TEXT,
                PianoRollPainter.SMALL_FONT_SIZE,
            );
        }
    }

    private static findTrackHeard(roll: PianoRoll, key: number): number {
        if (!roll.isPlaying()) {
            return -1;
        }
        for (let i = 0; i < roll.getTrackCount(); i++) {
            const track = roll.getTrack(i);
            if (!track.isVisible() || !roll.isAudible(i)) {
                continue;
            }
            for (let k = 0; k < track.getNoteCount() && track.getNote(k).getStart() <= roll.getPosition(); k++) {
                if (track.getNote(k).getKey() === key && PianoRollPainter.isHeard(roll, track.getNote(k))) {
                    return i;
                }
            }
        }
        return -1;
    }

    private static paintScrollBar(out: Gizmo2DDrawList, roll: PianoRoll, kind: PianoRollPartKind): void {
        PianoRollPainter.fill(out, roll.getBox(kind, -1), PianoRollPainter.EMPTY_BUTTON);
        const thumb = roll.getThumbBox(kind);
        PianoRollPainter.fillArea(
            out,
            thumb.getX() + 1.0,
            thumb.getY() + 2.0,
            thumb.getWidth() - 2.0,
            thumb.getHeight() - 4.0,
            PianoRollPainter.isHovered(roll, kind, -1) ? PianoRollPainter.DIM_TEXT : PianoRollPainter.FAINT_TEXT,
        );
    }

    /**
    The buttons that play and zoom, the time, and what is under the pointer
    */
    private static paintRollBar(
        out: Gizmo2DDrawList,
        roll: PianoRoll,
        measurer: InputGizmo2DPainter.TextMeasurer,
    ): void {
        const bar = roll.getRollBarBox();
        const middle = bar.getY() + 0.5 * PianoRoll.ROLL_BAR_HEIGHT;
        PianoRollPainter.fill(out, bar, PianoRollPainter.PANEL);
        PianoRollPainter.fillArea(out, 0.0, bar.getY(), bar.getWidth(), 1.0, PianoRollPainter.PANEL_LINE);
        PianoRollPainter.paintButton(out, roll, PianoRollPartKind.PLAY, "", roll.isPlaying());
        PianoRollPainter.paintPlaySign(out, roll);
        PianoRollPainter.paintButton(out, roll, PianoRollPartKind.STOP, "", false);
        const stop = roll.getBox(PianoRollPartKind.STOP, -1);
        PianoRollPainter.fillArea(
            out,
            stop.getX() + 0.5 * stop.getWidth() - 5.0,
            middle - 5.0,
            10.0,
            10.0,
            PianoRollPainter.TEXT,
        );
        const time =
            MediaPlayerBar.formatTime(roll.getPosition()) + " / " + MediaPlayerBar.formatTime(roll.getDuration());
        PianoRollPainter.addText(
            out,
            time,
            86.0,
            middle,
            roll.isPaused() ? PianoRollPainter.SOLOED : PianoRollPainter.TEXT,
            PianoRollPainter.FONT_SIZE,
            measurer,
        );
        PianoRollPainter.addText(
            out,
            "time",
            222.0,
            middle,
            PianoRollPainter.DIM_TEXT,
            PianoRollPainter.SMALL_FONT_SIZE,
            measurer,
        );
        PianoRollPainter.paintButton(out, roll, PianoRollPartKind.TIME_ZOOM_OUT, "-", false);
        PianoRollPainter.paintButton(out, roll, PianoRollPartKind.TIME_ZOOM_IN, "+", false);
        PianoRollPainter.addText(
            out,
            "keys",
            318.0,
            middle,
            PianoRollPainter.DIM_TEXT,
            PianoRollPainter.SMALL_FONT_SIZE,
            measurer,
        );
        PianoRollPainter.paintButton(out, roll, PianoRollPartKind.KEY_ZOOM_OUT, "-", false);
        PianoRollPainter.paintButton(out, roll, PianoRollPartKind.KEY_ZOOM_IN, "+", false);
        PianoRollPainter.paintButton(out, roll, PianoRollPartKind.FIT, "Fit", false);
        if (roll.isVertical()) {
            // The notes that fall always follow the music
            PianoRollPainter.addCenteredText(
                out,
                "Follow",
                roll.getBox(PianoRollPartKind.FOLLOW, -1),
                PianoRollPainter.FAINT_TEXT,
                PianoRollPainter.FONT_SIZE,
            );
        } else {
            PianoRollPainter.paintButton(out, roll, PianoRollPartKind.FOLLOW, "Follow", roll.isFollowing());
        }
        const output = roll.getBox(PianoRollPartKind.OUTPUT, -1);
        if (output.getWidth() > 0.0) {
            PianoRollPainter.paintButton(
                out,
                roll,
                PianoRollPartKind.OUTPUT,
                PianoRollPainter.cut(
                    roll.getOutputName(),
                    output.getWidth() - 2.0 * PianoRoll.GAP,
                    PianoRollPainter.FONT_SIZE,
                    measurer,
                ),
                false,
            );
        }
        const left = output.getRight() + PianoRoll.GAP;
        PianoRollPainter.addText(
            out,
            PianoRollPainter.cut(
                roll.describe(roll.getHovered()),
                bar.getWidth() - left - PianoRoll.GAP,
                PianoRollPainter.FONT_SIZE,
                measurer,
            ),
            left,
            output.getY() + 0.5 * output.getHeight(),
            PianoRollPainter.TEXT,
            PianoRollPainter.FONT_SIZE,
            measurer,
        );
    }

    private static paintPlaySign(out: Gizmo2DDrawList, roll: PianoRoll): void {
        const box = roll.getBox(PianoRollPartKind.PLAY, -1);
        const x = box.getX() + 0.5 * box.getWidth();
        const y = box.getY() + 0.5 * box.getHeight();
        if (roll.isPlaying()) {
            PianoRollPainter.fillArea(out, x - 5.0, y - 6.0, 4.0, 12.0, PianoRollPainter.DARK_TEXT);
            PianoRollPainter.fillArea(out, x + 1.0, y - 6.0, 4.0, 12.0, PianoRollPainter.DARK_TEXT);
            return;
        }
        out.addOverlayPolygon([x - 5.0, x + 7.0, x - 5.0], [y - 7.0, y, y + 7.0], PianoRollPainter.TEXT);
    }

    //= The tracks =============================================================
    private static paintTrackBar(
        out: Gizmo2DDrawList,
        roll: PianoRoll,
        measurer: InputGizmo2DPainter.TextMeasurer,
    ): void {
        const bar = roll.getTrackPanelBox();
        PianoRollPainter.fill(out, bar, PianoRollPainter.PANEL);
        PianoRollPainter.paintButton(out, roll, PianoRollPartKind.SHOW_ALL, "All", false);
        PianoRollPainter.paintButton(out, roll, PianoRollPartKind.SHOW_NONE, "None", false);
        let right = 0.0;
        for (let i = 0; i < roll.getTrackCount(); i++) {
            const track = roll.getTrack(i);
            const box = roll.getBox(PianoRollPartKind.TRACK, i);
            const hovered = PianoRollPainter.isHovered(roll, PianoRollPartKind.TRACK, i);
            let color = hovered ? PianoRollPainter.HOVERED_BUTTON : PianoRollPainter.BUTTON;
            let text = PianoRollPainter.DIM_TEXT;
            if (track.isEmpty()) {
                color = PianoRollPainter.EMPTY_BUTTON;
                text = PianoRollPainter.FAINT_TEXT;
            } else if (track.isVisible()) {
                color = hovered
                    ? PianoRollPainter.mix(track.getColor(), PianoRollPainter.WHITE, 0.4)
                    : track.getColor();
                text = PianoRollPainter.DARK_TEXT;
            }
            PianoRollPainter.fill(out, box, color);
            if (!track.isEmpty() && !track.isVisible()) {
                PianoRollPainter.fillArea(
                    out,
                    box.getX(),
                    box.getBottom() - 3.0,
                    box.getWidth(),
                    3.0,
                    track.getColor(),
                );
            }
            PianoRollPainter.addCenteredText(out, String(track.getNumber()), box, text, PianoRollPainter.FONT_SIZE);
            right = box.getRight();
        }
        const layout = roll.getBox(PianoRollPartKind.VERTICAL_LAYOUT, -1);
        const left = right + 2.0 * PianoRoll.GAP;
        PianoRollPainter.addText(
            out,
            PianoRollPainter.cut(
                roll.getTitle(),
                layout.getX() - left - PianoRoll.GAP,
                PianoRollPainter.FONT_SIZE,
                measurer,
            ),
            left,
            0.5 * bar.getHeight(),
            PianoRollPainter.TEXT,
            PianoRollPainter.FONT_SIZE,
            measurer,
        );
        PianoRollPainter.paintLayoutCheck(out, roll, layout, measurer);
    }

    /**
    The check box of the vertical layout, after its name when there is place for it
    */
    private static paintLayoutCheck(
        out: Gizmo2DDrawList,
        roll: PianoRoll,
        box: PianoRollBox,
        measurer: InputGizmo2DPainter.TextMeasurer,
    ): void {
        const left = box.getRight() - PianoRollPainter.CHECK_SIZE - 5.0;
        const top = box.getY() + 0.5 * (box.getHeight() - PianoRollPainter.CHECK_SIZE);
        const hovered = PianoRollPainter.isHovered(roll, PianoRollPartKind.VERTICAL_LAYOUT, -1);
        PianoRollPainter.fill(out, box, PianoRollPainter.PANEL);
        if (box.getWidth() > 2.0 * box.getHeight()) {
            const name = "Vertical layout";
            PianoRollPainter.addText(
                out,
                name,
                left - PianoRoll.GAP - measurer.getTextWidth(name, PianoRollPainter.FONT_SIZE),
                box.getY() + 0.5 * box.getHeight(),
                hovered ? PianoRollPainter.WHITE : PianoRollPainter.TEXT,
                PianoRollPainter.FONT_SIZE,
                measurer,
            );
        }
        PianoRollPainter.fillArea(
            out,
            left,
            top,
            PianoRollPainter.CHECK_SIZE,
            PianoRollPainter.CHECK_SIZE,
            roll.isVertical() ? PianoRollPainter.ACTIVE : hovered ? PianoRollPainter.TEXT : PianoRollPainter.DIM_TEXT,
        );
        if (!roll.isVertical()) {
            PianoRollPainter.fillArea(
                out,
                left + 1.5,
                top + 1.5,
                PianoRollPainter.CHECK_SIZE - 3.0,
                PianoRollPainter.CHECK_SIZE - 3.0,
                PianoRollPainter.EMPTY_BUTTON,
            );
            return;
        }
        out.addOverlayLine(left + 3.0, top + 7.0, left + 6.0, top + 10.5, PianoRollPainter.DARK_TEXT, 2.0);
        out.addOverlayLine(left + 6.0, top + 10.5, left + 11.5, top + 3.5, PianoRollPainter.DARK_TEXT, 2.0);
    }

    private static paintMixer(out: Gizmo2DDrawList, roll: PianoRoll, measurer: InputGizmo2DPainter.TextMeasurer): void {
        const panel = roll.getMixerPanelBox();
        PianoRollPainter.fill(out, panel, PianoRollPainter.PANEL);
        for (let i = 0; i < roll.getTrackCount(); i++) {
            const strip = roll.getStripBox(i);
            if (strip.getWidth() > 0.0 && strip.getRight() > 0.0 && strip.getX() < roll.getWidth()) {
                PianoRollPainter.paintStrip(out, roll, i, strip, measurer);
            }
        }
        PianoRollPainter.fillArea(out, 0.0, panel.getY(), panel.getWidth(), 1.0, PianoRollPainter.PANEL_LINE);
        if (roll.getBox(PianoRollPartKind.MIXER_SCROLL, -1).getHeight() > 0.0) {
            PianoRollPainter.paintScrollBar(out, roll, PianoRollPartKind.MIXER_SCROLL);
        }
    }

    private static paintStrip(
        out: Gizmo2DDrawList,
        roll: PianoRoll,
        index: number,
        strip: PianoRollBox,
        measurer: InputGizmo2DPainter.TextMeasurer,
    ): void {
        const track = roll.getTrack(index);
        const mute = roll.getBox(PianoRollPartKind.MUTE, index);
        const number = new PianoRollBox(strip.getX() + PianoRoll.GAP, mute.getY(), 22.0, mute.getHeight());
        const audible = roll.isAudible(index);
        PianoRollPainter.fill(
            out,
            number,
            audible ? track.getColor() : PianoRollPainter.mix(PianoRollPainter.PANEL, track.getColor(), 0.35),
        );
        PianoRollPainter.addCenteredText(
            out,
            String(track.getNumber()),
            number,
            PianoRollPainter.DARK_TEXT,
            PianoRollPainter.FONT_SIZE,
        );
        PianoRollPainter.addText(
            out,
            PianoRollPainter.cut(
                track.getName(),
                mute.getX() - number.getRight() - 8.0,
                PianoRollPainter.FONT_SIZE,
                measurer,
            ),
            number.getRight() + 4.0,
            number.getY() + 0.5 * number.getHeight(),
            audible ? PianoRollPainter.TEXT : PianoRollPainter.DIM_TEXT,
            PianoRollPainter.FONT_SIZE,
            measurer,
        );
        PianoRollPainter.paintSwitch(
            out,
            roll,
            PianoRollPartKind.MUTE,
            index,
            "M",
            track.isMuted() ? PianoRollPainter.MUTED : null,
        );
        PianoRollPainter.paintSwitch(
            out,
            roll,
            PianoRollPartKind.SOLO,
            index,
            "S",
            track.isSoloed() ? PianoRollPainter.SOLOED : null,
        );
        const volume = track.getVolumeAt(roll.getPosition());
        const pan = track.getPanAt(roll.getPosition());
        PianoRollPainter.paintSlider(out, roll, PianoRollPartKind.VOLUME, index, volume, 0, measurer);
        PianoRollPainter.paintSlider(out, roll, PianoRollPartKind.PAN, index, pan, 64, measurer);
        PianoRollPainter.fillArea(
            out,
            strip.getRight() - 1.0,
            strip.getY() + 4.0,
            1.0,
            strip.getHeight() - 8.0,
            PianoRollPainter.PANEL_LINE,
        );
    }

    private static paintSwitch(
        out: Gizmo2DDrawList,
        roll: PianoRoll,
        kind: PianoRollPartKind,
        track: number,
        text: string,
        active: ColorRgb | null,
    ): void {
        const box = roll.getBox(kind, track);
        PianoRollPainter.fill(
            out,
            box,
            active !== null
                ? active
                : PianoRollPainter.isHovered(roll, kind, track)
                  ? PianoRollPainter.HOVERED_BUTTON
                  : PianoRollPainter.BUTTON,
        );
        PianoRollPainter.addCenteredText(
            out,
            text,
            box,
            active !== null ? PianoRollPainter.DARK_TEXT : PianoRollPainter.TEXT,
            PianoRollPainter.FONT_SIZE,
        );
    }

    /**
    A slider filled from its neutral value, and its value: in the color of the
    active things when the user set it, and it does not follow the music
    */
    private static paintSlider(
        out: Gizmo2DDrawList,
        roll: PianoRoll,
        kind: PianoRollPartKind,
        index: number,
        value: number,
        neutral: number,
        measurer: InputGizmo2DPainter.TextMeasurer,
    ): void {
        const track = roll.getTrack(index);
        const box = roll.getBox(kind, index);
        const middle = box.getY() + 0.5 * box.getHeight();
        const from = box.getX() + (box.getWidth() * neutral) / 127.0;
        const to = box.getX() + (box.getWidth() * value) / 127.0;
        const isPan = kind === PianoRollPartKind.PAN;
        const own = (isPan ? track.getPan() : track.getVolume()) !== PianoRollTrack.OF_THE_MUSIC;
        PianoRollPainter.addText(
            out,
            isPan ? "Pan" : "Vol",
            roll.getStripBox(index).getX() + PianoRoll.GAP,
            middle,
            PianoRollPainter.DIM_TEXT,
            PianoRollPainter.SMALL_FONT_SIZE,
            measurer,
        );
        PianoRollPainter.fillArea(out, box.getX(), middle - 2.0, box.getWidth(), 4.0, PianoRollPainter.EMPTY_BUTTON);
        PianoRollPainter.fillArea(
            out,
            Math.min(from, to),
            middle - 2.0,
            Math.abs(to - from),
            4.0,
            own ? PianoRollPainter.ACTIVE : PianoRollPainter.DIM_TEXT,
        );
        PianoRollPainter.fillArea(
            out,
            to - 3.0,
            middle - 6.0,
            6.0,
            12.0,
            PianoRollPainter.isHovered(roll, kind, index) ? PianoRollPainter.WHITE : PianoRollPainter.TEXT,
        );
        const place = roll.getBox(isPan ? PianoRollPartKind.PAN_VALUE : PianoRollPartKind.VOLUME_VALUE, index);
        PianoRollPainter.addCenteredText(
            out,
            isPan ? PianoRollPainter.getPanText(value) : String(value),
            place,
            own ? PianoRollPainter.ACTIVE : PianoRollPainter.DIM_TEXT,
            PianoRollPainter.SMALL_FONT_SIZE,
        );
    }

    /**
    How far a pan is from the center: `C`, `L 20`, `R 63`
    */
    private static getPanText(pan: number): string {
        if (pan === 64) {
            return "C";
        }
        return pan < 64 ? "L " + (64 - pan) : "R " + (pan - 64);
    }
}
