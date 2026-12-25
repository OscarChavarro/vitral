import { ArrayList } from "../../../../../java/util/ArrayList.js";
import { GeneralMidi } from "../../../media/music/GeneralMidi.js";
import { InstrumentView } from "../InstrumentView.js";
import type { PianoRollBox } from "../pianoroll/PianoRollBox.js";
import { SampledEnvelope } from "../../../media/music/synthesis/SampledEnvelope.js";
import type { SampledInstrument } from "../../../media/music/synthesis/SampledInstrument.js";
import { SampledInstrumentBank } from "../../../media/music/synthesis/SampledInstrumentBank.js";
import type { SampledInstrumentMap } from "../../../media/music/synthesis/SampledInstrumentMap.js";
import { SampledInstrumentPart } from "../../../media/music/synthesis/SampledInstrumentPart.js";
import { SampledInstrumentSection } from "../../../media/music/synthesis/SampledInstrumentSection.js";
import type { SampledRegion } from "../../../media/music/synthesis/SampledRegion.js";
import { SampledRegionText } from "../../../media/music/synthesis/SampledRegionText.js";
import { SampledVoiceMonitor } from "../../../media/music/synthesis/SampledVoiceMonitor.js";

/**
Port of `vsdk.toolkit.gui.music.sampledsynthesis.SampledInstrumentView`.

The `InstrumentView` of a `SampledInstrumentMap`, such as the one of the patches of the Gravis UltraSound, which shows
how an instrument of recorded sounds works. Over the diagram are its regions, each one in the keys that play it, and the
diagram has three columns of the region chosen:
- what was recorded: all of its samples, with the loop marked, and the loop on its own.
- how it changes along a note: its envelope, with the key pressed and after it is released, its tremolo and its vibrato.
- what is heard with the key shown: some milliseconds of it, at their pitch and their loudness.

While a note plays, marks go over the samples and the envelope. The elements are the numbers of `SampledInstrumentPart`.
`SampledInstrumentViewPainter` gives what to draw.

The instruments come one by one (`addInstrument`), since each one is a file: who has the files asks for the ones of
`getMissingFiles` each time that the instrument shown changes, and tells the ones that can not be read (`refuseFile`).
*/
export class SampledInstrumentView extends InstrumentView {
    /// The columns of the diagram
    public static readonly RECORDING = 0;
    public static readonly ENVELOPE = 1;
    public static readonly SOUND = 2;
    public static readonly COLUMNS = 3;
    /// The lines of text of a column
    public static readonly LINES = 5;

    /// The seconds that the envelope is drawn with the key pressed, and after it is released
    public static readonly PRESSED_SECONDS = 1.5;
    public static readonly RELEASED_SECONDS = 1.0;
    /// The seconds of the plots of the tremolo and the vibrato, of the start of a region without a loop, and of what is
    /// heard
    public static readonly OSCILLATION_SECONDS = 2.0;
    public static readonly START_SECONDS = 0.02;
    public static readonly HEARD_SECONDS = 0.02;

    private static readonly REGIONS_HEIGHT = 24.0;
    /// The keys at the sides of the place of the regions
    private static readonly LOWEST_KEY = 12.0;
    private static readonly HIGHEST_KEY = 120.0;
    private static readonly SMALLEST_REGION = 6.0;
    private static readonly COLUMN_TITLES = ["Recording", "Along the note", "Sound of the key"];
    private static readonly LINE_TITLES = [
        ["Recorded", "Samples", "Rate", "Loop", "Loop pitch"],
        ["Attack", "Held", "Release", "Tremolo", "Vibrato"],
        ["Key", "Speed", "Keys", "Scale", "Balance"],
    ];
    private static readonly LINE_SECTIONS = [
        [
            SampledInstrumentSection.ROOT,
            SampledInstrumentSection.SAMPLES,
            SampledInstrumentSection.RATE,
            SampledInstrumentSection.LOOP,
            SampledInstrumentSection.LOOP,
        ],
        [
            SampledInstrumentSection.ENVELOPE,
            SampledInstrumentSection.ENVELOPE,
            SampledInstrumentSection.ENVELOPE,
            SampledInstrumentSection.TREMOLO,
            SampledInstrumentSection.VIBRATO,
        ],
        [
            SampledInstrumentSection.REGION,
            SampledInstrumentSection.REGION,
            SampledInstrumentSection.KEYS,
            SampledInstrumentSection.SCALE,
            SampledInstrumentSection.BALANCE,
        ],
    ];

