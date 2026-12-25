import { GeneralMidi } from "../../media/music/GeneralMidi.js";
import { InstrumentViewPart } from "./InstrumentViewPart.js";
import { InstrumentViewPartKind } from "./InstrumentViewPartKind.js";
import { PianoKeyboard } from "./PianoKeyboard.js";
import { PianoRollBox } from "./pianoroll/PianoRollBox.js";
import { PianoTypingKeys } from "./PianoTypingKeys.js";

/**
Port of `vsdk.toolkit.gui.music.InstrumentView`.

The state of a view that shows how the instruments of a synthesizer work and plays them. It has two halves:
- the upper one has a list of the instruments, the programs or the percussion, and the diagram of the one chosen, which
  each kind of synthesis has its own (the classes that extend this one).
- the lower one has the wave of what is heard, and under it the piano that plays it.

It decides where everything is, in pixels from the upper left corner of the surface, and what is under a point, and
knows nothing about how the sound is made or how it is drawn: `InstrumentViewController` takes the events of the user to
it. The diagram has elements, which are numbers of the kind of the synthesis, with WHOLE_INSTRUMENT for none of them.
*/
export abstract class InstrumentView {
    /// The element that is the instrument and none of its parts
    public static readonly WHOLE_INSTRUMENT = 0;

    public static readonly BAR_HEIGHT = 34.0;
    public static readonly ROW_HEIGHT = 18.0;
    public static readonly SCROLL_SIZE = 12.0;
    public static readonly GAP = 6.0;
    public static readonly TITLE_HEIGHT = 20.0;
    /// The height of a line of text of the diagram
    public static readonly FIELD_HEIGHT = 16.0;
    /// The samples of the wave of what is heard that are taken, and the ones that are drawn
    public static readonly WAVE_SAMPLES = 4096;
    public static readonly SHOWN_SAMPLES = 2048;
    /// The key whose note is seen before any other one is played
    public static readonly FIRST_KEY = 60;

    private static readonly BUTTON_HEIGHT = 24.0;
    private static readonly SMALL_BUTTON = 24.0;
    private static readonly KIND_WIDTH = 84.0;
    private static readonly TAB_WIDTH = 62.0;
    private static readonly LIST_WIDTH = 200.0;
    private static readonly NARROW_LIST_WIDTH = 130.0;
    private static readonly NARROW_WIDTH = 640.0;
    private static readonly MAXIMUM_PIANO_HEIGHT = 130.0;
    private static readonly PIANO_PART = 0.42;
    private static readonly MINIMUM_THUMB = 24.0;
    private static readonly KEYS_OF_OCTAVE = 12;
    private static readonly FIRST_OCTAVE = 24;
    private static readonly LAST_OCTAVE = 84;
    private static readonly FIRST_TYPING_OCTAVE = 48;
    private static readonly BUTTONS = [
        InstrumentViewPartKind.PROGRAMS,
        InstrumentViewPartKind.PERCUSSIONS,
        InstrumentViewPartKind.PREVIOUS,
        InstrumentViewPartKind.NEXT,
        InstrumentViewPartKind.OCTAVE_DOWN,
        InstrumentViewPartKind.OCTAVE_UP,
    ];

    private readonly title: string;
    private width: number;
    private height: number;
    private instrumentIndex: number;
    private hovered: InstrumentViewPart;
    /// The first instrument seen in the list, among the programs or the percussions
    private firstRow: number;
    private revealing: boolean;
    /// The C that the first key of the keyboard of the computer plays
    private typingOctave: number;
    private readonly sounding: boolean[];
    /// The last key played, whose note the diagram shows
    private shownKey: number;
    private readonly wave: number[];
    private waveRate: number;

    protected constructor(inTitle: string) {
        this.title = inTitle;
        this.width = 0.0;
        this.height = 0.0;
        this.instrumentIndex = 0;
        this.hovered = InstrumentViewPart.of(InstrumentViewPartKind.NONE, -1);
        this.firstRow = 0;
        this.revealing = true;
        this.typingOctave = InstrumentView.FIRST_TYPING_OCTAVE;
        this.sounding = new Array<boolean>(GeneralMidi.KEYS).fill(false);
        this.shownKey = InstrumentView.FIRST_KEY;
        this.wave = new Array<number>(InstrumentView.WAVE_SAMPLES).fill(0);
        this.waveRate = 44100;
    }

    //= What each kind of synthesis has =======================================

    public abstract getProgramCount(): number;

