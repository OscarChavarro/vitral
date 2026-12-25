import { ArrayList } from "../../../../../java/util/ArrayList.js";
import { Controller } from "../../Controller.js";
import { KeyEvent } from "../../KeyEvent.js";
import type { MidiOutput } from "../../../media/music/MidiOutput.js";
import type { MidiPlayer } from "../../../media/music/MidiPlayer.js";
import { MidiPlayerState } from "../../../media/music/MidiPlayerState.js";
import { MouseEvent } from "../../MouseEvent.js";
import type { PianoRoll } from "./PianoRoll.js";
import type { PianoRollListener } from "./PianoRollListener.js";
import { PianoRollPart } from "./PianoRollPart.js";
import { PianoRollPartKind } from "./PianoRollPartKind.js";
import { PianoRollTrack } from "./PianoRollTrack.js";

/**
Port of `vsdk.toolkit.gui.music.pianoroll.PianoRollController`.

Joins a `PianoRoll` with the `MidiPlayer` that plays its music, whose channels
are the tracks of the roll: it takes the mouse and the keyboard events of the
toolkit, in pixels of the surface, and shows, mixes, plays, zooms or scrolls as
the part that they touch. The program that has the surface only converts its
events, and draws the roll when a method gives true.

Dragging the notes moves them, and the wheel zooms the time around the pointer
(the keys, with the control key or over the piano; elsewhere it scrolls). The
space bar plays and pauses, Home stops at the start, the left and right arrows
go a second back and forward, the up and down ones move the keys, and the minus
and equals keys zoom. In the vertical layout the up and down arrows are the ones
of the time, and the left and right ones those of the keys; the notes that fall
are the ones of the music that is heard, so dragging them, the wheel and the
scroll bar of the time move the music.

Before each frame, `update` takes the position of the player to the roll, and
while `isAnimated` is true there is another frame to draw.
*/
export class PianoRollController extends Controller {
    /// How far the pointer goes between its press and its release in a click, in pixels
    public static readonly CLICK_DISTANCE = 4.0;
    private static readonly ZOOM_STEP = 1.25;
    private static readonly WHEEL_SCROLL = 60.0;
    private static readonly KEY_STEP = 40.0;
    private readonly roll: PianoRoll;
    /// BORROW: player of the caller, may be null; must outlive this controller
    private readonly playerRef: MidiPlayer | null;
    /// BORROW: outputs of the caller, who owns them; they must outlive this controller
    private outputs: ArrayList<MidiOutput>;
    private selectedOutput: number;

    /// Whether the listener may know other outputs
    private moreOutputs: boolean;
    /// BORROW: listener of the caller, may be null; must outlive this controller or be replaced before
    private listenerRef: PianoRollListener | null;
    private pressed: PianoRollPart;
    private pressX: number;
    private pressY: number;
    private lastX: number;
    private lastY: number;

    /// From the first side of the thumb pressed to the pointer
    private grip: number;
    private moved: boolean;
    private resumeAfterSeek: boolean;
    /// Whether the pointer is over the surface
    private pointed: boolean;

    /**
    @param inPlayerRef plays the music of the roll, or null for a music that is
    only seen
    */
    /// BORROW: `inPlayerRef`: kept in attribute `playerRef`
    public constructor(inRoll: PianoRoll, inPlayerRef: MidiPlayer | null) {
        super();
        this.roll = inRoll;
        this.playerRef = inPlayerRef;
        this.outputs = new ArrayList<MidiOutput>();
        this.selectedOutput = -1;
        this.moreOutputs = true;
        this.listenerRef = null;
        this.pressed = new PianoRollPart(PianoRollPartKind.NONE, -1, -1);
        this.pressX = 0.0;
        this.pressY = 0.0;
        this.lastX = 0.0;
        this.lastY = 0.0;
        this.grip = 0.0;
        this.moved = false;
        this.resumeAfterSeek = false;
        this.pointed = false;
    }

    public getRoll(): PianoRoll {
        return this.roll;
    }

    /// BORROW: `inListenerRef`: kept in attribute `listenerRef`
    public setListener(inListenerRef: PianoRollListener): void {
        this.listenerRef = inListenerRef;
    }

