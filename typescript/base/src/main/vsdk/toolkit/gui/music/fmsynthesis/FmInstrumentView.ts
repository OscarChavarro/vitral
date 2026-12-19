import type { FmInstrument } from "../../../media/music/synthesis/FmInstrument.js";
import type { FmInstrumentBank } from "../../../media/music/synthesis/FmInstrumentBank.js";
import { FmInstrumentPart } from "../../../media/music/synthesis/FmInstrumentPart.js";
import { FmInstrumentSection } from "../../../media/music/synthesis/FmInstrumentSection.js";
import { FmInstrumentViewPart } from "./FmInstrumentViewPart.js";
import { FmInstrumentViewPartKind } from "./FmInstrumentViewPartKind.js";
import { FmSynthesizer } from "../../../media/music/synthesis/FmSynthesizer.js";
import type { FmVoice } from "../../../media/music/synthesis/FmVoice.js";
import { FmVoiceMonitor } from "../../../media/music/synthesis/FmVoiceMonitor.js";
import { GeneralMidi } from "../../../media/music/GeneralMidi.js";
import { OplRegisterText } from "../../../media/music/synthesis/OplRegisterText.js";
import { OplRegisters } from "../../../media/music/synthesis/OplRegisters.js";
import { PianoKeyboard } from "../PianoKeyboard.js";
import { PianoRollBox } from "../pianoroll/PianoRollBox.js";
import { PianoTypingKeys } from "../PianoTypingKeys.js";

/**
Port of `vsdk.toolkit.gui.music.fmsynthesis.FmInstrumentView`.

The state of a view that shows how an instrument of FM synthesis works and plays it. It has two halves:
- the upper one has a list of the instruments of a bank, the programs or the percussion, and the diagram of a voice of
  the one chosen: its modulator and its carrier, each one with its wave, its envelope and its registers, how the first
  one moves its own phase and the one of the second one, and the wave that they make. While a note plays, the waves are
  the ones of that moment of their envelopes.
- the lower one has the wave of what is heard, and under it the piano that plays it.

It decides where everything is, in pixels from the upper left corner of the surface, and what is under a point, and
knows nothing about how the sound is made or how it is drawn: `FmInstrumentViewController` takes the events of the user
to it, and `FmInstrumentViewPainter` gives what to draw.
*/
export class FmInstrumentView {
    public static readonly BAR_HEIGHT = 34.0;
    public static readonly ROW_HEIGHT = 18.0;
    public static readonly SCROLL_SIZE = 12.0;
    public static readonly GAP = 6.0;
    public static readonly TITLE_HEIGHT = 20.0;
    /// The height of the register of an operator, or of a text of the sound
    public static readonly FIELD_HEIGHT = 16.0;
    /// The seconds that the envelopes are drawn with the key pressed, and after it is released
    public static readonly PRESSED_SECONDS = 1.0;
    public static readonly RELEASED_SECONDS = 0.6;
    /// The samples of the wave of what is heard that are taken, and the ones that are drawn
    public static readonly WAVE_SAMPLES = 4096;
    public static readonly SHOWN_SAMPLES = 2048;
    /// The key whose waves and envelopes are seen before any other one is played
    public static readonly FIRST_KEY = 60;

    private static readonly BUTTON_HEIGHT = 24.0;
    private static readonly SMALL_BUTTON = 24.0;
    private static readonly TAB_WIDTH = 84.0;
    private static readonly VOICE_WIDTH = 62.0;
    private static readonly LIST_WIDTH = 200.0;
    private static readonly NARROW_LIST_WIDTH = 130.0;
    private static readonly NARROW_WIDTH = 640.0;
    /// The pixels between the boxes of the diagram, for the arrows
    private static readonly ARROW_WIDTH = 46.0;
    private static readonly NARROW_ARROW_WIDTH = 22.0;
    /// The pixels over the boxes of the diagram, for the feedback, and under them, for a modulator that is heard
    private static readonly FEEDBACK_HEIGHT = 26.0;
    private static readonly BELOW_BOXES = 18.0;
    private static readonly MAXIMUM_PIANO_HEIGHT = 130.0;
    private static readonly PIANO_PART = 0.42;
    private static readonly MINIMUM_THUMB = 24.0;
    private static readonly KEYS_OF_OCTAVE = 12;
    private static readonly FIRST_OCTAVE = 24;
    private static readonly LAST_OCTAVE = 84;
    private static readonly FIRST_TYPING_OCTAVE = 48;
    private static readonly BUTTONS = [
        FmInstrumentViewPartKind.PROGRAMS,
        FmInstrumentViewPartKind.PERCUSSIONS,
        FmInstrumentViewPartKind.PREVIOUS,
        FmInstrumentViewPartKind.NEXT,
        FmInstrumentViewPartKind.OCTAVE_DOWN,
        FmInstrumentViewPartKind.OCTAVE_UP,
    ];
    private static readonly FIELD_TITLES = [
        "Flags",
        "Attack, decay",
        "Sustain, release",
        "Waveform",
        "Scaling",
        "Level",
    ];