    private readonly bank: SampledInstrumentBank;
    private readonly refusedFiles: ArrayList<string>;
    private readonly extension: string;
    private firstPercussionKey: number;
    private percussionCount: number;
    private regionIndex: number;
    private selected: SampledInstrumentPart;
    private readonly monitor: SampledVoiceMonitor;

    /**
    @param map the instruments, without any of them yet
    @param inExtension the one of the files of the map, with its dot
    */
    public constructor(map: SampledInstrumentMap, inExtension: string, inTitle: string) {
        super(inTitle);
        this.bank = new SampledInstrumentBank(map);
        this.refusedFiles = new ArrayList<string>();
        this.extension = inExtension;
        this.firstPercussionKey = 0;
        this.percussionCount = 0;
        for (let key = GeneralMidi.KEYS - 1; key >= 0; key--) {
            if (map.getPercussionFile(key) !== "") {
                this.percussionCount =
                    this.percussionCount === 0 ? 1 : this.firstPercussionKey - key + this.percussionCount;
                this.firstPercussionKey = key;
            }
        }
        this.regionIndex = 0;
        this.selected = SampledInstrumentPart.ofInstrument();
        this.monitor = new SampledVoiceMonitor();
    }

    //= The files ==============================================================

    public getBank(): SampledInstrumentBank {
        return this.bank;
    }

    /**
    The file of an instrument, without its extension, or an empty text
    */
    public getFile(index: number): string {
        return index < GeneralMidi.PROGRAMS
            ? this.bank.getMap().getProgramFile(index)
            : this.bank.getMap().getPercussionFile(this.firstPercussionKey + index - GeneralMidi.PROGRAMS);
    }

    /**
    The index of the first instrument that a file plays, or -1
    */
    public findInstrument(file: string): number {
        for (let i = 0; i < this.getInstrumentCount(); i++) {
            if (file !== "" && this.getFile(i).toLowerCase() === file.toLowerCase()) {
                return i;
            }
        }
        return -1;
    }

    /**
    The files that are needed and are not there: the one of the program shown, or the ones of the whole percussion,
    whose keys play all of them, with the one of the instrument shown first
    */
    public getMissingFiles(): ArrayList<string> {
        const files = new ArrayList<string>();
        this.addMissing(files, this.getFile(this.getInstrumentIndex()));
        for (let i = 0; this.isPercussion() && i < this.percussionCount; i++) {
            this.addMissing(files, this.getFile(GeneralMidi.PROGRAMS + i));
        }
        return files;
    }

    private addMissing(files: ArrayList<string>, file: string): void {
        if (file !== "" && !this.bank.hasFile(file) && !this.refusedFiles.contains(file) && !files.contains(file)) {
            files.add(file);
        }
    }

    /**
    The instrument of a file that was missing
    */
    /// OWN: `instrument`: ownership passes to `bank`; released here when the bank already has the file, or with the
    /// bank
    public addInstrument(file: string, instrument: SampledInstrument): void {
        if (this.bank.hasFile(file)) {
            return;
        }
        this.bank.addInstrument(file, instrument);
        if (this.getInstrument() === instrument) {
            this.regionIndex = instrument.getRegionIndexOfKey(this.getShownKey());
        }
    }

    /**
    A file that can not be read: its instruments do not sound
    */
    public refuseFile(file: string): void {
        this.refusedFiles.add(file);
    }

    //= The instruments ========================================================

    public override getProgramCount(): number {
        return GeneralMidi.PROGRAMS;
    }

    public override getPercussionCount(): number {
        return this.percussionCount;
    }

    public override getFirstPercussionKey(): number {
        return this.firstPercussionKey;
    }

    public override hasPercussion(key: number): boolean {
        return this.bank.getPercussion(key) !== null;
    }

    /**
    The name that General MIDI gives to it, or the one of its file
    */
    public override getInstrumentName(index: number): string {
        const file = this.getFile(index);
        const name =
            index < GeneralMidi.PROGRAMS
                ? GeneralMidi.getProgramName(index)
                : GeneralMidi.getPercussionName(this.firstPercussionKey + index - GeneralMidi.PROGRAMS);
        return file === "" ? "-" : name === "" ? file : name;
    }

