import { Controller } from "../../Controller.js";
import { FmInstrumentPart } from "../../../media/music/synthesis/FmInstrumentPart.js";
import type { FmInstrumentView } from "./FmInstrumentView.js";
import type { FmInstrumentViewListener } from "./FmInstrumentViewListener.js";
import { FmInstrumentViewPart } from "./FmInstrumentViewPart.js";
import { FmInstrumentViewPartKind } from "./FmInstrumentViewPartKind.js";
import { GeneralMidi } from "../../../media/music/GeneralMidi.js";
import { KeyEvent } from "../../KeyEvent.js";
import { MidiEvent } from "../../../media/music/MidiEvent.js";
import { MidiEventCommand } from "../../../media/music/MidiEventCommand.js";
import type { MidiLiveEngine } from "../../../media/music/MidiLiveEngine.js";
import { MouseEvent } from "../../MouseEvent.js";
import { PianoTypingKeys } from "../PianoTypingKeys.js";

/**
Port of `vsdk.toolkit.gui.music.fmsynthesis.FmInstrumentViewController`.

Joins an `FmInstrumentView` with the `MidiLiveEngine` that plays its notes: it takes the mouse and the keyboard events
of the toolkit, in pixels of the surface, and plays, chooses or scrolls as the part that they touch. The program that
has the surface only converts its events, and draws the view when a method gives true.

A key of the piano sounds while the pointer presses it, and dragging the pointer goes over the keys. The keyboard of the
computer plays two octaves (`PianoTypingKeys`); the left and right arrows move them an octave, and the up and down ones
go to the instrument before and to the next one.

Before each frame, `update` takes the moment of the note and the wave of what is heard to the view, and while
`isAnimated` is true there is another frame to draw.
*/
export class FmInstrumentViewController extends Controller {
    private static readonly VELOCITY = 110;
    private static readonly PROGRAM_CHANNEL = 0;
    /// The rows of the list that a click of the wheel moves
    private static readonly WHEEL_ROWS = 3;
    /// The highest sample of a silence
    private static readonly SILENT_SAMPLE = 0.0005;
    /// The seconds after a press in which its sound may be on its way
    private static readonly LATENCY = 0.5;

    private readonly view: FmInstrumentView;
    private readonly engine: MidiLiveEngine | null;
    private listener: FmInstrumentViewListener | null;
    private pressed: FmInstrumentViewPart;
    /// The key of the piano under the pointer that presses it, or -1
    private pointedKey: number;
    /// The key of the piano that each key of the keyboard of the computer plays, or -1
    private readonly typedKeys: number[];
    /// The channel where each key was played, which the release needs
    private readonly channels: number[];
    private grip: number;
    private lastSecond: number;
    private secondsSincePress: number;
    private heard: boolean;

    /**
    @param inEngine plays the notes, with a synthesizer of the bank of the view, or null for a view that is only seen
    */
    public constructor(inView: FmInstrumentView, inEngine: MidiLiveEngine) {
        super();
        this.view = inView;
        this.engine = inEngine;
        this.listener = null;
        this.pressed = FmInstrumentViewPart.of(FmInstrumentViewPartKind.NONE, -1);
        this.pointedKey = -1;
        this.typedKeys = new Array<number>(PianoTypingKeys.getSemitoneCount()).fill(0);
        for (let i = 0; i < this.typedKeys.length; i++) {
            this.typedKeys[i] = -1;
        }
        this.channels = new Array<number>(GeneralMidi.KEYS).fill(0);
        this.grip = 0.0;
        this.lastSecond = -1.0;
        this.secondsSincePress = FmInstrumentViewController.LATENCY;
        this.heard = false;
    }

    public getView(): FmInstrumentView {
        return this.view;
    }

    public setListener(inListener: FmInstrumentViewListener): void {
        this.listener = inListener;
    }

    /**
    Takes the view to a moment
    @param second the one of any clock that goes on
    */
    public update(second: number): void {
        const passed = this.lastSecond < 0.0 ? 0.0 : Math.max(0.0, second - this.lastSecond);
        this.lastSecond = second;
        this.secondsSincePress += passed;
        this.view.getMonitor().advance(passed);
        this.heard = false;
        if (this.engine === null) {
            return;
        }
        const wave = this.view.getWave();
        this.engine.readWave(wave);
        this.view.setWaveRate(this.engine.getSampleRate());
        for (let i = 0; i < wave.length; i++) {
            this.heard = this.heard || Math.abs(wave[i]!) > FmInstrumentViewController.SILENT_SAMPLE;
        }
    }