    private readonly bank: FmInstrumentBank;
    private readonly title: string;
    private width: number;
    private height: number;
    private instrumentIndex: number;
    private voiceIndex: number;
    private selected: FmInstrumentPart;
    private hovered: FmInstrumentViewPart;
    /// The first instrument seen in the list, among the programs or the percussions
    private firstRow: number;
    private revealing: boolean;
    /// The C that the first key of the keyboard of the computer plays
    private typingOctave: number;
    private readonly sounding: boolean[];
    /// The last key played, whose note the diagram shows
    private shownKey: number;
    private readonly monitor: FmVoiceMonitor;
    private readonly wave: number[];
    private waveRate: number;

    public constructor(inBank: FmInstrumentBank, inTitle: string) {
        this.bank = inBank;
        this.title = inTitle;
        this.width = 0.0;
        this.height = 0.0;
        this.instrumentIndex = 0;
        this.voiceIndex = 0;
        this.selected = FmInstrumentPart.ofInstrument();
        this.hovered = FmInstrumentViewPart.of(FmInstrumentViewPartKind.NONE, -1);
        this.firstRow = 0;
        this.revealing = true;
        this.typingOctave = FmInstrumentView.FIRST_TYPING_OCTAVE;
        this.sounding = new Array<boolean>(GeneralMidi.KEYS).fill(false);
        this.shownKey = FmInstrumentView.FIRST_KEY;
        this.monitor = new FmVoiceMonitor();
        this.wave = new Array<number>(FmInstrumentView.WAVE_SAMPLES).fill(0);
        this.waveRate = 44100;
    }

    //= What it shows ==========================================================

    public getBank(): FmInstrumentBank {
        return this.bank;
    }

    public getTitle(): string {
        return this.title;
    }

    /**
    The index of the instrument shown, the programs first and then the percussion
    */
    public getInstrumentIndex(): number {
        return this.instrumentIndex;
    }

    public getInstrument(): FmInstrument {
        return this.bank.getInstrument(this.instrumentIndex);
    }

    /**
    The voice shown: 0 for the first one and 1 for the second one
    */
    public getVoiceIndex(): number {
        return this.voiceIndex;
    }

    public getVoice(): FmVoice {
        return this.getInstrument().getVoice(this.voiceIndex);
    }

    /**
    Whether the voice shown is heard in the notes of the instrument
    */
    public isVoicePlayed(): boolean {
        return this.voiceIndex === 0 || this.getInstrument().isDoubleVoice();
    }

    /**
    Whether the instrument shown is one of the percussion, which has one for each key
    */
    public isPercussion(): boolean {
        return this.instrumentIndex >= this.bank.getProgramCount();
    }

    /**
    The key that plays an instrument of the percussion
    */
    public getPercussionKey(): number {
        return this.bank.getFirstPercussionKey() + this.instrumentIndex - this.bank.getProgramCount();
    }

    /**
    The part of the instrument shown as selected
    */
    public getSelected(): FmInstrumentPart {
        return this.selected;
    }

    public getHovered(): FmInstrumentViewPart {
        return this.hovered;
    }

    public setHovered(part: FmInstrumentViewPart): void {
        this.hovered = part;
    }

    /**
    Shows an instrument, and the voice of the part selected in it
    */
    public select(inInstrument: number, part: FmInstrumentPart): void {
        if (inInstrument < 0 || inInstrument >= this.bank.getInstrumentCount()) {
            return;
        }
        if (inInstrument !== this.instrumentIndex) {
            this.instrumentIndex = inInstrument;
            this.voiceIndex = 0;
            this.monitor.stop();
            this.shownKey = this.isPercussion() ? this.getPercussionKey() : FmInstrumentView.FIRST_KEY;
            this.revealing = true;
        }
        this.selected = part;
        if (part.getVoice() !== FmInstrumentPart.NONE) {
            this.setVoice(part.getVoice());
        }
    }