    public override getInstrumentTitle(): string {
        const file = this.getFile(this.getInstrumentIndex());
        /// BORROW: result of `SampledInstrumentView.getInstrument`; valid in this function
        const shownRef = this.getInstrument();
        return (
            super.getInstrumentTitle() +
            (file === "" ? "" : ": " + file + this.extension) +
            (shownRef === null
                ? ""
                : ", " + shownRef.getRegionCount() + (shownRef.getRegionCount() === 1 ? " sound" : " sounds"))
        );
    }

    /**
    The instrument shown, or null when its file is not there
    */
    /// BORROW (return): result of `SampledInstrumentBank.getPercussion`, result of `SampledInstrumentBank.getProgram`
    public getInstrument(): SampledInstrument | null {
        return this.isPercussion()
            ? this.bank.getPercussion(this.getPercussionKey())
            : this.bank.getProgram(this.getInstrumentIndex());
    }

    /**
    Why there is no instrument to show
    */
    public getMissingText(): string {
        const file = this.getFile(this.getInstrumentIndex());
        return file === ""
            ? "No file plays this instrument"
            : this.refusedFiles.contains(file)
              ? file + this.extension + " could not be read"
              : "Reading " + file + this.extension + "...";
    }

    public override hasSound(key: number): boolean {
        return super.hasSound(key) && (this.isPercussion() || this.getInstrument() !== null);
    }

    protected override showInstrument(): void {
        this.monitor.stop();
        /// BORROW: result of `SampledInstrumentView.getInstrument`; valid in this function
        const shownRef = this.getInstrument();
        this.regionIndex = shownRef === null ? 0 : shownRef.getRegionIndexOfKey(this.getShownKey());
    }

    /**
    Shows an instrument, and the region of the part selected in it
    */
    public select(instrument: number, part: SampledInstrumentPart): void {
        this.selectElement(instrument, part.getNumber());
    }

    protected override showElement(element: number): void {
        this.selected = SampledInstrumentPart.ofNumber(element);
        /// BORROW: result of `SampledInstrumentView.getInstrument`; valid in this function
        const shownRef = this.getInstrument();
        const region = this.selected.getRegion();
        if (shownRef === null || region < 0 || region >= shownRef.getRegionCount() || region === this.regionIndex) {
            return;
        }
        this.regionIndex = region;
        this.monitor.stop();
        if (!this.isPercussion() && shownRef.getRegionIndexOfKey(this.getShownKey()) !== region) {
            const chosen = shownRef.getRegion(region);
            const pitch = Math.max(
                Math.ceil(chosen.getLowPitch()),
                Math.min(Math.floor(chosen.getHighPitch()), Math.round(chosen.getRootPitch())),
            );
            this.setShownKey(Math.trunc(Math.max(0.0, Math.min(GeneralMidi.KEYS - 1.0, pitch))));
        }
    }

    /**
    The part of the instrument shown as selected
    */
    public getSelected(): SampledInstrumentPart {
        return this.selected;
    }

    public getRegionIndex(): number {
        return this.regionIndex;
    }

    /**
    The region shown, or null when its file is not there
    */
    /// BORROW (return): result of `SampledInstrument.getRegion`
    public getRegion(): SampledRegion | null {
        /// BORROW: result of `SampledInstrumentView.getInstrument`; valid in this function
        const shownRef = this.getInstrument();
        return shownRef === null ? null : shownRef.getRegion(this.regionIndex);
    }

    public override getTabCount(): number {
        return 0;
    }

    public override getTabText(_tab: number): string {
        return "";
    }

    public override getTab(): number {
        return 0;
    }

    public override setTab(_tab: number): void {}

    public override isTabPlayed(_tab: number): boolean {
        return true;
    }

    //= The notes ==============================================================