    public abstract getPercussionCount(): number;

    /**
    The key of the first instrument of the percussion; the next ones are the next keys
    */
    public abstract getFirstPercussionKey(): number;

    public abstract hasPercussion(key: number): boolean;

    public abstract getInstrumentName(index: number): string;

    /**
    The buttons that choose what the diagram shows of the instrument, or 0
    */
    public abstract getTabCount(): number;

    public abstract getTabText(tab: number): string;

    public abstract getTab(): number;

    public abstract setTab(tab: number): void;

    /**
    Whether what a tab shows is heard in the notes of the instrument
    */
    public abstract isTabPlayed(tab: number): boolean;

    /**
    Another instrument is shown: what was of the last one is left
    */
    protected abstract showInstrument(): void;

    /**
    An element of the instrument shown is selected
    */
    protected abstract showElement(element: number): void;

    /**
    The element of the diagram under a point of it, or WHOLE_INSTRUMENT
    */
    protected abstract findElement(x: number, y: number): number;

    protected abstract describeElement(element: number): string;

    /**
    The note of a key of the instrument shown starts
    */
    protected abstract startMonitor(key: number): void;

    protected abstract releaseMonitor(): void;

    /**
    The note shown goes on
    */
    public abstract advanceMonitor(seconds: number): void;

    /**
    Whether the note shown is heard still
    */
    public abstract isMonitorActive(): boolean;

    //= What it shows ==========================================================

    public getTitle(): string {
        return this.title;
    }

    /**
    The index of the instrument shown, the programs first and then the percussion
    */
    public getInstrumentIndex(): number {
        return this.instrumentIndex;
    }

    public getInstrumentCount(): number {
        return this.getProgramCount() + this.getPercussionCount();
    }

    /**
    Whether the instrument shown is one of the percussion, which has one for each key
    */
    public isPercussion(): boolean {
        return this.instrumentIndex >= this.getProgramCount();
    }

    /**
    The key that plays an instrument of the percussion
    */
    public getPercussionKey(): number {
        return this.getFirstPercussionKey() + this.instrumentIndex - this.getProgramCount();
    }

    public getHovered(): InstrumentViewPart {
        return this.hovered;
    }

    public setHovered(part: InstrumentViewPart): void {
        this.hovered = part;
    }

    /**
    Shows an instrument, with one of its elements selected
    */
    public selectElement(inInstrument: number, element: number): void {
        if (inInstrument < 0 || inInstrument >= this.getInstrumentCount()) {
            return;
        }
        if (inInstrument !== this.instrumentIndex) {
            this.instrumentIndex = inInstrument;
            this.shownKey = this.isPercussion() ? this.getPercussionKey() : InstrumentView.FIRST_KEY;
            this.revealing = true;
            this.showInstrument();
        }
        this.showElement(element);
    }

    //= The list ===============================================================

    /**
    The index in the bank of the first instrument of the list, which has the programs or the percussions
    */
    public getListStart(): number {
        return this.isPercussion() ? this.getProgramCount() : 0;
    }

    public getListSize(): number {
        return this.isPercussion() ? this.getPercussionCount() : this.getProgramCount();
    }

    public getFirstRow(): number {
        return this.firstRow;
    }

    private getVisibleRows(): number {
        return Math.max(1, Math.floor(this.getListBox().getHeight() / InstrumentView.ROW_HEIGHT));
    }

    public setFirstRow(row: number): void {
        this.firstRow = Math.max(0, Math.min(this.getListSize() - this.getVisibleRows(), row));
    }

    /**
    The number of an instrument, its program or its key in the percussion, and its name
    */
    public getInstrumentText(index: number): string {
        const programs = this.getProgramCount();
        const number = "" + (index < programs ? index : this.getFirstPercussionKey() + index - programs);
        return number + "  " + this.getInstrumentName(index);
    }

    /**
    What the bar says of the instrument shown
    */
    public getInstrumentTitle(): string {
        return this.getInstrumentText(this.instrumentIndex);
    }

    //= The notes ==============================================================

    public getTypingOctave(): number {
        return this.typingOctave;
    }

    public moveTypingOctave(octaves: number): void {
        this.typingOctave = Math.max(
            InstrumentView.FIRST_OCTAVE,
            Math.min(InstrumentView.LAST_OCTAVE, this.typingOctave + octaves * InstrumentView.KEYS_OF_OCTAVE),
        );
    }