    /**
    Where the player may be heard. The output selected goes on when there is
    another one with its name, and if not, the first one is selected.
    */
    public setOutputs(inOutputs: ArrayList<MidiOutput>): void {
        this.outputs = new ArrayList<MidiOutput>(inOutputs);
        const found = this.findOutput(this.roll.getOutputName());
        if (found >= 0) {
            this.selectedOutput = found;
        } else if (!this.outputs.isEmpty()) {
            this.selectOutput(0);
        }
    }

    /**
    The index of the first output with a name, or -1
    */
    public findOutput(name: string): number {
        for (let i = 0; i < this.outputs.size(); i++) {
            if (this.outputs.get(i).getName() === name) {
                return i;
            }
        }
        return -1;
    }

    public getOutputCount(): number {
        return this.outputs.size();
    }

    public getOutputName(index: number): string {
        return this.outputs.get(index).getName();
    }

    public getSelectedOutput(): number {
        return this.selectedOutput;
    }

    public selectOutput(index: number): void {
        if (this.playerRef === null) {
            return;
        }
        this.selectedOutput = index;
        this.playerRef.setOutput(this.outputs.get(index));
        this.roll.setOutputName(this.outputs.get(index).getName());
        this.update();
    }

    /**
    Selects the note or the marker of an event of the music, and goes to it when
    it is out of the view; what plays goes on
    @param event -1 for none
    */
    public selectEvent(event: number): void {
        this.roll.selectEvent(event);
        if (!this.roll.isPlaying()) {
            this.moveMusicToTheRoll();
        }
    }

    /**
    The outputs that the listener was asked for are not available
    */
    public refuseOutputs(reason: string): void {
        this.moreOutputs = false;
        this.roll.setOutputNotice(reason);
    }

    /**
    Whether the listener may know other outputs than the ones that it gave: it is asked for them after the last one.
    They are there until it is said otherwise or they are refused.
    */
    public setMoreOutputs(inMoreOutputs: boolean): void {
        this.moreOutputs = inMoreOutputs;
    }

    public hasMoreOutputs(): boolean {
        return this.moreOutputs;
    }

    /**
    Asks the listener for other outputs
    */
    public requestOutputs(): void {
        if (this.listenerRef !== null) {
            this.listenerRef.outputsRequested();
        }
    }

    /**
    What the button of the output does, where the surface has no list of them: after the last one, the listener is asked
    for other ones, or else the first one comes again
    */
    private selectNextOutput(): void {
        if (this.selectedOutput + 1 < this.outputs.size()) {
            this.selectOutput(this.selectedOutput + 1);
        } else if (this.listenerRef !== null && (this.moreOutputs || this.outputs.size() < 2)) {
            this.requestOutputs();
        } else if (this.outputs.size() > 1) {
            this.selectOutput(0);
        }
    }

    /**
    Takes the position and the state of the player to the roll
    */
    public update(): void {
        if (this.playerRef === null) {
            return;
        }
        this.playerRef.update();
        this.roll.setPlayback(
            this.playerRef.getPosition(),
            this.playerRef.getState() === MidiPlayerState.PLAYING,
            this.playerRef.getState() === MidiPlayerState.PAUSED,
        );
        if (this.pointed && this.roll.isPlaying() && this.pressed.getKind() === PianoRollPartKind.NONE) {
            // The notes move under a pointer that does not
            this.roll.setHovered(this.roll.findPart(this.roll.getPointerX(), this.roll.getPointerY()));
        }
    }

    /**
    Whether the roll changes by itself
    */
    public isAnimated(): boolean {
        return (
            this.playerRef !== null && (this.playerRef.getState() === MidiPlayerState.PLAYING || this.roll.isPlaying())
        );
    }

    public dispose(): void {
        if (this.playerRef !== null) {
            this.playerRef.dispose();
        }
    }

    /**
    Plays, or pauses what plays
    */
    public playOrPause(): void {
        if (this.playerRef === null) {
            return;
        }
        if (this.playerRef.getState() === MidiPlayerState.PLAYING) {
            this.playerRef.pause();
        } else {
            this.playerRef.play();
        }
        this.update();
    }