    protected override startMonitor(key: number): void {
        /// BORROW: result of `SampledInstrumentView.getInstrument`; valid in this function
        const shownRef = this.getInstrument();
        if (shownRef === null) {
            return;
        }
        const played = shownRef.getRegionIndexOfKey(key);
        if (played !== this.regionIndex) {
            this.regionIndex = played;
            this.selected = SampledInstrumentPart.ofInstrument();
        }
        this.monitor.start(this.getRegion()!, key, this.isPercussion());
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

    public getMonitor(): SampledVoiceMonitor {
        return this.monitor;
    }

    //= Where the diagram is ===================================================

    /**
    The place of the regions, from LOWEST_KEY to HIGHEST_KEY
    */
    public getRegionsBox(): PianoRollBox {
        const area = this.getDiagramBox();
        return InstrumentView.boxOf(
            area.getX() + 2.0 * InstrumentView.GAP,
            area.getY() + InstrumentView.GAP,
            area.getWidth() - 4.0 * InstrumentView.GAP,
            SampledInstrumentView.REGIONS_HEIGHT,
        );
    }

    /**
    Where a pitch is over the place of the regions
    */
    public getPitchX(pitch: number): number {
        const box = this.getRegionsBox();
        return (
            box.getX() +
            box.getWidth() *
                Math.max(
                    0.0,
                    Math.min(
                        1.0,
                        (pitch - SampledInstrumentView.LOWEST_KEY) /
                            (SampledInstrumentView.HIGHEST_KEY - SampledInstrumentView.LOWEST_KEY),
                    ),
                )
        );
    }

    /**
    The place of a region of the instrument shown: from its lowest key to its highest one
    */
    public getRegionBox(index: number): PianoRollBox {
        const box = this.getRegionsBox();
        const region = this.getInstrument()!.getRegion(index);
        const right = Math.max(
            this.getPitchX(region.getHighPitch()),
            box.getX() + SampledInstrumentView.SMALLEST_REGION,
        );
        const left = Math.min(this.getPitchX(region.getLowPitch()), right - SampledInstrumentView.SMALLEST_REGION);
        return InstrumentView.boxOf(left, box.getY(), right - left, box.getHeight());
    }

    /**
    @param column RECORDING, ENVELOPE or SOUND
    */
    public getColumnBox(column: number): PianoRollBox {
        const area = this.getDiagramBox();
        const top = this.getRegionsBox().getBottom() + InstrumentView.GAP;
        const columnWidth = Math.max(
            0.0,
            (area.getWidth() - (SampledInstrumentView.COLUMNS + 3.0) * InstrumentView.GAP) /
                SampledInstrumentView.COLUMNS,
        );
        return InstrumentView.boxOf(
            area.getX() + 2.0 * InstrumentView.GAP + column * (columnWidth + InstrumentView.GAP),
            top,
            columnWidth,
            area.getBottom() - top - InstrumentView.GAP,
        );
    }

    /**
    The plots of a column, under its title: all of them in one box
    */
    private getPlotsBox(column: number): PianoRollBox {
        const box = this.getColumnBox(column);
        return InstrumentView.boxOf(
            box.getX() + InstrumentView.GAP,
            box.getY() + InstrumentView.TITLE_HEIGHT,
            box.getWidth() - 2.0 * InstrumentView.GAP,
            box.getHeight() -
                InstrumentView.TITLE_HEIGHT -
                SampledInstrumentView.LINES * InstrumentView.FIELD_HEIGHT -
                InstrumentView.GAP,
        );
    }

    private getPlotBox(column: number, row: number): PianoRollBox {
        const plots = this.getPlotsBox(column);
        const plotHeight = 0.5 * (plots.getHeight() - InstrumentView.GAP);
        return InstrumentView.boxOf(
            plots.getX(),
            plots.getY() + row * (plotHeight + InstrumentView.GAP),
            plots.getWidth(),
            plotHeight,
        );
    }

    public getSamplesBox(): PianoRollBox {
        return this.getPlotBox(SampledInstrumentView.RECORDING, 0);
    }

    public getLoopBox(): PianoRollBox {
        return this.getPlotBox(SampledInstrumentView.RECORDING, 1);
    }

    public getEnvelopeBox(): PianoRollBox {
        return this.getPlotBox(SampledInstrumentView.ENVELOPE, 0);
    }

    private getHalfBox(half: number): PianoRollBox {
        const box = this.getPlotBox(SampledInstrumentView.ENVELOPE, 1);
        const halfWidth = 0.5 * (box.getWidth() - InstrumentView.GAP);
        return InstrumentView.boxOf(
            box.getX() + half * (halfWidth + InstrumentView.GAP),
            box.getY(),
            halfWidth,
            box.getHeight(),
        );
    }

    public getTremoloBox(): PianoRollBox {
        return this.getHalfBox(0);
    }

    public getVibratoBox(): PianoRollBox {
        return this.getHalfBox(1);
    }

    /**
    The plot of what is heard of the region with the key shown
    */
    public getHeardBox(): PianoRollBox {
        return this.getPlotsBox(SampledInstrumentView.SOUND);
    }

    public getLineBox(column: number, line: number): PianoRollBox {
        const box = this.getColumnBox(column);
        return InstrumentView.boxOf(
            box.getX() + 2.0,
            box.getBottom() - 2.0 - (SampledInstrumentView.LINES - line) * InstrumentView.FIELD_HEIGHT,
            box.getWidth() - 4.0,
            InstrumentView.FIELD_HEIGHT,
        );
    }

    protected override findElement(x: number, y: number): number {
        /// BORROW: result of `SampledInstrumentView.getInstrument`; valid in this function
        const shownRef = this.getInstrument();
        if (shownRef === null) {
            return InstrumentView.WHOLE_INSTRUMENT;
        }
        for (let i = 0; i < shownRef.getRegionCount(); i++) {
            if (this.getRegionBox(i).contains(x, y)) {
                return new SampledInstrumentPart(SampledInstrumentSection.REGION, i).getNumber();
            }
        }
        for (let column = 0; column < SampledInstrumentView.COLUMNS; column++) {
            if (this.getColumnBox(column).contains(x, y)) {
                return new SampledInstrumentPart(this.findSection(column, x, y), this.regionIndex).getNumber();
            }
        }
        return InstrumentView.WHOLE_INSTRUMENT;
    }

    private findSection(column: number, x: number, y: number): SampledInstrumentSection {
        for (let line = 0; line < SampledInstrumentView.LINES; line++) {
            if (this.getLineBox(column, line).contains(x, y)) {
                return SampledInstrumentView.LINE_SECTIONS[column]![line]!;
            }
        }
        if (this.getSamplesBox().contains(x, y)) {
            return SampledInstrumentSection.SAMPLES;
        }
        if (this.getLoopBox().contains(x, y)) {
            return SampledInstrumentSection.LOOP;
        }
        if (this.getEnvelopeBox().contains(x, y)) {
            return SampledInstrumentSection.ENVELOPE;
        }
        if (this.getTremoloBox().contains(x, y)) {
            return SampledInstrumentSection.TREMOLO;
        }
        return this.getVibratoBox().contains(x, y) ? SampledInstrumentSection.VIBRATO : SampledInstrumentSection.REGION;
    }

    //= Texts ==================================================================

    public static getColumnTitle(column: number): string {
        return SampledInstrumentView.COLUMN_TITLES[column]!;
    }

    public static getLineTitle(column: number, line: number): string {
        return SampledInstrumentView.LINE_TITLES[column]![line]!;
    }

    public static getLineSection(column: number, line: number): SampledInstrumentSection {
        return SampledInstrumentView.LINE_SECTIONS[column]![line]!;
    }

    /**
    A line of a column, for a region that is there
    */
    public getLineText(column: number, line: number): string {
        const region = this.getRegion();
        return column === SampledInstrumentView.RECORDING
            ? SampledInstrumentView.getRecordingText(region!, line)
            : column === SampledInstrumentView.ENVELOPE
              ? this.getEnvelopeText(region!, line)
              : this.getSoundText(region!, line);
    }

    private static getRecordingText(region: SampledRegion, line: number): string {
        const rate = region.getSampleRate();
        switch (line) {
            case 0:
                return (
                    SampledRegionText.describePitch(region.getRootPitch()) +
                    ", " +
                    SampledRegionText.describeFrequency(region.getRootPitch())
                );
            case 1:
                return (
                    region.getSamples().length +
                    ", " +
                    SampledRegionText.describeTime(region.getSamples().length / rate)
                );
            case 2:
                return region.getSampleRate() + " Hz";
            case 3:
                return !region.hasLoop()
                    ? "none: it is heard once"
                    : SampledRegionText.describeNumber(region.getLoopStart(), 1) +
                          " to " +
                          SampledRegionText.describeNumber(region.getLoopEnd(), 1) +
                          (region.isLoopedBothWays() ? ", both ways" : "");
            default:
                return !region.hasLoop()
                    ? "-"
                    : "each " + SampledRegionText.describeNumber((1000.0 * region.getLoopLength()) / rate, 1) + " ms";
        }
    }

    private getEnvelopeText(region: SampledRegion, line: number): string {
        const envelope = region.getEnvelope();
        switch (line) {
            case 0:
                return (
                    SampledRegionText.describeLoss(envelope.getLevel(0)) +
                    " in " +
                    SampledRegionText.describeTime(
                        SampledInstrumentView.timeTo(envelope, SampledEnvelope.SILENCE, 0, 0),
                    )
                );
            case 1:
                return envelope.isHeld()
                    ? "at " +
                          SampledRegionText.describeLoss(envelope.getLevel(SampledEnvelope.HELD_LEVEL)) +
                          " from " +
                          SampledRegionText.describeTime(
                              SampledInstrumentView.timeTo(
                                  envelope,
                                  SampledEnvelope.SILENCE,
                                  0,
                                  SampledEnvelope.HELD_LEVEL,
                              ),
                          )
                    : "no, it goes on";
            case 2:
                return !SampledVoiceMonitor.endsWithKey(region, this.isPercussion())
                    ? "not heard: it plays to its end"
                    : "silence in " +
                          SampledRegionText.describeTime(
                              SampledInstrumentView.timeTo(
                                  envelope,
                                  envelope.getLevel(SampledEnvelope.HELD_LEVEL),
                                  SampledEnvelope.RELEASED_LEVEL,
                                  SampledEnvelope.LEVELS - 1,
                              ),
                          );
            case 3:
                return SampledRegionText.describeOscillation(region.getTremolo(), false);
            default:
                return SampledRegionText.describeOscillation(region.getVibrato(), true);
        }
    }

    /**
    The seconds of the way through some levels, until one that is silence
    @param loss the one where it starts
    */
    private static timeTo(envelope: SampledEnvelope, loss: number, firstLevel: number, lastLevel: number): number {
        let from = loss;
        let seconds = 0.0;
        for (let i = firstLevel; i <= lastLevel; i++) {
            const way = Math.abs(envelope.getLevel(i) - from);
            seconds += way === 0.0 || envelope.getSpeed(i) === 0.0 ? 0.0 : way / envelope.getSpeed(i);
            from = envelope.getLevel(i);
            if (firstLevel > 0 && from >= SampledEnvelope.UNHEARD) {
                break;
            }
        }
        return seconds;
    }

    private getSoundText(region: SampledRegion, line: number): string {
        const key = this.getShownKey();
        switch (line) {
            case 0:
                return (
                    GeneralMidi.getNoteName(key) +
                    " sounds " +
                    SampledRegionText.describePitch(region.pitchOf(key)) +
                    ", " +
                    SampledRegionText.describeFrequency(region.pitchOf(key))
                );
            case 1:
                return (
                    SampledRegionText.describeNumber(
                        SampledVoiceMonitor.speedOf(region, key) / region.getSampleRate(),
                        3,
                    ) + " times the recording"
                );
            case 2:
                return (
                    SampledRegionText.describePitch(region.getLowPitch()) +
                    " to " +
                    SampledRegionText.describePitch(region.getHighPitch())
                );
            case 3:
                return SampledRegionText.describeScale(region.getScale());
            default:
                return SampledRegionText.describeBalance(region.getBalance());
        }
    }

    protected override describeElement(number: number): string {
        const element = SampledInstrumentPart.ofNumber(number);
        switch (element.getSection()) {
            case SampledInstrumentSection.REGION:
                return (
                    "Sound " +
                    (element.getRegion() + 1) +
                    " of " +
                    this.getInstrument()!.getRegionCount() +
                    ", recorded at " +
                    SampledRegionText.describePitch(this.getInstrument()!.getRegion(element.getRegion()).getRootPitch())
                );
            case SampledInstrumentSection.ROOT:
                return "The pitch of the samples at their rate";
            case SampledInstrumentSection.SAMPLES:
                return "What was recorded, in samples of 16 bits";
            case SampledInstrumentSection.RATE:
                return "The samples of a second of the recording";
            case SampledInstrumentSection.LOOP:
                return this.getRegion()!.hasLoop()
                    ? "The end of the recording, played again and again while the note is heard"
                    : "The start of the recording, which has no loop";
            case SampledInstrumentView.ENVELOPE:
                return "The loudness with the key pressed, and after it is released";
            case SampledInstrumentSection.TREMOLO:
                return "A slow change of the loudness";
            case SampledInstrumentSection.VIBRATO:
                return "A slow change of the pitch";
            case SampledInstrumentSection.KEYS:
                return "The keys that play this sound";
            case SampledInstrumentSection.SCALE:
                return "How the pitch changes from a key to the next one";
            case SampledInstrumentSection.BALANCE:
                return "Where it is heard, from left to right";
            default:
                return "";
        }
    }
}