    /**
    Whether a key plays something: all of them with a program, and the ones of the percussion
    */
    public hasSound(key: number): boolean {
        return key >= 0 && key < GeneralMidi.KEYS && (!this.isPercussion() || this.hasPercussion(key));
    }

    public isSounding(key: number): boolean {
        return this.sounding[key]!;
    }

    /**
    A key is pressed: the diagram shows its note, and its instrument when it is one of the percussion
    */
    public pressKey(key: number): void {
        if (this.isPercussion() && this.hasPercussion(key)) {
            const struck = this.getProgramCount() + key - this.getFirstPercussionKey();
            if (struck !== this.instrumentIndex) {
                this.selectElement(struck, InstrumentView.WHOLE_INSTRUMENT);
            }
        }
        this.sounding[key] = true;
        this.shownKey = key;
        this.startMonitor(key);
    }

    public releaseKey(key: number): void {
        this.sounding[key] = false;
        if (key === this.shownKey) {
            this.releaseMonitor();
        }
    }

    /**
    The key whose note the diagram shows
    */
    public getShownKey(): number {
        return this.shownKey;
    }

    protected setShownKey(key: number): void {
        this.shownKey = key;
    }

    /**
    The last samples of what is heard, from the oldest one, for who plays it to write them
    */
    /// BORROW (return): attribute `wave`
    public getWave(): number[] {
        return this.wave;
    }

    public getWaveRate(): number {
        return this.waveRate;
    }

    public setWaveRate(rate: number): void {
        this.waveRate = rate;
    }

    /**
    The first sample of the wave that is drawn: one where it goes up through zero, so that a steady note stays still
    */
    public getFirstShownSample(): number {
        const last = InstrumentView.WAVE_SAMPLES - InstrumentView.SHOWN_SAMPLES;
        let highest = 0.0;
        for (let i = 0; i < InstrumentView.WAVE_SAMPLES; i++) {
            highest = Math.max(highest, this.wave[i]!);
        }
        let found = last;
        let under = false;
        let near = false;
        let crossing = last;
        // The last crossing before a sample near the maximum, which a wave with many crossings has once in its period
        for (let i = 1; i <= last; i++) {
            if (this.wave[i - 1]! <= 0.0 && this.wave[i]! > 0.0) {
                crossing = i;
                under = true;
            }
            near = this.wave[i]! > 0.9 * highest;
            if (under && near) {
                found = crossing;
                under = false;
            }
        }
        return found;
    }

    //= Where everything is ====================================================

    public reshape(inWidth: number, inHeight: number): void {
        this.width = inWidth;
        this.height = inHeight;
        if (this.revealing && this.getListBox().getHeight() > 0.0) {
            this.revealing = false;
            const row = this.instrumentIndex - this.getListStart();
            if (row < this.firstRow || row >= this.firstRow + this.getVisibleRows()) {
                this.firstRow = row - Math.trunc(this.getVisibleRows() / 2);
            }
        }
        this.setFirstRow(this.firstRow);
    }

    public getWidth(): number {
        return this.width;
    }

    public getHeight(): number {
        return this.height;
    }

    /**
    The limit of both halves
    */
    public getMiddle(): number {
        return Math.floor(0.5 * this.height);
    }

    protected static boxOf(x: number, y: number, boxWidth: number, boxHeight: number): PianoRollBox {
        return new PianoRollBox(x, y, Math.max(0.0, boxWidth), Math.max(0.0, boxHeight));
    }

    protected isNarrow(): boolean {
        return this.width < InstrumentView.NARROW_WIDTH;
    }

    private getListWidth(): number {
        return this.isNarrow() ? InstrumentView.NARROW_LIST_WIDTH : InstrumentView.LIST_WIDTH;
    }

    /**
    The rows of the list
    */
    public getListBox(): PianoRollBox {
        return InstrumentView.boxOf(
            0.0,
            InstrumentView.BAR_HEIGHT,
            this.getListWidth() - InstrumentView.SCROLL_SIZE,
            this.getMiddle() - InstrumentView.BAR_HEIGHT,
        );
    }

    public getListScrollBox(): PianoRollBox {
        return InstrumentView.boxOf(
            this.getListWidth() - InstrumentView.SCROLL_SIZE,
            InstrumentView.BAR_HEIGHT,
            InstrumentView.SCROLL_SIZE,
            this.getMiddle() - InstrumentView.BAR_HEIGHT,
        );
    }