    private stop(): void {
        if (this.playerRef !== null) {
            this.playerRef.stop();
            this.roll.setFirstSecond(0.0);
            this.update();
        }
    }

    private seek(second: number): void {
        if (this.playerRef !== null) {
            this.playerRef.seek(second);
            this.update();
        } else if (this.roll.isVertical()) {
            this.roll.setPlayback(second, false, false);
        }
    }

    /**
    In the vertical layout, the music goes to the second that the roll was moved
    to
    */
    private moveMusicToTheRoll(): void {
        if (this.roll.isVertical() && this.roll.getFirstSecond() !== this.roll.getPosition()) {
            this.seek(this.roll.getFirstSecond());
        }
    }

    /**
    What plays waits until the pointer leaves what moves it
    */
    private holdMusic(): void {
        if (this.playerRef !== null && this.playerRef.getState() === MidiPlayerState.PLAYING) {
            this.resumeAfterSeek = true;
            this.playerRef.pause();
            this.update();
        }
    }

    public processMousePressedEvent(e: MouseEvent): boolean {
        if (e.getButton() !== MouseEvent.BUTTON1) {
            return false;
        }
        this.pressed = this.roll.findPart(e.getX(), e.getY());
        this.pressX = e.getX();
        this.pressY = e.getY();
        this.lastX = this.pressX;
        this.lastY = this.pressY;
        this.moved = false;
        switch (this.pressed.getKind()) {
            case PianoRollPartKind.VOLUME:
            case PianoRollPartKind.PAN:
                this.moveSlider(e.getX());
                break;
            case PianoRollPartKind.RULER:
                if (!this.roll.isVertical()) {
                    this.holdMusic();
                    this.seek(this.roll.getSecondAt(e.getX(), e.getY()));
                }
                break;
            case PianoRollPartKind.MIXER_SCROLL:
            case PianoRollPartKind.TIME_SCROLL:
            case PianoRollPartKind.KEY_SCROLL:
                this.takeThumb(e.getX(), e.getY());
                break;
            default:
                break;
        }
        return true;
    }

    /**
    The thumb is taken where it is pressed; a press out of it brings its middle
    to the pointer
    */
    private takeThumb(x: number, y: number): void {
        const thumb = this.roll.getThumbBox(this.pressed.getKind());
        const upright = this.roll.isUpright(this.pressed.getKind());
        const place = upright ? y : x;
        const first = upright ? thumb.getY() : thumb.getX();
        const size = upright ? thumb.getHeight() : thumb.getWidth();
        this.grip = place >= first && place < first + size ? place - first : 0.5 * size;
        this.takeTime();
        this.moveThumb(x, y);
    }

    private moveThumb(x: number, y: number): void {
        this.roll.moveThumb(this.pressed.getKind(), (this.roll.isUpright(this.pressed.getKind()) ? y : x) - this.grip);
        this.moveMusicToTheRoll();
    }

    private moveSlider(x: number): void {
        const value = this.roll.getSliderValueAt(this.pressed.getKind(), this.pressed.getTrack(), x);
        if (this.pressed.getKind() === PianoRollPartKind.VOLUME) {
            this.setVolume(this.pressed.getTrack(), value);
        } else {
            this.setPan(this.pressed.getTrack(), value);
        }
    }

    private setVolume(track: number, value: number): void {
        this.roll.getTrack(track).setVolume(value);
        if (this.playerRef !== null) {
            this.playerRef.setVolume(track, value);
        }
    }

    private setPan(track: number, value: number): void {
        this.roll.getTrack(track).setPan(value);
        if (this.playerRef !== null) {
            this.playerRef.setPan(track, value);
        }
    }

    /**
    The user moves the time: the roll does not follow the music anymore, or the
    music follows the roll in the vertical layout
    */
    private takeTime(): void {
        if (
            this.pressed.getKind() === PianoRollPartKind.MIXER_SCROLL ||
            this.pressed.getKind() === PianoRollPartKind.KEY_SCROLL
        ) {
            return;
        }
        if (this.roll.isVertical()) {
            this.holdMusic();
        } else if (this.roll.isPlaying()) {
            this.roll.setFollowing(false);
        }
    }

