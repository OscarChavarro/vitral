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
and equals keys zoom.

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
    private readonly player: MidiPlayer | null;
    private outputs: ArrayList<MidiOutput>;
    private selectedOutput: number;
    private listener: PianoRollListener | null;
    private pressed: PianoRollPart;
    private pressX: number;
    private pressY: number;
    private lastX: number;
    private lastY: number;

    /// From the first side of the thumb pressed to the pointer
    private grip: number;
    private moved: boolean;
    private resumeAfterSeek: boolean;

    /**
    @param inPlayer plays the music of the roll, or null for a music that is
    only seen
    */
    public constructor(inRoll: PianoRoll, inPlayer: MidiPlayer | null) {
        super();
        this.roll = inRoll;
        this.player = inPlayer;
        this.outputs = new ArrayList<MidiOutput>();
        this.selectedOutput = -1;
        this.listener = null;
        this.pressed = new PianoRollPart(PianoRollPartKind.NONE, -1, -1);
        this.pressX = 0.0;
        this.pressY = 0.0;
        this.lastX = 0.0;
        this.lastY = 0.0;
        this.grip = 0.0;
        this.moved = false;
        this.resumeAfterSeek = false;
    }

    public getRoll(): PianoRoll {
        return this.roll;
    }

    public setListener(inListener: PianoRollListener): void {
        this.listener = inListener;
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

    public getSelectedOutput(): number {
        return this.selectedOutput;
    }

    public selectOutput(index: number): void {
        if (this.player === null) {
            return;
        }
        this.selectedOutput = index;
        this.player.setOutput(this.outputs.get(index));
        this.roll.setOutputName(this.outputs.get(index).getName());
        this.update();
    }

    /**
    The outputs that the listener was asked for are not available
    */
    public refuseOutputs(reason: string): void {
        this.roll.setOutputNotice(reason);
    }

    private selectNextOutput(): void {
        if (this.outputs.size() > 1) {
            this.selectOutput((this.selectedOutput + 1) % this.outputs.size());
        } else if (this.listener !== null) {
            this.listener.outputsRequested();
        }
    }

    /**
    Takes the position and the state of the player to the roll
    */
    public update(): void {
        if (this.player === null) {
            return;
        }
        this.player.update();
        this.roll.setPlayback(
            this.player.getPosition(),
            this.player.getState() === MidiPlayerState.PLAYING,
            this.player.getState() === MidiPlayerState.PAUSED,
        );
    }

    /**
    Whether the roll changes by itself
    */
    public isAnimated(): boolean {
        return this.player !== null && (this.player.getState() === MidiPlayerState.PLAYING || this.roll.isPlaying());
    }

    public dispose(): void {
        if (this.player !== null) {
            this.player.dispose();
        }
    }

    /**
    Plays, or pauses what plays
    */
    public playOrPause(): void {
        if (this.player === null) {
            return;
        }
        if (this.player.getState() === MidiPlayerState.PLAYING) {
            this.player.pause();
        } else {
            this.player.play();
        }
        this.update();
    }

    private stop(): void {
        if (this.player !== null) {
            this.player.stop();
            this.roll.setFirstSecond(0.0);
            this.update();
        }
    }

    private seek(second: number): void {
        if (this.player !== null) {
            this.player.seek(second);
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
                this.resumeAfterSeek = this.player !== null && this.player.getState() === MidiPlayerState.PLAYING;
                if (this.resumeAfterSeek) {
                    this.player!.pause();
                }
                this.seek(this.roll.getSecondAt(e.getX()));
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
        const vertical = this.pressed.getKind() === PianoRollPartKind.KEY_SCROLL;
        const place = vertical ? y : x;
        const first = vertical ? thumb.getY() : thumb.getX();
        const size = vertical ? thumb.getHeight() : thumb.getWidth();
        this.grip = place >= first && place < first + size ? place - first : 0.5 * size;
        this.stopFollowing();
        this.roll.moveThumb(this.pressed.getKind(), place - this.grip);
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
        if (this.player !== null) {
            this.player.setVolume(track, value);
        }
    }

    private setPan(track: number, value: number): void {
        this.roll.getTrack(track).setPan(value);
        if (this.player !== null) {
            this.player.setPan(track, value);
        }
    }

    private stopFollowing(): void {
        if (
            this.pressed.getKind() !== PianoRollPartKind.MIXER_SCROLL &&
            this.pressed.getKind() !== PianoRollPartKind.KEY_SCROLL &&
            this.roll.isPlaying()
        ) {
            this.roll.setFollowing(false);
        }
    }

    public processMouseDraggedEvent(e: MouseEvent): boolean {
        const dx = e.getX() - this.lastX;
        const dy = e.getY() - this.lastY;
        switch (this.pressed.getKind()) {
            case PianoRollPartKind.NONE:
                return false;
            case PianoRollPartKind.VOLUME:
            case PianoRollPartKind.PAN:
                this.moveSlider(e.getX());
                break;
            case PianoRollPartKind.RULER:
                this.seek(this.roll.getSecondAt(e.getX()));
                break;
            case PianoRollPartKind.MIXER_SCROLL:
            case PianoRollPartKind.TIME_SCROLL:
                this.roll.moveThumb(this.pressed.getKind(), e.getX() - this.grip);
                break;
            case PianoRollPartKind.KEY_SCROLL:
                this.roll.moveThumb(this.pressed.getKind(), e.getY() - this.grip);
                break;
            case PianoRollPartKind.MIXER:
                this.roll.moveMixer(-dx);
                break;
            case PianoRollPartKind.KEYS:
                this.roll.moveNotes(0.0, dy);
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
            return;
        }
        if (
            Math.abs(x - this.pressX) > PianoRollController.CLICK_DISTANCE ||
            Math.abs(y - this.pressY) > PianoRollController.CLICK_DISTANCE
        ) {
            this.moved = true;
            this.stopFollowing();
            this.roll.moveNotes(x - this.pressX, y - this.pressY);
        }
    }

    public processMouseReleasedEvent(e: MouseEvent): boolean {
        const part = this.pressed;
        this.pressed = new PianoRollPart(PianoRollPartKind.NONE, -1, -1);
        if (part.getKind() === PianoRollPartKind.NONE) {
            return false;
        }
        if (part.getKind() === PianoRollPartKind.RULER && this.resumeAfterSeek) {
            this.resumeAfterSeek = false;
            this.player!.play();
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
                this.roll.setFollowing(!this.roll.isFollowing());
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
        for (let i = 0; this.player !== null && i < this.roll.getTrackCount(); i++) {
            this.player.setAudible(i, this.roll.isAudible(i));
        }
    }

    private pick(event: number): void {
        this.roll.selectEvent(event);
        if (this.listener !== null) {
            this.listener.eventPicked(event);
        }
    }

    /**
    The buttons zoom around what is heard when it is seen, or around the middle
    of the notes
    */
    private zoomTime(factor: number): void {
        const notes = this.roll.getNotesBox();
        const x = this.roll.getXOf(this.roll.getPosition());
        const seen = x >= notes.getX() && x <= notes.getRight();
        this.roll.zoomTime(
            factor,
            seen ? this.roll.getPosition() : this.roll.getSecondAt(notes.getX() + 0.5 * notes.getWidth()),
        );
    }

    private zoomKeys(factor: number): void {
        const notes = this.roll.getNotesBox();
        this.roll.zoomKeys(factor, notes.getY() + 0.5 * notes.getHeight());
    }

    public processMouseMovedEvent(e: MouseEvent): boolean {
        const part = this.roll.findPart(e.getX(), e.getY());
        if (part.isSameAs(this.roll.getHovered())) {
            return false;
        }
        this.roll.setHovered(part);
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
                    this.roll.zoomKeys(factor, e.getY());
                } else {
                    this.roll.zoomTime(factor, this.roll.getSecondAt(e.getX()));
                }
                return true;
            case PianoRollPartKind.KEYS:
                this.roll.zoomKeys(factor, e.getY());
                return true;
            case PianoRollPartKind.KEY_SCROLL:
                this.roll.moveNotes(0.0, -PianoRollController.WHEEL_SCROLL * e.getClicks());
                return true;
            case PianoRollPartKind.RULER:
            case PianoRollPartKind.MARKERS:
            case PianoRollPartKind.MARKER:
            case PianoRollPartKind.TIME_SCROLL:
                this.scrollSideways(PianoRollController.WHEEL_SCROLL * e.getClicks());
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
        } else {
            this.scrollSideways(pixels);
        }
        return true;
    }

    private scrollSideways(pixels: number): void {
        if (this.roll.isPlaying()) {
            this.roll.setFollowing(false);
        }
        this.roll.moveNotes(-pixels, 0.0);
    }

    public processKeyPressedEvent(e: KeyEvent): boolean {
        switch (e.keycode) {
            case KeyEvent.KEY_SPACE:
                this.playOrPause();
                return true;
            case KeyEvent.KEY_HOME:
                this.stop();
                return true;
            case KeyEvent.KEY_LEFT:
                this.seek(this.roll.getPosition() - 1.0);
                this.roll.reveal(this.roll.getPosition());
                return true;
            case KeyEvent.KEY_RIGHT:
                this.seek(this.roll.getPosition() + 1.0);
                this.roll.reveal(this.roll.getPosition());
                return true;
            case KeyEvent.KEY_UP:
                this.roll.moveNotes(0.0, PianoRollController.KEY_STEP);
                return true;
            case KeyEvent.KEY_DOWN:
                this.roll.moveNotes(0.0, -PianoRollController.KEY_STEP);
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