    public getListThumbBox(): PianoRollBox {
        const bar = this.getListScrollBox();
        const rows = this.getVisibleRows();
        const size = this.getListSize();
        if (rows >= size) {
            return bar;
        }
        const thumb = Math.min(
            bar.getHeight(),
            Math.max(InstrumentView.MINIMUM_THUMB, (bar.getHeight() * rows) / size),
        );
        return InstrumentView.boxOf(
            bar.getX(),
            bar.getY() + ((bar.getHeight() - thumb) * this.firstRow) / (size - rows),
            bar.getWidth(),
            thumb,
        );
    }

    /**
    Takes the upper side of the thumb to a height
    */
    public moveListThumb(y: number): void {
        const bar = this.getListScrollBox();
        const way = bar.getHeight() - this.getListThumbBox().getHeight();
        if (way > 0.0) {
            this.setFirstRow(Math.round(((y - bar.getY()) / way) * (this.getListSize() - this.getVisibleRows())));
        }
    }

    /**
    The row of an instrument of the list, which may be out of it
    */
    public getRowBox(index: number): PianoRollBox {
        const list = this.getListBox();
        return new PianoRollBox(
            list.getX(),
            list.getY() + (index - this.getListStart() - this.firstRow) * InstrumentView.ROW_HEIGHT,
            list.getWidth(),
            InstrumentView.ROW_HEIGHT,
        );
    }

    /**
    The place of a button, of the bar of the instrument or of the one of the piano
    */
    public getButtonBox(kind: InstrumentViewPartKind): PianoRollBox {
        const y = 0.5 * (InstrumentView.BAR_HEIGHT - InstrumentView.BUTTON_HEIGHT);
        switch (kind) {
            case InstrumentViewPartKind.PROGRAMS:
                return new PianoRollBox(InstrumentView.GAP, y, InstrumentView.KIND_WIDTH, InstrumentView.BUTTON_HEIGHT);
            case InstrumentViewPartKind.PERCUSSIONS:
                return new PianoRollBox(
                    InstrumentView.GAP + InstrumentView.KIND_WIDTH + 2.0,
                    y,
                    InstrumentView.KIND_WIDTH,
                    InstrumentView.BUTTON_HEIGHT,
                );
            case InstrumentViewPartKind.PREVIOUS:
                return new PianoRollBox(
                    3.0 * InstrumentView.GAP + 2.0 * InstrumentView.KIND_WIDTH,
                    y,
                    InstrumentView.SMALL_BUTTON,
                    InstrumentView.BUTTON_HEIGHT,
                );
            case InstrumentViewPartKind.NEXT:
                return new PianoRollBox(
                    3.0 * InstrumentView.GAP + 2.0 * InstrumentView.KIND_WIDTH + InstrumentView.SMALL_BUTTON + 2.0,
                    y,
                    InstrumentView.SMALL_BUTTON,
                    InstrumentView.BUTTON_HEIGHT,
                );
            case InstrumentViewPartKind.OCTAVE_DOWN:
                return new PianoRollBox(
                    InstrumentView.GAP,
                    this.getMiddle() + y,
                    InstrumentView.SMALL_BUTTON,
                    InstrumentView.BUTTON_HEIGHT,
                );
            case InstrumentViewPartKind.OCTAVE_UP:
                return new PianoRollBox(
                    InstrumentView.GAP + InstrumentView.SMALL_BUTTON + 2.0,
                    this.getMiddle() + y,
                    InstrumentView.SMALL_BUTTON,
                    InstrumentView.BUTTON_HEIGHT,
                );
            default:
                return new PianoRollBox(0.0, 0.0, 0.0, 0.0);
        }
    }

    public getTabBox(index: number): PianoRollBox {
        return new PianoRollBox(
            this.width - InstrumentView.GAP - (this.getTabCount() - index) * (InstrumentView.TAB_WIDTH + 2.0),
            0.5 * (InstrumentView.BAR_HEIGHT - InstrumentView.BUTTON_HEIGHT),
            InstrumentView.TAB_WIDTH,
            InstrumentView.BUTTON_HEIGHT,
        );
    }

    /**
    The place of the diagram, with its arrows
    */
    public getDiagramBox(): PianoRollBox {
        return InstrumentView.boxOf(
            this.getListWidth(),
            InstrumentView.BAR_HEIGHT,
            this.width - this.getListWidth(),
            this.getMiddle() - InstrumentView.BAR_HEIGHT,
        );
    }

