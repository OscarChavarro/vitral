import { Controller } from "../Controller.js";
import { GeneralMidi } from "../../media/music/GeneralMidi.js";
import { InstrumentView } from "./InstrumentView.js";
import type { InstrumentViewListener } from "./InstrumentViewListener.js";
import { InstrumentViewPart } from "./InstrumentViewPart.js";
import { InstrumentViewPartKind } from "./InstrumentViewPartKind.js";
import { KeyEvent } from "../KeyEvent.js";
import { MidiEvent } from "../../media/music/MidiEvent.js";
import { MidiEventCommand } from "../../media/music/MidiEventCommand.js";
import type { MidiLiveEngine } from "../../media/music/MidiLiveEngine.js";
import { MouseEvent } from "../MouseEvent.js";
import { PianoTypingKeys } from "./PianoTypingKeys.js";

/**
Port of `vsdk.toolkit.gui.music.InstrumentViewController`.

Joins an `InstrumentView` with the `MidiLiveEngine` that plays its notes: it takes the mouse and the keyboard events
of the toolkit, in pixels of the surface, and plays, chooses or scrolls as the part that they touch. The program that
has the surface only converts its events, and draws the view when a method gives true.

A key of the piano sounds while the pointer presses it, and dragging the pointer goes over the keys. The keyboard of the
computer plays two octaves (`PianoTypingKeys`); the left and right arrows move them an octave, and the up and down ones
go to the instrument before and to the next one.

Before each frame, `update` takes the moment of the note and the wave of what is heard to the view, and while
`isAnimated` is true there is another frame to draw.
*/
export class InstrumentViewController extends Controller {
    private static readonly VELOCITY = 110;
    private static readonly PROGRAM_CHANNEL = 0;
    /// The rows of the list that a click of the wheel moves
    private static readonly WHEEL_ROWS = 3;
    /// The highest sample of a silence
    private static readonly SILENT_SAMPLE = 0.0005;
    /// The seconds after a press in which its sound may be on its way
    private static readonly LATENCY = 0.5;

    private readonly view: InstrumentView;
    /// BORROW: engine of the caller, may be null; must outlive this controller
    private readonly engineRef: MidiLiveEngine | null;
    /// BORROW: listener of the caller, may be null; must outlive this controller or be replaced before
    private listenerRef: InstrumentViewListener | null;
    private pressed: InstrumentViewPart;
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
    @param inEngineRef plays the notes, with a synthesizer that has the instruments of the view, or null for a view that is
    only seen
    */
    /// BORROW: `inEngineRef`: kept in attribute `engineRef`
    public constructor(inView: InstrumentView, inEngineRef: MidiLiveEngine | null) {
        super();
        this.view = inView;
        this.engineRef = inEngineRef;
        this.listenerRef = null;
        this.pressed = InstrumentViewPart.of(InstrumentViewPartKind.NONE, -1);
        this.pointedKey = -1;
        this.typedKeys = new Array<number>(PianoTypingKeys.getSemitoneCount()).fill(0);
        for (let i = 0; i < this.typedKeys.length; i++) {
            this.typedKeys[i] = -1;
        }
        this.channels = new Array<number>(GeneralMidi.KEYS).fill(0);
        this.grip = 0.0;
        this.lastSecond = -1.0;
        this.secondsSincePress = InstrumentViewController.LATENCY;
        this.heard = false;
    }

    public getView(): InstrumentView {
        return this.view;
    }

    /// BORROW: `inListenerRef`: kept in attribute `listenerRef`
    public setListener(inListenerRef: InstrumentViewListener | null): void {
        this.listenerRef = inListenerRef;
    }

    /**
    Takes the view to a moment
    @param second the one of any clock that goes on
    */
    public update(second: number): void {
        const passed = this.lastSecond < 0.0 ? 0.0 : Math.max(0.0, second - this.lastSecond);
        this.lastSecond = second;
        this.secondsSincePress += passed;
        this.view.advanceMonitor(passed);
        this.heard = false;
        if (this.engineRef === null) {
            return;
        }
        /// BORROW: result of `InstrumentView.getWave`; valid in this function
        const waveRef = this.view.getWave();
        this.engineRef.readWave(waveRef);
        this.view.setWaveRate(this.engineRef.getSampleRate());
        for (let i = 0; i < waveRef.length; i++) {
            this.heard = this.heard || Math.abs(waveRef[i]!) > InstrumentViewController.SILENT_SAMPLE;
        }
    }

    /**
    Whether the view changes by itself
    */
    public isAnimated(): boolean {
        return this.heard || this.view.isMonitorActive() || this.secondsSincePress < InstrumentViewController.LATENCY;
    }