    /**
    Whether the view changes by itself
    */
    public isAnimated(): boolean {
        return (
            this.heard ||
            this.view.getMonitor().isActive() ||
            this.secondsSincePress < FmInstrumentViewController.LATENCY
        );
    }

    public dispose(): void {
        if (this.engine !== null) {
            this.engine.stop();
        }
    }

    //= The notes ==============================================================

    private pressKey(key: number): void {
        if (!this.view.hasSound(key) || this.view.isSounding(key)) {
            return;
        }
        if (!this.isAnimated()) {
            // The clock was not read while nothing moved
            this.lastSecond = -1.0;
        }
        this.view.pressKey(key);
        this.secondsSincePress = 0.0;
        this.channels[key] = this.view.isPercussion()
            ? GeneralMidi.PERCUSSION_CHANNEL
            : FmInstrumentViewController.PROGRAM_CHANNEL;
        if (this.engine === null) {
            return;
        }
        if (!this.view.isPercussion()) {
            this.engine.processEvent(
                MidiEvent.ofChannel(
                    0,
                    MidiEventCommand.PROGRAM_CHANGE,
                    FmInstrumentViewController.PROGRAM_CHANNEL,
                    this.view.getInstrumentIndex(),
                    0,
                ),
            );
        }
        this.engine.processEvent(
            MidiEvent.ofChannel(
                0,
                MidiEventCommand.NOTE_ON,
                this.channels[key],
                key,
                FmInstrumentViewController.VELOCITY,
            ),
        );
    }

    private releaseKey(key: number): void {
        if (key < 0 || !this.view.isSounding(key)) {
            return;
        }
        this.view.releaseKey(key);
        if (this.engine !== null) {
            this.engine.processEvent(MidiEvent.ofChannel(0, MidiEventCommand.NOTE_OFF, this.channels[key]!, key, 0));
        }
    }

    /**
    Releases every key, as when the surface does not receive the keyboard any more
    */
    public releaseKeys(): boolean {
        let released = false;
        for (let key = 0; key < GeneralMidi.KEYS; key++) {
            released = released || this.view.isSounding(key);
            this.releaseKey(key);
        }
        for (let i = 0; i < this.typedKeys.length; i++) {
            this.typedKeys[i] = -1;
        }
        this.pointedKey = -1;
        return released;
    }

    //= The instrument =========================================================

    /**
    Shows an instrument, or a part of it, and tells the listener
    */
    private pick(instrument: number, part: FmInstrumentPart): void {
        if (instrument < 0 || instrument >= this.view.getBank().getInstrumentCount()) {
            return;
        }
        this.view.select(instrument, part);
        if (this.listener !== null) {
            this.listener.instrumentPartPicked(instrument, part);
        }
    }

    private pickNeighbor(distance: number): void {
        const row = this.view.getInstrumentIndex() - this.view.getListStart() + distance;
        if (row >= 0 && row < this.view.getListSize()) {
            this.pick(this.view.getListStart() + row, FmInstrumentPart.ofInstrument());
        }
    }

    //= The events =============================================================

    public processMousePressedEvent(e: MouseEvent): boolean {
        if (e.getButton() !== MouseEvent.BUTTON1) {
            return false;
        }
        this.pressed = this.view.findPart(e.getX(), e.getY());
        if (this.pressed.getKind() === FmInstrumentViewPartKind.KEY) {
            this.pointedKey = this.pressed.getIndex();
            this.pressKey(this.pointedKey);
        } else if (this.pressed.getKind() === FmInstrumentViewPartKind.LIST_SCROLL) {
            // The thumb is taken where it is pressed; a press out of it brings its middle to the pointer
            const thumb = this.view.getListThumbBox();
            this.grip = thumb.contains(e.getX(), e.getY()) ? e.getY() - thumb.getY() : 0.5 * thumb.getHeight();
            this.view.moveListThumb(e.getY() - this.grip);
        }
        return true;
    }

    public processMouseDraggedEvent(e: MouseEvent): boolean {
        if (this.pressed.getKind() === FmInstrumentViewPartKind.LIST_SCROLL) {
            this.view.moveListThumb(e.getY() - this.grip);
            return true;
        }
        if (this.pressed.getKind() !== FmInstrumentViewPartKind.KEY) {
            return false;
        }
        const part = this.view.findPart(e.getX(), e.getY());
        const key = part.getKind() === FmInstrumentViewPartKind.KEY ? part.getIndex() : -1;
        if (key === this.pointedKey) {
            return false;
        }
        this.releaseKey(this.pointedKey);
        this.pointedKey = key;
        this.pressKey(key);
        this.view.setHovered(part);
        return true;
    }