    public processMouseDraggedEvent(e: MouseEvent): boolean {
        const dx = e.getX() - this.lastX;
        const dy = e.getY() - this.lastY;
        this.roll.setPointer(e.getX(), e.getY());
        switch (this.pressed.getKind()) {
            case PianoRollPartKind.NONE:
                return false;
            case PianoRollPartKind.VOLUME:
            case PianoRollPartKind.PAN:
                this.moveSlider(e.getX());
                break;
            case PianoRollPartKind.RULER:
                if (this.roll.isVertical()) {
                    this.dragNotes(e.getX(), e.getY(), dx, dy);
                } else {
                    this.seek(this.roll.getSecondAt(e.getX(), e.getY()));
                }
                break;
            case PianoRollPartKind.MIXER_SCROLL:
            case PianoRollPartKind.TIME_SCROLL:
            case PianoRollPartKind.KEY_SCROLL:
                this.moveThumb(e.getX(), e.getY());
                break;
            case PianoRollPartKind.MIXER:
                this.roll.moveMixer(-dx);
                break;
            case PianoRollPartKind.KEYS:
                this.moveKeys(this.roll.isVertical() ? dx : dy);
                break;
            case PianoRollPartKind.NOTES:
            case PianoRollPartKind.NOTE:
            case PianoRollPartKind.MARKERS:
            case PianoRollPartKind.MARKER:
                this.dragNotes(e.getX(), e.getY(), dx, dy);
                break;
            default:
                return false;
        }
        this.lastX = e.getX();
        this.lastY = e.getY();
        return true;
    }

    /**
    The notes move once the pointer is far from where it was pressed: before, it
    may be a click
    */
    private dragNotes(x: number, y: number, dx: number, dy: number): void {
        if (this.moved) {
            this.roll.moveNotes(dx, dy);
            this.moveMusicToTheRoll();
            return;
        }
        if (
            Math.abs(x - this.pressX) > PianoRollController.CLICK_DISTANCE ||
            Math.abs(y - this.pressY) > PianoRollController.CLICK_DISTANCE
        ) {
            this.moved = true;
            this.takeTime();
            this.roll.moveNotes(x - this.pressX, y - this.pressY);
            this.moveMusicToTheRoll();
        }
    }

    /**
    Moves the notes along the keys: down, or to the right when they fall
    */
    private moveKeys(pixels: number): void {
        this.roll.moveNotes(this.roll.isVertical() ? pixels : 0.0, this.roll.isVertical() ? 0.0 : pixels);
    }

    public processMouseReleasedEvent(e: MouseEvent): boolean {
        const part = this.pressed;
        this.pressed = new PianoRollPart(PianoRollPartKind.NONE, -1, -1);
        if (part.getKind() === PianoRollPartKind.NONE) {
            return false;
        }
        if (this.resumeAfterSeek) {
            this.resumeAfterSeek = false;
            this.playerRef!.play();
            this.update();
        }
        if (!this.moved && this.roll.findPart(e.getX(), e.getY()).isSameAs(part)) {
            this.click(part);
        }
        return true;
    }