    public setVoice(index: number): void {
        if (index === this.voiceIndex) {
            return;
        }
        this.voiceIndex = index;
        // The envelopes of the other voice are not the ones of the note that plays
        this.monitor.stop();
    }

    //= The list ===============================================================

    /**
    The index in the bank of the first instrument of the list, which has the programs or the percussions
    */
    public getListStart(): number {
        return this.isPercussion() ? this.bank.getProgramCount() : 0;
    }

    public getListSize(): number {
        return this.isPercussion() ? this.bank.getPercussionCount() : this.bank.getProgramCount();
    }

    public getFirstRow(): number {
        return this.firstRow;
    }

    private getVisibleRows(): number {
        return Math.max(1, Math.floor(this.getListBox().getHeight() / FmInstrumentView.ROW_HEIGHT));
    }

    public setFirstRow(row: number): void {
        this.firstRow = Math.max(0, Math.min(this.getListSize() - this.getVisibleRows(), row));
    }

    /**
    The number of an instrument, its program or its key in the percussion, and its name
    */
    public getInstrumentText(index: number): string {
        const programs = this.bank.getProgramCount();
        const number = "" + (index < programs ? index : this.bank.getFirstPercussionKey() + index - programs);
        return number + "  " + this.bank.getInstrument(index).getName();
    }

    //= The notes ==============================================================

    public getTypingOctave(): number {
        return this.typingOctave;
    }

    public moveTypingOctave(octaves: number): void {
        this.typingOctave = Math.max(
            FmInstrumentView.FIRST_OCTAVE,
            Math.min(FmInstrumentView.LAST_OCTAVE, this.typingOctave + octaves * FmInstrumentView.KEYS_OF_OCTAVE),
        );
    }

    /**
    Whether a key plays something: all of them with a program, and the ones of the percussion
    */
    public hasSound(key: number): boolean {
        return key >= 0 && key < GeneralMidi.KEYS && (!this.isPercussion() || this.bank.hasPercussion(key));
    }

    public isSounding(key: number): boolean {
        return this.sounding[key]!;
    }

    /**
    A key is pressed: the diagram shows its note, and its instrument when it is one of the percussion
    */
    public pressKey(key: number): void {
        if (this.isPercussion() && this.bank.hasPercussion(key)) {
            const struck = this.bank.getProgramCount() + key - this.bank.getFirstPercussionKey();
            if (struck !== this.instrumentIndex) {
                this.select(struck, FmInstrumentPart.ofInstrument());
            }
        }
        this.sounding[key] = true;
        this.shownKey = key;
        this.monitor.start(this.getInstrument(), this.voiceIndex, key);
    }

    public releaseKey(key: number): void {
        this.sounding[key] = false;
        if (key === this.shownKey) {
            this.monitor.release();
        }
    }

    /**
    The key whose note the diagram shows
    */
    public getShownKey(): number {
        return this.shownKey;
    }

    public getMonitor(): FmVoiceMonitor {
        return this.monitor;
    }

    /**
    The pitch of the voice shown in the key shown, in semitones from the key 0
    */
    public getPitch(): number {
        return FmSynthesizer.pitchOf(this.getInstrument(), this.voiceIndex, this.shownKey);
    }