    public dispose(): void {
        if (this.engineRef !== null) {
            this.engineRef.stop();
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
            : InstrumentViewController.PROGRAM_CHANNEL;
        if (this.engineRef === null) {
            return;
        }
        if (!this.view.isPercussion()) {
            this.engineRef.processEvent(
                MidiEvent.ofChannel(
                    0,
                    MidiEventCommand.PROGRAM_CHANGE,
                    InstrumentViewController.PROGRAM_CHANNEL,
                    this.view.getInstrumentIndex(),
                    0,
                ),
            );
        }
        this.engineRef.processEvent(
            MidiEvent.ofChannel(
                0,
                MidiEventCommand.NOTE_ON,
                this.channels[key]!,
                key,
                InstrumentViewController.VELOCITY,
            ),
        );
    }

    private releaseKey(key: number): void {
        if (key < 0 || !this.view.isSounding(key)) {
            return;
        }
        this.view.releaseKey(key);
        if (this.engineRef !== null) {
            this.engineRef.processEvent(MidiEvent.ofChannel(0, MidiEventCommand.NOTE_OFF, this.channels[key]!, key, 0));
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
    private pick(instrument: number, element: number): void {
        if (instrument < 0 || instrument >= this.view.getInstrumentCount()) {
            return;
        }
        this.view.selectElement(instrument, element);
        if (this.listenerRef !== null) {
            this.listenerRef.instrumentPartPicked(instrument, element);
        }
    }

    private pickNeighbor(distance: number): void {
        const row = this.view.getInstrumentIndex() - this.view.getListStart() + distance;
        if (row >= 0 && row < this.view.getListSize()) {
            this.pick(this.view.getListStart() + row, InstrumentView.WHOLE_INSTRUMENT);
        }
    }

    //= The events =============================================================

    public processMousePressedEvent(e: MouseEvent): boolean {
        if (e.getButton() !== MouseEvent.BUTTON1) {
            return false;
        }
        this.pressed = this.view.findPart(e.getX(), e.getY());
        if (this.pressed.getKind() === InstrumentViewPartKind.KEY) {
            this.pointedKey = this.pressed.getIndex();
            this.pressKey(this.pointedKey);
        } else if (this.pressed.getKind() === InstrumentViewPartKind.LIST_SCROLL) {
            // The thumb is taken where it is pressed; a press out of it brings its middle to the pointer
            const thumb = this.view.getListThumbBox();
            this.grip = thumb.contains(e.getX(), e.getY()) ? e.getY() - thumb.getY() : 0.5 * thumb.getHeight();
            this.view.moveListThumb(e.getY() - this.grip);
        }
        return true;
    }

    public processMouseDraggedEvent(e: MouseEvent): boolean {
        if (this.pressed.getKind() === InstrumentViewPartKind.LIST_SCROLL) {
            this.view.moveListThumb(e.getY() - this.grip);
            return true;
        }
        if (this.pressed.getKind() !== InstrumentViewPartKind.KEY) {
            return false;
        }
        const part = this.view.findPart(e.getX(), e.getY());
        const key = part.getKind() === InstrumentViewPartKind.KEY ? part.getIndex() : -1;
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
        this.pressed = InstrumentViewPart.of(InstrumentViewPartKind.NONE, -1);
        if (part.getKind() === InstrumentViewPartKind.KEY) {
            this.releaseKey(this.pointedKey);
            this.pointedKey = -1;
            return true;
        }
        if (part.getKind() === InstrumentViewPartKind.NONE || !this.view.findPart(e.getX(), e.getY()).isSameAs(part)) {
            return false;
        }
        this.click(part);
        return true;
    }

    private click(part: InstrumentViewPart): void {
        switch (part.getKind()) {
            case InstrumentViewPartKind.PROGRAMS:
                if (this.view.isPercussion()) {
                    this.pick(0, InstrumentView.WHOLE_INSTRUMENT);
                }
                break;
            case InstrumentViewPartKind.PERCUSSIONS:
                if (!this.view.isPercussion()) {
                    this.pick(this.view.getProgramCount(), InstrumentView.WHOLE_INSTRUMENT);
                }
                break;
            case InstrumentViewPartKind.PREVIOUS:
                this.pickNeighbor(-1);
                break;
            case InstrumentViewPartKind.NEXT:
                this.pickNeighbor(1);
                break;
            case InstrumentViewPartKind.INSTRUMENT:
                this.pick(part.getIndex(), InstrumentView.WHOLE_INSTRUMENT);
                break;
            case InstrumentViewPartKind.TAB:
                this.view.setTab(part.getIndex());
                break;
            case InstrumentViewPartKind.DIAGRAM:
                this.pick(this.view.getInstrumentIndex(), part.getIndex());
                break;
            case InstrumentViewPartKind.OCTAVE_DOWN:
                this.view.moveTypingOctave(-1);
                break;
            case InstrumentViewPartKind.OCTAVE_UP:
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
        this.view.setFirstRow(this.view.getFirstRow() + InstrumentViewController.WHEEL_ROWS * e.getClicks());
        return true;
    }

    /**
    A key that is held may come many times: only the first one plays
    */
    public processKeyPressedEvent(e: KeyEvent): boolean {
        switch (e.getKeycode()) {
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