    private click(part: PianoRollPart): void {
        switch (part.getKind()) {
            case PianoRollPartKind.SHOW_ALL:
                this.roll.showAll(true);
                break;
            case PianoRollPartKind.SHOW_NONE:
                this.roll.showAll(false);
                break;
            case PianoRollPartKind.VERTICAL_LAYOUT:
                this.roll.setVertical(!this.roll.isVertical());
                break;
            case PianoRollPartKind.PLAY:
                this.playOrPause();
                break;
            case PianoRollPartKind.STOP:
                this.stop();
                break;
            case PianoRollPartKind.TIME_ZOOM_OUT:
                this.zoomTime(1.0 / PianoRollController.ZOOM_STEP);
                break;
            case PianoRollPartKind.TIME_ZOOM_IN:
                this.zoomTime(PianoRollController.ZOOM_STEP);
                break;
            case PianoRollPartKind.KEY_ZOOM_OUT:
                this.zoomKeys(1.0 / PianoRollController.ZOOM_STEP);
                break;
            case PianoRollPartKind.KEY_ZOOM_IN:
                this.zoomKeys(PianoRollController.ZOOM_STEP);
                break;
            case PianoRollPartKind.FIT:
                this.roll.fit();
                break;
            case PianoRollPartKind.FOLLOW:
                if (!this.roll.isVertical()) {
                    this.roll.setFollowing(!this.roll.isFollowing());
                }
                break;
            case PianoRollPartKind.RULER:
                if (this.roll.isVertical()) {
                    this.seek(this.roll.getSecondAt(this.pressX, this.pressY));
                }
                break;
            case PianoRollPartKind.OUTPUT:
                this.selectNextOutput();
                break;
            case PianoRollPartKind.NOTE:
                this.pick(this.roll.getTrack(part.getTrack()).getNote(part.getElement()).getEvent());
                break;
            case PianoRollPartKind.MARKER:
                this.pick(this.roll.getTrack(part.getTrack()).getMarker(part.getElement()).getEvent());
                break;
            default:
                this.clickTrack(part);
                break;
        }
    }

    private clickTrack(part: PianoRollPart): void {
        if (part.getTrack() < 0) {
            return;
        }
        const track = this.roll.getTrack(part.getTrack());
        switch (part.getKind()) {
            case PianoRollPartKind.TRACK:
                track.setVisible(!track.isVisible());
                break;
            case PianoRollPartKind.MUTE:
                track.setMuted(!track.isMuted());
                this.mix();
                break;
            case PianoRollPartKind.SOLO:
                track.setSoloed(!track.isSoloed());
                this.mix();
                break;
            case PianoRollPartKind.VOLUME_VALUE:
                this.setVolume(part.getTrack(), PianoRollTrack.OF_THE_MUSIC);
                break;
            case PianoRollPartKind.PAN_VALUE:
                this.setPan(part.getTrack(), PianoRollTrack.OF_THE_MUSIC);
                break;
            default:
                break;
        }
    }

    /**
    The player hears the tracks that the mute and the solo of all of them leave
    */
    private mix(): void {
        for (let i = 0; this.playerRef !== null && i < this.roll.getTrackCount(); i++) {
            this.playerRef.setAudible(i, this.roll.isAudible(i));
        }
    }

    private pick(event: number): void {
        this.roll.selectEvent(event);
        if (this.listenerRef !== null) {
            this.listenerRef.eventPicked(event);
        }
    }

    /**
    The buttons zoom around what is heard when it is seen, or around the middle
    of the notes
    */
    private zoomTime(factor: number): void {
        const first = this.roll.getFirstSecond();
        const span = this.roll.getTimeSpan();
        const seen = this.roll.getPosition() >= first && this.roll.getPosition() <= first + span;
        this.roll.zoomTime(factor, seen ? this.roll.getPosition() : first + 0.5 * span);
    }

    private zoomKeys(factor: number): void {
        const notes = this.roll.getNotesBox();
        this.roll.zoomKeys(factor, notes.getX() + 0.5 * notes.getWidth(), notes.getY() + 0.5 * notes.getHeight());
    }

    public processMouseMovedEvent(e: MouseEvent): boolean {
        const part = this.roll.findPart(e.getX(), e.getY());
        this.pointed = true;
        this.roll.setPointer(e.getX(), e.getY());
        if (part.isSameAs(this.roll.getHovered())) {
            // The text beside the pointer goes with it
            return this.roll.getPointerText().length > 0;
        }
        this.roll.setHovered(part);
        return true;
    }

    /**
    The pointer leaves the surface
    */
    public processMouseExitedEvent(): boolean {
        this.pointed = false;
        if (this.roll.getHovered().getKind() === PianoRollPartKind.NONE) {
            return false;
        }
        this.roll.setHovered(new PianoRollPart(PianoRollPartKind.NONE, -1, -1));
        return true;
    }