    /**
    The last samples of what is heard, from the oldest one, for who plays it to write them
    */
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
        const last = FmInstrumentView.WAVE_SAMPLES - FmInstrumentView.SHOWN_SAMPLES;
        let highest = 0.0;
        for (let i = 0; i < FmInstrumentView.WAVE_SAMPLES; i++) {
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

    private static boxOf(x: number, y: number, boxWidth: number, boxHeight: number): PianoRollBox {
        return new PianoRollBox(x, y, Math.max(0.0, boxWidth), Math.max(0.0, boxHeight));
    }

    private getListWidth(): number {
        return this.width < FmInstrumentView.NARROW_WIDTH
            ? FmInstrumentView.NARROW_LIST_WIDTH
            : FmInstrumentView.LIST_WIDTH;
    }

    /**
    The rows of the list
    */
    public getListBox(): PianoRollBox {
        return FmInstrumentView.boxOf(
            0.0,
            FmInstrumentView.BAR_HEIGHT,
            this.getListWidth() - FmInstrumentView.SCROLL_SIZE,
            this.getMiddle() - FmInstrumentView.BAR_HEIGHT,
        );
    }

    public getListScrollBox(): PianoRollBox {
        return FmInstrumentView.boxOf(
            this.getListWidth() - FmInstrumentView.SCROLL_SIZE,
            FmInstrumentView.BAR_HEIGHT,
            FmInstrumentView.SCROLL_SIZE,
            this.getMiddle() - FmInstrumentView.BAR_HEIGHT,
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
            Math.max(FmInstrumentView.MINIMUM_THUMB, (bar.getHeight() * rows) / size),
        );
        return FmInstrumentView.boxOf(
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
            list.getY() + (index - this.getListStart() - this.firstRow) * FmInstrumentView.ROW_HEIGHT,
            list.getWidth(),
            FmInstrumentView.ROW_HEIGHT,
        );
    }

    /**
    The place of a button, of the bar of the instrument or of the one of the piano
    */
    public getButtonBox(kind: FmInstrumentViewPartKind): PianoRollBox {
        const y = 0.5 * (FmInstrumentView.BAR_HEIGHT - FmInstrumentView.BUTTON_HEIGHT);
        switch (kind) {
            case FmInstrumentViewPartKind.PROGRAMS:
                return new PianoRollBox(
                    FmInstrumentView.GAP,
                    y,
                    FmInstrumentView.TAB_WIDTH,
                    FmInstrumentView.BUTTON_HEIGHT,
                );
            case FmInstrumentViewPartKind.PERCUSSIONS:
                return new PianoRollBox(
                    FmInstrumentView.GAP + FmInstrumentView.TAB_WIDTH + 2.0,
                    y,
                    FmInstrumentView.TAB_WIDTH,
                    FmInstrumentView.BUTTON_HEIGHT,
                );
            case FmInstrumentViewPartKind.PREVIOUS:
                return new PianoRollBox(
                    3.0 * FmInstrumentView.GAP + 2.0 * FmInstrumentView.TAB_WIDTH,
                    y,
                    FmInstrumentView.SMALL_BUTTON,
                    FmInstrumentView.BUTTON_HEIGHT,
                );
            case FmInstrumentViewPartKind.NEXT:
                return new PianoRollBox(
                    3.0 * FmInstrumentView.GAP + 2.0 * FmInstrumentView.TAB_WIDTH + FmInstrumentView.SMALL_BUTTON + 2.0,
                    y,
                    FmInstrumentView.SMALL_BUTTON,
                    FmInstrumentView.BUTTON_HEIGHT,
                );
            case FmInstrumentViewPartKind.OCTAVE_DOWN:
                return new PianoRollBox(
                    FmInstrumentView.GAP,
                    this.getMiddle() + y,
                    FmInstrumentView.SMALL_BUTTON,
                    FmInstrumentView.BUTTON_HEIGHT,
                );
            case FmInstrumentViewPartKind.OCTAVE_UP:
                return new PianoRollBox(
                    FmInstrumentView.GAP + FmInstrumentView.SMALL_BUTTON + 2.0,
                    this.getMiddle() + y,
                    FmInstrumentView.SMALL_BUTTON,
                    FmInstrumentView.BUTTON_HEIGHT,
                );
            default:
                return new PianoRollBox(0.0, 0.0, 0.0, 0.0);
        }
    }

    public getVoiceButtonBox(index: number): PianoRollBox {
        return new PianoRollBox(
            this.width - FmInstrumentView.GAP - (2 - index) * (FmInstrumentView.VOICE_WIDTH + 2.0),
            0.5 * (FmInstrumentView.BAR_HEIGHT - FmInstrumentView.BUTTON_HEIGHT),
            FmInstrumentView.VOICE_WIDTH,
            FmInstrumentView.BUTTON_HEIGHT,
        );
    }

    /**
    The place of the diagram, with its arrows
    */
    public getDiagramBox(): PianoRollBox {
        return FmInstrumentView.boxOf(
            this.getListWidth(),
            FmInstrumentView.BAR_HEIGHT,
            this.width - this.getListWidth(),
            this.getMiddle() - FmInstrumentView.BAR_HEIGHT,
        );
    }

    private getArrowWidth(): number {
        return this.width < FmInstrumentView.NARROW_WIDTH
            ? FmInstrumentView.NARROW_ARROW_WIDTH
            : FmInstrumentView.ARROW_WIDTH;
    }

    /**
    The box of a column of the diagram: MODULATOR, CARRIER or, for the sound that both make, VOICE
    */
    public getColumnBox(section: FmInstrumentSection): PianoRollBox {
        const area = this.getDiagramBox();
        const column = Math.max(0.0, (area.getWidth() - 2.0 * this.getArrowWidth() - 4.0 * FmInstrumentView.GAP) / 3.0);
        const index = section === FmInstrumentSection.MODULATOR ? 0 : section === FmInstrumentSection.CARRIER ? 1 : 2;
        return FmInstrumentView.boxOf(
            area.getX() + 2.0 * FmInstrumentView.GAP + index * (column + this.getArrowWidth()),
            area.getY() + FmInstrumentView.FEEDBACK_HEIGHT,
            column,
            area.getHeight() - FmInstrumentView.FEEDBACK_HEIGHT - FmInstrumentView.BELOW_BOXES,
        );
    }

    /**
    Where the feedback is written, over the modulator
    */
    public getFeedbackBox(): PianoRollBox {
        const modulator = this.getColumnBox(FmInstrumentSection.MODULATOR);
        return FmInstrumentView.boxOf(
            modulator.getX(),
            this.getDiagramBox().getY() + 4.0,
            modulator.getWidth() + this.getArrowWidth(),
            FmInstrumentView.FEEDBACK_HEIGHT - 8.0,
        );
    }

    /**
    The plot of the wave of a column, under its title
    */
    public getWaveBox(section: FmInstrumentSection): PianoRollBox {
        const column = this.getColumnBox(section);
        const free =
            column.getHeight() -
            FmInstrumentView.TITLE_HEIGHT -
            FmInstrumentPart.FIELDS * FmInstrumentView.FIELD_HEIGHT -
            FmInstrumentView.GAP;
        const part = section === FmInstrumentSection.VOICE ? free : 0.5 * (free - FmInstrumentView.GAP);
        return FmInstrumentView.boxOf(
            column.getX() + FmInstrumentView.GAP,
            column.getY() + FmInstrumentView.TITLE_HEIGHT,
            column.getWidth() - 2.0 * FmInstrumentView.GAP,
            part,
        );
    }

    /**
    The plot of the envelope of an operator, under its wave
    */
    public getEnvelopeBox(section: FmInstrumentSection): PianoRollBox {
        const above = this.getWaveBox(section);
        return FmInstrumentView.boxOf(
            above.getX(),
            above.getBottom() + FmInstrumentView.GAP,
            above.getWidth(),
            above.getHeight(),
        );
    }

    /**
    The line of a register of an operator, or of one of the texts of the sound, under the plots
    */
    public getFieldBox(section: FmInstrumentSection, field: number): PianoRollBox {
        const column = this.getColumnBox(section);
        return new PianoRollBox(
            column.getX() + 2.0,
            column.getBottom() - 2.0 - (FmInstrumentPart.FIELDS - field) * FmInstrumentView.FIELD_HEIGHT,
            Math.max(0.0, column.getWidth() - 4.0),
            FmInstrumentView.FIELD_HEIGHT,
        );
    }

    /**
    The line of the sound that has the offset of the key
    */
    public getKeyOffsetBox(): PianoRollBox {
        return this.getFieldBox(FmInstrumentSection.VOICE, 1);
    }

    private getPianoHeight(): number {
        return Math.min(
            FmInstrumentView.MAXIMUM_PIANO_HEIGHT,
            FmInstrumentView.PIANO_PART * (this.height - this.getMiddle() - FmInstrumentView.BAR_HEIGHT),
        );
    }

    /**
    The plot of what is heard
    */
    public getSoundBox(): PianoRollBox {
        const top = this.getMiddle() + FmInstrumentView.BAR_HEIGHT;
        return FmInstrumentView.boxOf(
            0.0,
            top,
            this.width,
            this.height - top - this.getPianoHeight() - FmInstrumentView.GAP,
        );
    }

    public getKeyboard(): PianoKeyboard {
        const pianoHeight = Math.max(0.0, this.getPianoHeight());
        return new PianoKeyboard(
            new PianoRollBox(0.0, this.height - pianoHeight, this.width, pianoHeight),
            this.isPercussion() ? FmInstrumentView.FIRST_KEY : this.typingOctave + FmInstrumentView.KEYS_OF_OCTAVE,
        );
    }

    /**
    The letter of the keyboard of the computer that plays a key, or an empty text
    */
    public getTypingLetter(key: number): string {
        return PianoTypingKeys.getLetter(key - this.typingOctave);
    }

    //= What is under a point ==================================================

    public findPart(x: number, y: number): FmInstrumentViewPart {
        for (let i = 0; i < FmInstrumentView.BUTTONS.length; i++) {
            if (this.getButtonBox(FmInstrumentView.BUTTONS[i]!).contains(x, y)) {
                return FmInstrumentViewPart.of(FmInstrumentView.BUTTONS[i]!, -1);
            }
        }
        for (let i = 0; i < 2; i++) {
            if (this.getVoiceButtonBox(i).contains(x, y)) {
                return FmInstrumentViewPart.of(FmInstrumentViewPartKind.VOICE, i);
            }
        }
        if (this.getListScrollBox().contains(x, y)) {
            return FmInstrumentViewPart.of(FmInstrumentViewPartKind.LIST_SCROLL, -1);
        }
        if (this.getListBox().contains(x, y)) {
            const row = this.firstRow + Math.floor((y - this.getListBox().getY()) / FmInstrumentView.ROW_HEIGHT);
            return row < this.getListSize() && this.getRowBox(this.getListStart() + row).getBottom() <= this.getMiddle()
                ? FmInstrumentViewPart.of(FmInstrumentViewPartKind.INSTRUMENT, this.getListStart() + row)
                : FmInstrumentViewPart.of(FmInstrumentViewPartKind.NONE, -1);
        }
        if (this.getDiagramBox().contains(x, y)) {
            return this.findElement(x, y);
        }
        if (this.getSoundBox().contains(x, y)) {
            return FmInstrumentViewPart.of(FmInstrumentViewPartKind.WAVE, -1);
        }
        const key = this.getKeyboard().findKey(x, y);
        return key >= 0
            ? FmInstrumentViewPart.of(FmInstrumentViewPartKind.KEY, key)
            : FmInstrumentViewPart.of(FmInstrumentViewPartKind.NONE, -1);
    }

    private findElement(x: number, y: number): FmInstrumentViewPart {
        let element = FmInstrumentPart.ofInstrument();
        if (this.getFeedbackBox().contains(x, y)) {
            element = new FmInstrumentPart(FmInstrumentSection.FEEDBACK, this.voiceIndex, FmInstrumentPart.NONE);
        } else if (this.getKeyOffsetBox().contains(x, y)) {
            element = new FmInstrumentPart(FmInstrumentSection.KEY_OFFSET, this.voiceIndex, FmInstrumentPart.NONE);
        } else if (this.getColumnBox(FmInstrumentSection.VOICE).contains(x, y)) {
            element = new FmInstrumentPart(FmInstrumentSection.VOICE, this.voiceIndex, FmInstrumentPart.NONE);
        } else if (this.getColumnBox(FmInstrumentSection.MODULATOR).contains(x, y)) {
            element = new FmInstrumentPart(
                FmInstrumentSection.MODULATOR,
                this.voiceIndex,
                this.findField(FmInstrumentSection.MODULATOR, x, y),
            );
        } else if (this.getColumnBox(FmInstrumentSection.CARRIER).contains(x, y)) {
            element = new FmInstrumentPart(
                FmInstrumentSection.CARRIER,
                this.voiceIndex,
                this.findField(FmInstrumentSection.CARRIER, x, y),
            );
        }
        return new FmInstrumentViewPart(
            element.getSection() === FmInstrumentSection.INSTRUMENT
                ? FmInstrumentViewPartKind.NONE
                : FmInstrumentViewPartKind.DIAGRAM,
            -1,
            element,
        );
    }

    private findField(section: FmInstrumentSection, x: number, y: number): number {
        for (let i = 0; i < FmInstrumentPart.FIELDS; i++) {
            if (this.getFieldBox(section, i).contains(x, y)) {
                return i;
            }
        }
        return FmInstrumentPart.NONE;
    }

    //= Texts ==================================================================

    public static getFieldTitle(field: number): string {
        return FmInstrumentView.FIELD_TITLES[field]!;
    }

    /**
    The value of a register of an operator of the voice shown
    */
    private registerOf(section: FmInstrumentSection, field: number): number {
        const first = section === FmInstrumentSection.MODULATOR;
        switch (field) {
            case FmInstrumentPart.TREMOLO_VIBRATO:
                return OplRegisters.flagsOf(first ? this.getVoice().getModulator() : this.getVoice().getCarrier());
            case FmInstrumentPart.ATTACK_DECAY:
                return OplRegisters.attackAndDecayOf(
                    first ? this.getVoice().getModulator() : this.getVoice().getCarrier(),
                );
            case FmInstrumentPart.SUSTAIN_RELEASE:
                return OplRegisters.sustainAndReleaseOf(
                    first ? this.getVoice().getModulator() : this.getVoice().getCarrier(),
                );
            case FmInstrumentPart.WAVEFORM:
                return OplRegisters.waveformOf(first ? this.getVoice().getModulator() : this.getVoice().getCarrier());
            default:
                return OplRegisters.levelsOf(first ? this.getVoice().getModulator() : this.getVoice().getCarrier());
        }
    }

    /**
    What a register of an operator of the voice shown says
    */
    public getFieldText(section: FmInstrumentSection, field: number): string {
        const value = this.registerOf(section, field);
        switch (field) {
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
    public getSoundText(line: number): string {
        const shown = this.getInstrument();
        const pitch = this.getPitch();
        switch (line) {
            case 0:
                return (
                    GeneralMidi.getNoteName(this.shownKey) +
                    " sounds " +
                    GeneralMidi.getNoteName(Math.round(pitch)) +
                    ", " +
                    Math.round(FmSynthesizer.frequencyOf(pitch)) +
                    " Hz"
                );
            case 1:
                return (
                    "Key " +
                    (this.getVoice().getKeyOffset() < 0 ? "" : "+") +
                    this.getVoice().getKeyOffset() +
                    " semitones"
                );
            case 2:
                return shown.hasFixedKey() ? "Every key plays " + GeneralMidi.getNoteName(shown.getFixedKey()) : "";
            case 3:
                return !shown.isDoubleVoice()
                    ? this.voiceIndex === 0
                        ? ""
                        : "This voice is not played"
                    : "Voice 2 at " + Math.round(100.0 * shown.getDetune()) + " cents";
            default:
                return "";
        }
    }

    /**
    What is under the pointer, or how to play when there is nothing to tell
    */
    public describe(): string {
        switch (this.hovered.getKind()) {
            case FmInstrumentViewPartKind.INSTRUMENT:
                return this.getInstrumentText(this.hovered.getIndex());
            case FmInstrumentViewPartKind.KEY:
                return this.describeKey(this.hovered.getIndex());
            case FmInstrumentViewPartKind.WAVE:
                return (
                    "The wave that is heard, " +
                    Math.round((1000.0 * FmInstrumentView.SHOWN_SAMPLES) / this.waveRate) +
                    " ms of it"
                );
            case FmInstrumentViewPartKind.DIAGRAM:
                return this.describeElement(this.hovered.getElement());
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
        return this.bank.hasPercussion(key)
            ? this.getInstrumentText(this.bank.getProgramCount() + key - this.bank.getFirstPercussionKey())
            : "key " + key + ", without an instrument";
    }

    private describeElement(element: FmInstrumentPart): string {
        switch (element.getSection()) {
            case FmInstrumentSection.FEEDBACK:
                return OplRegisterText.withByte(
                    OplRegisters.connectionOf(this.getVoice()),
                    OplRegisterText.describeConnection(OplRegisters.connectionOf(this.getVoice())),
                );
            case FmInstrumentSection.KEY_OFFSET:
                return "The semitones from the key of the note to the one that sounds";
            case FmInstrumentSection.VOICE:
                return this.getVoice().isAdditive()
                    ? "The sum of both operators"
                    : "The carrier, with its phase moved by the modulator";
            default:
                return (
                    (element.getSection() === FmInstrumentSection.MODULATOR ? "Modulator" : "Carrier") +
                    (element.getField() === FmInstrumentPart.NONE
                        ? ": its wave, and its envelope with the key pressed for a second"
                        : ", " +
                          FmInstrumentView.getFieldTitle(element.getField()).toLowerCase() +
                          " " +
                          OplRegisterText.withByte(
                              this.registerOf(element.getSection(), element.getField()),
                              this.getFieldText(element.getSection(), element.getField()),
                          ))
                );
        }
    }
}