    private getPianoHeight(): number {
        return Math.min(
            InstrumentView.MAXIMUM_PIANO_HEIGHT,
            InstrumentView.PIANO_PART * (this.height - this.getMiddle() - InstrumentView.BAR_HEIGHT),
        );
    }

    /**
    The plot of what is heard
    */
    public getSoundBox(): PianoRollBox {
        const top = this.getMiddle() + InstrumentView.BAR_HEIGHT;
        return InstrumentView.boxOf(
            0.0,
            top,
            this.width,
            this.height - top - this.getPianoHeight() - InstrumentView.GAP,
        );
    }

    public getKeyboard(): PianoKeyboard {
        const pianoHeight = Math.max(0.0, this.getPianoHeight());
        return new PianoKeyboard(
            new PianoRollBox(0.0, this.height - pianoHeight, this.width, pianoHeight),
            this.isPercussion() ? InstrumentView.FIRST_KEY : this.typingOctave + InstrumentView.KEYS_OF_OCTAVE,
        );
    }

    /**
    The letter of the keyboard of the computer that plays a key, or an empty text
    */
    public getTypingLetter(key: number): string {
        return PianoTypingKeys.getLetter(key - this.typingOctave);
    }

    //= What is under a point ==================================================

    public findPart(x: number, y: number): InstrumentViewPart {
        for (let i = 0; i < InstrumentView.BUTTONS.length; i++) {
            if (this.getButtonBox(InstrumentView.BUTTONS[i]!).contains(x, y)) {
                return InstrumentViewPart.of(InstrumentView.BUTTONS[i]!, -1);
            }
        }
        for (let i = 0; i < this.getTabCount(); i++) {
            if (this.getTabBox(i).contains(x, y)) {
                return InstrumentViewPart.of(InstrumentViewPartKind.TAB, i);
            }
        }
        if (this.getListScrollBox().contains(x, y)) {
            return InstrumentViewPart.of(InstrumentViewPartKind.LIST_SCROLL, -1);
        }
        if (this.getListBox().contains(x, y)) {
            const row = this.firstRow + Math.floor((y - this.getListBox().getY()) / InstrumentView.ROW_HEIGHT);
            return row < this.getListSize() && this.getRowBox(this.getListStart() + row).getBottom() <= this.getMiddle()
                ? InstrumentViewPart.of(InstrumentViewPartKind.INSTRUMENT, this.getListStart() + row)
                : InstrumentViewPart.of(InstrumentViewPartKind.NONE, -1);
        }
        if (this.getDiagramBox().contains(x, y)) {
            const element = this.findElement(x, y);
            return element === InstrumentView.WHOLE_INSTRUMENT
                ? InstrumentViewPart.of(InstrumentViewPartKind.NONE, -1)
                : InstrumentViewPart.of(InstrumentViewPartKind.DIAGRAM, element);
        }
        if (this.getSoundBox().contains(x, y)) {
            return InstrumentViewPart.of(InstrumentViewPartKind.WAVE, -1);
        }
        const key = this.getKeyboard().findKey(x, y);
        return key >= 0
            ? InstrumentViewPart.of(InstrumentViewPartKind.KEY, key)
            : InstrumentViewPart.of(InstrumentViewPartKind.NONE, -1);
    }

    //= Texts ==================================================================

    /**
    What is under the pointer, or how to play when there is nothing to tell
    */
    public describe(): string {
        switch (this.hovered.getKind()) {
            case InstrumentViewPartKind.INSTRUMENT:
                return this.getInstrumentText(this.hovered.getIndex());
            case InstrumentViewPartKind.KEY:
                return this.describeKey(this.hovered.getIndex());
            case InstrumentViewPartKind.WAVE:
                return (
                    "The wave that is heard, " +
                    Math.round((1000.0 * InstrumentView.SHOWN_SAMPLES) / this.waveRate) +
                    " ms of it"
                );
            case InstrumentViewPartKind.DIAGRAM:
                return this.describeElement(this.hovered.getIndex());
            default:
                return this.isPercussion()
                    ? "Each key of the piano plays an instrument of the percussion"
                    : "Play with the pointer, or with the keys Z to M and Q to P; the arrows change octave and instrument";
        }
    }

    private describeKey(key: number): string {
        if (!this.isPercussion()) {
            return GeneralMidi.getNoteName(key) + ", key " + key;
        }
        return this.hasPercussion(key)
            ? this.getInstrumentText(this.getProgramCount() + key - this.getFirstPercussionKey())
            : "key " + key + ", without an instrument";
    }
}