    /**
    The clicks of the event are positive towards the user
    */
    public processMouseWheelEvent(e: MouseEvent): boolean {
        const part = this.roll.findPart(e.getX(), e.getY());
        const factor = e.getClicks() > 0 ? 1.0 / PianoRollController.ZOOM_STEP : PianoRollController.ZOOM_STEP;
        if (e.getClicks() === 0) {
            return false;
        }
        switch (part.getKind()) {
            case PianoRollPartKind.NOTES:
            case PianoRollPartKind.NOTE:
                if ((e.getModifiers() & MouseEvent.CTRL_DOWN_MASK) !== 0) {
                    this.roll.zoomKeys(factor, e.getX(), e.getY());
                } else {
                    this.roll.zoomTime(factor, this.roll.getSecondAt(e.getX(), e.getY()));
                }
                return true;
            case PianoRollPartKind.KEYS:
                this.roll.zoomKeys(factor, e.getX(), e.getY());
                return true;
            case PianoRollPartKind.KEY_SCROLL:
                this.moveKeys(-PianoRollController.WHEEL_SCROLL * e.getClicks());
                return true;
            case PianoRollPartKind.RULER:
            case PianoRollPartKind.MARKERS:
            case PianoRollPartKind.MARKER:
            case PianoRollPartKind.TIME_SCROLL:
                this.scrollTime(
                    (this.roll.isVertical() ? -PianoRollController.WHEEL_SCROLL : PianoRollController.WHEEL_SCROLL) *
                        e.getClicks(),
                );
                return true;
            default:
                if (!this.roll.getMixerPanelBox().contains(e.getX(), e.getY())) {
                    return false;
                }
                this.roll.moveMixer(PianoRollController.WHEEL_SCROLL * e.getClicks());
                return true;
        }
    }

    /**
    The sideways wheel, or two fingers on a touchpad: the mixer or the notes, as
    the pointer is over one or the others
    @param pixels positive to the right
    */
    public processSidewaysWheel(y: number, pixels: number): boolean {
        if (this.roll.getMixerPanelBox().contains(0.0, y)) {
            this.roll.moveMixer(pixels);
        } else if (this.roll.isVertical()) {
            this.moveKeys(-pixels);
        } else {
            this.scrollTime(pixels);
        }
        return true;
    }

    /**
    @param pixels positive to what is heard later
    */
    private scrollTime(pixels: number): void {
        if (this.roll.isVertical()) {
            this.roll.moveNotes(0.0, pixels);
            this.moveMusicToTheRoll();
            return;
        }
        if (this.roll.isPlaying()) {
            this.roll.setFollowing(false);
        }
        this.roll.moveNotes(-pixels, 0.0);
    }

    private moveInTime(seconds: number): void {
        this.seek(this.roll.getPosition() + seconds);
        this.roll.reveal(this.roll.getPosition());
    }

    public processKeyPressedEvent(e: KeyEvent): boolean {
        switch (e.getKeycode()) {
            case KeyEvent.KEY_SPACE:
                this.playOrPause();
                return true;
            case KeyEvent.KEY_HOME:
                this.stop();
                return true;
            case KeyEvent.KEY_LEFT:
                if (this.roll.isVertical()) {
                    this.moveKeys(PianoRollController.KEY_STEP);
                } else {
                    this.moveInTime(-1.0);
                }
                return true;
            case KeyEvent.KEY_RIGHT:
                if (this.roll.isVertical()) {
                    this.moveKeys(-PianoRollController.KEY_STEP);
                } else {
                    this.moveInTime(1.0);
                }
                return true;
            case KeyEvent.KEY_UP:
                if (this.roll.isVertical()) {
                    this.moveInTime(1.0);
                } else {
                    this.moveKeys(PianoRollController.KEY_STEP);
                }
                return true;
            case KeyEvent.KEY_DOWN:
                if (this.roll.isVertical()) {
                    this.moveInTime(-1.0);
                } else {
                    this.moveKeys(-PianoRollController.KEY_STEP);
                }
                return true;
            case KeyEvent.KEY_MINUS:
                this.zoomTime(1.0 / PianoRollController.ZOOM_STEP);
                return true;
            case KeyEvent.KEY_EQUALS:
                this.zoomTime(PianoRollController.ZOOM_STEP);
                return true;
            default:
                return false;
        }
    }
}
