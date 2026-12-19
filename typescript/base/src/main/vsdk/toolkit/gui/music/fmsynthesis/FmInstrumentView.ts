import type { FmInstrument } from "../../../media/music/synthesis/FmInstrument.js";
import type { FmInstrumentBank } from "../../../media/music/synthesis/FmInstrumentBank.js";
import { FmInstrumentPart } from "../../../media/music/synthesis/FmInstrumentPart.js";
import { FmInstrumentSection } from "../../../media/music/synthesis/FmInstrumentSection.js";
import { FmSynthesizer } from "../../../media/music/synthesis/FmSynthesizer.js";
import type { FmVoice } from "../../../media/music/synthesis/FmVoice.js";
import { FmVoiceMonitor } from "../../../media/music/synthesis/FmVoiceMonitor.js";
import { GeneralMidi } from "../../../media/music/GeneralMidi.js";
import { InstrumentView } from "../InstrumentView.js";
import { OplRegisterText } from "../../../media/music/synthesis/OplRegisterText.js";
import { OplRegisters } from "../../../media/music/synthesis/OplRegisters.js";
import { PianoRollBox } from "../pianoroll/PianoRollBox.js";

/**
Port of `vsdk.toolkit.gui.music.fmsynthesis.FmInstrumentView`.

The `InstrumentView` of an `FmInstrumentBank`, which shows how an instrument of FM synthesis works: the diagram of a
voice of the one chosen has its modulator and its carrier, each one with its wave, its envelope and its registers, how
the first one moves its own phase and the one of the second one, and the wave that they make. While a note plays, the
waves are the ones of that moment of their envelopes. The tabs choose the voice, and the elements of the diagram are the
numbers of `FmInstrumentPart`. `FmInstrumentViewPainter` gives what to draw.
*/
export class FmInstrumentView extends InstrumentView {
    /// The seconds that the envelopes are drawn with the key pressed, and after it is released
    public static readonly PRESSED_SECONDS = 1.0;
    public static readonly RELEASED_SECONDS = 0.6;

    private static readonly VOICES = 2;
    /// The pixels between the boxes of the diagram, for the arrows
    private static readonly ARROW_WIDTH = 46.0;
    private static readonly NARROW_ARROW_WIDTH = 22.0;
    /// The pixels over the boxes of the diagram, for the feedback, and under them, for a modulator that is heard
    private static readonly FEEDBACK_HEIGHT = 26.0;
    private static readonly BELOW_BOXES = 18.0;
    private static readonly FIELD_TITLES = [
        "Flags",
        "Attack, decay",
        "Sustain, release",
        "Waveform",
        "Scaling",
        "Level",
    ];

    private readonly bank: FmInstrumentBank;
    private tab: number;
    private selected: FmInstrumentPart;
    private readonly monitor: FmVoiceMonitor;

    public constructor(inBank: FmInstrumentBank, inTitle: string) {
        super(inTitle);
        this.bank = inBank;
        this.tab = 0;
        this.selected = FmInstrumentPart.ofInstrument();
        this.monitor = new FmVoiceMonitor();
    }

    //= The instruments ========================================================

    public override getProgramCount(): number {
        return this.bank.getProgramCount();
    }

    public override getPercussionCount(): number {
        return this.bank.getPercussionCount();
    }

    public override getFirstPercussionKey(): number {
        return this.bank.getFirstPercussionKey();
    }

    public override hasPercussion(key: number): boolean {
        return this.bank.hasPercussion(key);
    }

    public override getInstrumentName(index: number): string {
        return this.bank.getInstrument(index).getName();
    }

    public getInstrument(): FmInstrument {
        return this.bank.getInstrument(this.getInstrumentIndex());
    }

    /**
    Shows an instrument, and the voice of the part selected in it
    */
    public select(instrument: number, part: FmInstrumentPart): void {
        this.selectElement(instrument, part.getNumber());
    }

    protected override showInstrument(): void {
        this.tab = 0;
        this.monitor.stop();
    }

    protected override showElement(element: number): void {
        this.selected = FmInstrumentPart.ofNumber(element);
        if (this.selected.getVoice() !== FmInstrumentPart.NONE) {
            this.setTab(this.selected.getVoice());
        }
    }

    /**
    The part of the instrument shown as selected
    */
    public getSelected(): FmInstrumentPart {
        return this.selected;
    }

    //= The voices =============================================================

    public override getTabCount(): number {
        return FmInstrumentView.VOICES;
    }

    public override getTabText(index: number): string {
        return "Voice " + (index + 1);
    }

    /**
    The voice shown: 0 for the first one and 1 for the second one
    */
    public override getTab(): number {
        return this.tab;
    }

    public override setTab(inTab: number): void {
        if (inTab === this.tab) {
            return;
        }
        this.tab = inTab;
        // The envelopes of the other voice are not the ones of the note that plays
        this.monitor.stop();
    }

    public override isTabPlayed(index: number): boolean {
        return index === 0 || this.getInstrument().isDoubleVoice();
    }