    public processMouseReleasedEvent(e: MouseEvent): boolean {
        const part = this.pressed;
        this.pressed = FmInstrumentViewPart.of(FmInstrumentViewPartKind.NONE, -1);
        if (part.getKind() === FmInstrumentViewPartKind.KEY) {
            this.releaseKey(this.pointedKey);
            this.pointedKey = -1;
            return true;
        }
        if (
            part.getKind() === FmInstrumentViewPartKind.NONE ||
            !this.view.findPart(e.getX(), e.getY()).isSameAs(part)
        ) {
            return false;
        }
        this.click(part);
        return true;
    }

    private click(part: FmInstrumentViewPart): void {
        switch (part.getKind()) {
            case FmInstrumentViewPartKind.PROGRAMS:
                if (this.view.isPercussion()) {
                    this.pick(0, FmInstrumentPart.ofInstrument());
                }
                break;
            case FmInstrumentViewPartKind.PERCUSSIONS:
                if (!this.view.isPercussion()) {
                    this.pick(this.view.getBank().getProgramCount(), FmInstrumentPart.ofInstrument());
                }
                break;
            case FmInstrumentViewPartKind.PREVIOUS:
                this.pickNeighbor(-1);
                break;
            case FmInstrumentViewPartKind.NEXT:
                this.pickNeighbor(1);
                break;
            case FmInstrumentViewPartKind.INSTRUMENT:
                this.pick(part.getIndex(), FmInstrumentPart.ofInstrument());
                break;
            case FmInstrumentViewPartKind.VOICE:
                this.view.setVoice(part.getIndex());
                break;
            case FmInstrumentViewPartKind.DIAGRAM:
                this.pick(this.view.getInstrumentIndex(), part.getElement());
                break;
            case FmInstrumentViewPartKind.OCTAVE_DOWN:
                this.view.moveTypingOctave(-1);
                break;
            case FmInstrumentViewPartKind.OCTAVE_UP:
                this.view.moveTypingOctave(1);
                break;
            default:
                break;
        }
    }

    public processMouseMovedEvent(e: MouseEvent): boolean {
        const part = this.view.findPart(e.getX(), e.getY());
        if (part.isSameAs(this.view.getHovered())) {
            return false;
        }
        this.view.setHovered(part);
        return true;
    }

    /**
    The clicks of the event are positive towards the user
    */
    public processMouseWheelEvent(e: MouseEvent): boolean {
        if (
            e.getClicks() === 0 ||
            e.getY() >= this.view.getMiddle() ||
            e.getX() >= this.view.getListScrollBox().getRight()
        ) {
            return false;
        }
        this.view.setFirstRow(this.view.getFirstRow() + FmInstrumentViewController.WHEEL_ROWS * e.getClicks());
        return true;
    }

    /**
    A key that is held may come many times: only the first one plays
    */
    public processKeyPressedEvent(e: KeyEvent): boolean {
        switch (e.keycode) {
            case KeyEvent.KEY_LEFT:
                this.view.moveTypingOctave(-1);
                return true;
            case KeyEvent.KEY_RIGHT:
                this.view.moveTypingOctave(1);
                return true;
            case KeyEvent.KEY_UP:
                this.pickNeighbor(-1);
                return true;
            case KeyEvent.KEY_DOWN:
                this.pickNeighbor(1);
                return true;
            default:
                break;
        }
        const semitone = PianoTypingKeys.findSemitone(e);
        if (semitone < 0) {
            return false;
        }
        if (this.typedKeys[semitone]! < 0) {
            const key = this.view.getTypingOctave() + semitone;
            if (key < GeneralMidi.KEYS) {
                this.typedKeys[semitone] = key;
                this.pressKey(key);
            }
        }
        return true;
    }

    public processKeyReleasedEvent(e: KeyEvent): boolean {
        const semitone = PianoTypingKeys.findSemitone(e);
        if (semitone < 0 || this.typedKeys[semitone]! < 0) {
            return false;
        }
        this.releaseKey(this.typedKeys[semitone]!);
        this.typedKeys[semitone] = -1;
        return true;
    }
}