    public getVoice(): FmVoice {
        return this.getInstrument().getVoice(this.tab);
    }

    /**
    Whether the voice shown is heard in the notes of the instrument
    */
    public isVoicePlayed(): boolean {
        return this.isTabPlayed(this.tab);
    }

    //= The notes ==============================================================

    protected override startMonitor(key: number): void {
        this.monitor.start(this.getInstrument(), this.tab, key);
    }

    protected override releaseMonitor(): void {
        this.monitor.release();
    }

    public override advanceMonitor(seconds: number): void {
        this.monitor.advance(seconds);
    }

    public override isMonitorActive(): boolean {
        return this.monitor.isActive();
    }

    public getMonitor(): FmVoiceMonitor {
        return this.monitor;
    }

    /**
    The pitch of the voice shown in the key shown, in semitones from the key 0
    */
    public getPitch(): number {
        return FmSynthesizer.pitchOf(this.getInstrument(), this.tab, this.getShownKey());
    }

    //= Where the diagram is ===================================================

    private getArrowWidth(): number {
        return this.isNarrow() ? FmInstrumentView.NARROW_ARROW_WIDTH : FmInstrumentView.ARROW_WIDTH;
    }

    /**
    The box of a column of the diagram: MODULATOR, CARRIER or, for the sound that both make, VOICE
    */
    public getColumnBox(section: FmInstrumentSection): PianoRollBox {
        const area = this.getDiagramBox();
        const column = Math.max(0.0, (area.getWidth() - 2.0 * this.getArrowWidth() - 4.0 * InstrumentView.GAP) / 3.0);
        const index = section === FmInstrumentSection.MODULATOR ? 0 : section === FmInstrumentSection.CARRIER ? 1 : 2;
        return InstrumentView.boxOf(
            area.getX() + 2.0 * InstrumentView.GAP + index * (column + this.getArrowWidth()),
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
        return InstrumentView.boxOf(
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
            InstrumentView.TITLE_HEIGHT -
            FmInstrumentPart.FIELDS * InstrumentView.FIELD_HEIGHT -
            InstrumentView.GAP;
        const part = section === FmInstrumentSection.VOICE ? free : 0.5 * (free - InstrumentView.GAP);
        return InstrumentView.boxOf(
            column.getX() + InstrumentView.GAP,
            column.getY() + InstrumentView.TITLE_HEIGHT,
            column.getWidth() - 2.0 * InstrumentView.GAP,
            part,
        );
    }

    /**
    The plot of the envelope of an operator, under its wave
    */
    public getEnvelopeBox(section: FmInstrumentSection): PianoRollBox {
        const above = this.getWaveBox(section);
        return InstrumentView.boxOf(
            above.getX(),
            above.getBottom() + InstrumentView.GAP,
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
            column.getBottom() - 2.0 - (FmInstrumentPart.FIELDS - field) * InstrumentView.FIELD_HEIGHT,
            Math.max(0.0, column.getWidth() - 4.0),
            InstrumentView.FIELD_HEIGHT,
        );
    }

    /**
    The line of the sound that has the offset of the key
    */
    public getKeyOffsetBox(): PianoRollBox {
        return this.getFieldBox(FmInstrumentSection.VOICE, 1);
    }

    protected override findElement(x: number, y: number): number {
        let element = FmInstrumentPart.ofInstrument();
        if (this.getFeedbackBox().contains(x, y)) {
            element = new FmInstrumentPart(FmInstrumentSection.FEEDBACK, this.tab, FmInstrumentPart.NONE);
        } else if (this.getKeyOffsetBox().contains(x, y)) {
            element = new FmInstrumentPart(FmInstrumentSection.KEY_OFFSET, this.tab, FmInstrumentPart.NONE);
        } else if (this.getColumnBox(FmInstrumentSection.VOICE).contains(x, y)) {
            element = new FmInstrumentPart(FmInstrumentSection.VOICE, this.tab, FmInstrumentPart.NONE);
        } else if (this.getColumnBox(FmInstrumentSection.MODULATOR).contains(x, y)) {
            element = new FmInstrumentPart(
                FmInstrumentSection.MODULATOR,
                this.tab,
                this.findField(FmInstrumentSection.MODULATOR, x, y),
            );
        } else if (this.getColumnBox(FmInstrumentSection.CARRIER).contains(x, y)) {
            element = new FmInstrumentPart(
                FmInstrumentSection.CARRIER,
                this.tab,
                this.findField(FmInstrumentSection.CARRIER, x, y),
            );
        }
        return element.getNumber();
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
                    GeneralMidi.getNoteName(this.getShownKey()) +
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
                    ? this.tab === 0
                        ? ""
                        : "This voice is not played"
                    : "Voice 2 at " + Math.round(100.0 * shown.getDetune()) + " cents";
            default:
                return "";
        }
    }

    protected override describeElement(number: number): string {
        const element = FmInstrumentPart.ofNumber(number);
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
