import { ArrayList } from "../../../../../java/util/ArrayList.js";
import { GeneralMidi } from "../../../media/music/GeneralMidi.js";
import { MediaPlayerBar } from "../../media/MediaPlayerBar.js";
import { PastelColors } from "../../../common/color/PastelColors.js";
import { PianoRollBox } from "./PianoRollBox.js";
import type { PianoRollNote } from "./PianoRollNote.js";
import { PianoRollPart } from "./PianoRollPart.js";
import { PianoRollPartKind } from "./PianoRollPartKind.js";
import type { PianoRollTrack } from "./PianoRollTrack.js";

/**
Port of `vsdk.toolkit.gui.music.pianoroll.PianoRoll`.

The state of the view of a music as the roll of a pianola: the notes of its
tracks against the time, one row for each key of the piano. It has three
panels, one under the other:
- the bar of the tracks, which chooses the ones shown, each one with a pastel
  color of its own;
- the mixer, with the volume, the pan, the mute and the solo of each track that
  the music uses, in one row that scrolls sideways when it does not fit;
- the roll, under a bar that plays, pauses, stops and zooms: a ruler of the
  time, the keys of the piano at the left, the notes, the other events under
  them, and the scroll bars.

It decides where everything is, in pixels from the upper left corner of the
surface, and what is under a point, and knows nothing about how the music is
stored, played or drawn: `PianoRollController` takes the events of the user to
it, and `PianoRollPainter` gives what to draw.
*/
export class PianoRoll {
    public static readonly TRACK_BAR_HEIGHT = 34.0;
    public static readonly STRIP_HEIGHT = 76.0;
    public static readonly STRIP_MINIMUM_WIDTH = 168.0;
    public static readonly STRIP_MAXIMUM_WIDTH = 260.0;
    public static readonly ROLL_BAR_HEIGHT = 34.0;
    public static readonly RULER_HEIGHT = 20.0;
    public static readonly MARKERS_HEIGHT = 22.0;
    public static readonly SCROLL_SIZE = 12.0;
    public static readonly PIANO_WIDTH = 48.0;

    /// The width of the keys when they have names of their own
    public static readonly NAMED_KEYS_WIDTH = 128.0;
    public static readonly GAP = 6.0;
    public static readonly KEY_COUNT = 128;

    /// How far the pointer finds a marker, in pixels
    public static readonly MARKER_REACH = 4.0;
    private static readonly BUTTON_HEIGHT = 24.0;
    private static readonly SMALL_BUTTON = 18.0;
    private static readonly OUTPUT_LEFT = 505.0;
    private static readonly OUTPUT_WIDTH = 150.0;

    /// The least width of the text that describes what is under the pointer, beside the output
    private static readonly DESCRIPTION_WIDTH = 240.0;
    private static readonly SLIDER_LABEL_WIDTH = 30.0;
    private static readonly VALUE_WIDTH = 34.0;
    private static readonly SLIDER_HEIGHT = 16.0;
    private static readonly MINIMUM_THUMB = 24.0;
    private static readonly MINIMUM_KEY_HEIGHT = 3.0;
    private static readonly MAXIMUM_KEY_HEIGHT = 28.0;
    private static readonly INITIAL_SECOND_WIDTH = 60.0;
    private static readonly MAXIMUM_SECOND_WIDTH = 3000.0;

    /// The place of what is heard in the view that follows it, from its left side
    private static readonly FOLLOWED_PLACE = 0.3;

    /// The parts of the strip of a track in the mixer, and the ones of the roll and its bar
    private static readonly STRIP_PARTS: readonly PianoRollPartKind[] = [
        PianoRollPartKind.VOLUME,
        PianoRollPartKind.PAN,
        PianoRollPartKind.VOLUME_VALUE,
        PianoRollPartKind.PAN_VALUE,
        PianoRollPartKind.MUTE,
        PianoRollPartKind.SOLO,
    ];

    private static readonly ROLL_PARTS: readonly PianoRollPartKind[] = [
        PianoRollPartKind.PLAY,
        PianoRollPartKind.STOP,
        PianoRollPartKind.TIME_ZOOM_OUT,
        PianoRollPartKind.TIME_ZOOM_IN,
        PianoRollPartKind.KEY_ZOOM_OUT,
        PianoRollPartKind.KEY_ZOOM_IN,
        PianoRollPartKind.FIT,
        PianoRollPartKind.FOLLOW,
        PianoRollPartKind.OUTPUT,
        PianoRollPartKind.RULER,
        PianoRollPartKind.KEYS,
        PianoRollPartKind.NOTES,
        PianoRollPartKind.MARKERS,
        PianoRollPartKind.TIME_SCROLL,
        PianoRollPartKind.KEY_SCROLL,
    ];
    private readonly tracks: ArrayList<PianoRollTrack>;
    private readonly duration: number;
    private readonly title: string;
    private width: number;
    private height: number;

    /// The pixels of a second and of a key
    private secondWidth: number;
    private keyHeight: number;

    /// The second at the left side of the notes, and the pixels over their upper side from the highest key
    private firstSecond: number;
    private keyScroll: number;
    private mixerScroll: number;
    private position: number;
    private playing: boolean;
    private paused: boolean;
    private following: boolean;
    private framed: boolean;

    /// The event shown as selected, or -1
    private selectedEvent: number;
    private hovered: PianoRollPart;

    /// Where the music is heard, empty when it is only seen, and why it is not heard elsewhere
    private outputName: string;
    private outputNotice: string;

    /**
    @param firstHue the hue of the first track, in degrees: a random one gives
    different colors each time
    */
    public constructor(inTracks: ArrayList<PianoRollTrack>, inDuration: number, inTitle: string, firstHue: number) {
        this.tracks = new ArrayList<PianoRollTrack>(inTracks);
        this.duration = inDuration;
        this.title = inTitle;
        this.width = 0.0;
        this.height = 0.0;
        this.secondWidth = PianoRoll.INITIAL_SECOND_WIDTH;
        this.keyHeight = PianoRoll.MINIMUM_KEY_HEIGHT;
        this.firstSecond = 0.0;
        this.keyScroll = 0.0;
        this.mixerScroll = 0.0;
        this.position = 0.0;
        this.playing = false;
        this.paused = false;
        this.following = true;
        this.framed = false;
        this.selectedEvent = -1;
        this.hovered = new PianoRollPart(PianoRollPartKind.NONE, -1, -1);
        this.outputName = "";
        this.outputNotice = "";
        let used = 0;
        for (let i = 0; i < this.tracks.size(); i++) {
            const empty = this.tracks.get(i).isEmpty();
            this.tracks.get(i).setVisible(!empty);
            if (!empty) {
                this.tracks.get(i).setColor(PastelColors.colorOf(firstHue, used));
                used++;
            }
        }
    }

    //= What it shows ==========================================================
    public getTrackCount(): number {
        return this.tracks.size();
    }

    public getTrack(index: number): PianoRollTrack {
        return this.tracks.get(index);
    }

    /**
    The seconds of the music
    */
    public getDuration(): number {
        return this.duration;
    }

    public getTitle(): string {
        return this.title;
    }

    /**
    The second that is heard, or where the music starts when it is played
    */
    public getPosition(): number {
        return this.position;
    }

    /**
    Whether the music plays, and whether it waits where it was paused
    */
    public isPlaying(): boolean {
        return this.playing;
    }

    public isPaused(): boolean {
        return this.paused;
    }

    /**
    Takes the state of what plays the music; the view goes with it when it
    follows it
    */
    public setPlayback(inPosition: number, inPlaying: boolean, inPaused: boolean): void {
        this.position = inPosition;
        this.playing = inPlaying;
        this.paused = inPaused;
        if (this.playing && this.following) {
            this.setFirstSecond(
                this.position - (PianoRoll.FOLLOWED_PLACE * this.getNotesBox().getWidth()) / this.secondWidth,
            );
        }
    }

    /**
    Whether the roll moves with what is heard while it plays
    */
    public isFollowing(): boolean {
        return this.following;
    }

    public setFollowing(inFollowing: boolean): void {
        this.following = inFollowing;
    }

    /**
    The name of the output where the music is heard, or an empty text when it is
    only seen
    */
    public getOutputName(): string {
        return this.outputName;
    }

    public setOutputName(name: string): void {
        this.outputName = name;
        this.outputNotice = "";
    }

    /**
    Why the music is not heard in another output, said at its button
    */
    public setOutputNotice(notice: string): void {
        this.outputNotice = notice;
    }

    public getSelectedEvent(): number {
        return this.selectedEvent;
    }

    /**
    Selects the note or the marker of an event, and brings it to the view when it
    is out of it; -1 selects nothing
    */
    public selectEvent(event: number): void {
        this.selectedEvent = event;
        for (let i = 0; i < this.tracks.size(); i++) {
            const track = this.tracks.get(i);
            for (let k = 0; k < track.getNoteCount(); k++) {
                if (track.getNote(k).getEvent() === event) {
                    track.setVisible(true);
                    this.reveal(track.getNote(k).getStart());
                    this.revealKey(track.getNote(k).getKey());
                    return;
                }
            }
            for (let k = 0; k < track.getMarkerCount(); k++) {
                if (track.getMarker(k).getEvent() === event) {
                    track.setVisible(true);
                    this.reveal(track.getMarker(k).getTime());
                    return;
                }
            }
        }
    }

    /**
    Brings a second to the view when it is out of it
    */
    public reveal(time: number): void {
        const span = this.getNotesBox().getWidth() / this.secondWidth;
        if (time < this.firstSecond || time > this.firstSecond + 0.95 * span) {
            this.setFirstSecond(time - 0.5 * span);
        }
    }

    private revealKey(key: number): void {
        const area = this.getNotesBox();
        const top = (PianoRoll.KEY_COUNT - 1 - key) * this.keyHeight;
        if (top < this.keyScroll || top + this.keyHeight > this.keyScroll + area.getHeight()) {
            this.setKeyScroll(top - 0.5 * area.getHeight());
        }
    }

    /**
    Whether a track is heard: it is not muted, and no other one is alone
    */
    public isAudible(index: number): boolean {
        let anySolo = false;
        for (let i = 0; i < this.tracks.size(); i++) {
            anySolo = anySolo || this.tracks.get(i).isSoloed();
        }
        return !this.tracks.get(index).isMuted() && (!anySolo || this.tracks.get(index).isSoloed());
    }

    /**
    Shows every track that the music uses, or none
    */
    public showAll(visible: boolean): void {
        for (let i = 0; i < this.tracks.size(); i++) {
            this.tracks.get(i).setVisible(visible && !this.tracks.get(i).isEmpty());
        }
    }

    public getHovered(): PianoRollPart {
        return this.hovered;
    }

    public setHovered(part: PianoRollPart): void {
        this.hovered = part;
    }

    //= The view ===============================================================

    /**
    The size of the surface. The first time, the rows take the height that shows
    every key of the music.
    */
    public reshape(inWidth: number, inHeight: number): void {
        this.width = inWidth;
        this.height = inHeight;
        if (!this.framed && this.width > 0.0 && this.height > 0.0) {
            this.framed = true;
            this.fitKeys();
        }
        this.setSecondWidth(this.secondWidth);
        this.setFirstSecond(this.firstSecond);
        this.setKeyHeight(this.keyHeight);
        this.setKeyScroll(this.keyScroll);
        this.setMixerScroll(this.mixerScroll);
    }

    public getWidth(): number {
        return this.width;
    }

    public getHeight(): number {
        return this.height;
    }

    public getSecondWidth(): number {
        return this.secondWidth;
    }

    public getKeyHeight(): number {
        return this.keyHeight;
    }

    public getFirstSecond(): number {
        return this.firstSecond;
    }

    /**
    Shows the whole music: all of its time and all of its keys
    */
    public fit(): void {
        this.setSecondWidth(0.0);
        this.setFirstSecond(0.0);
        this.fitKeys();
    }

    private fitKeys(): void {
        let lowest = PianoRoll.KEY_COUNT;
        let highest = -1;
        for (let i = 0; i < this.tracks.size(); i++) {
            const track = this.tracks.get(i);
            if (!track.isVisible()) {
                continue;
            }
            for (let k = 0; k < track.getNoteCount(); k++) {
                lowest = Math.min(lowest, track.getNote(k).getKey());
                highest = Math.max(highest, track.getNote(k).getKey());
            }
        }
        if (highest < 0) {
            lowest = 36;
            highest = 84;
        }
        const area = this.getNotesBox().getHeight();
        this.setKeyHeight(Math.min(16.0, area / (highest - lowest + 3)));
        const middle = (PianoRoll.KEY_COUNT - 0.5 * (highest + lowest + 1)) * this.keyHeight;
        this.setKeyScroll(middle - 0.5 * area);
    }

    /**
    Zooms the time around a second that stays where it is
    */
    public zoomTime(factor: number, around: number): void {
        const place = (around - this.firstSecond) * this.secondWidth;
        this.setSecondWidth(this.secondWidth * factor);
        this.setFirstSecond(around - place / this.secondWidth);
    }

    /**
    Zooms the keys around a point of the surface that stays where it is
    */
    public zoomKeys(factor: number, y: number): void {
        const place = y - this.getNotesBox().getY();
        const key = (this.keyScroll + place) / this.keyHeight;
        this.setKeyHeight(this.keyHeight * factor);
        this.setKeyScroll(key * this.keyHeight - place);
    }

    /**
    Moves the notes some pixels, to the right and down
    */
    public moveNotes(dx: number, dy: number): void {
        this.setFirstSecond(this.firstSecond - dx / this.secondWidth);
        this.setKeyScroll(this.keyScroll - dy);
    }

    public setFirstSecond(second: number): void {
        const span = this.getNotesBox().getWidth() / this.secondWidth;
        this.firstSecond = Math.max(0.0, Math.min(this.duration - span, second));
    }

    public setMixerScroll(pixels: number): void {
        this.mixerScroll = Math.max(0.0, Math.min(this.getMixerWidth() - this.width, pixels));
    }

    public moveMixer(pixels: number): void {
        this.setMixerScroll(this.mixerScroll + pixels);
    }

    private setSecondWidth(pixels: number): void {
        const whole = this.getNotesBox().getWidth() / Math.max(0.001, this.duration);
        this.secondWidth = Math.max(Math.max(0.001, whole), Math.min(PianoRoll.MAXIMUM_SECOND_WIDTH, pixels));
    }

    private setKeyHeight(pixels: number): void {
        this.keyHeight = Math.max(
            Math.max(PianoRoll.MINIMUM_KEY_HEIGHT, this.getNotesBox().getHeight() / PianoRoll.KEY_COUNT),
            Math.min(PianoRoll.MAXIMUM_KEY_HEIGHT, pixels),
        );
    }

    private setKeyScroll(pixels: number): void {
        this.keyScroll = Math.max(
            0.0,
            Math.min(PianoRoll.KEY_COUNT * this.keyHeight - this.getNotesBox().getHeight(), pixels),
        );
    }

    /**
    The horizontal place of a second, and the second of a place
    */
    public getXOf(second: number): number {
        return this.getNotesBox().getX() + (second - this.firstSecond) * this.secondWidth;
    }

    public getSecondAt(x: number): number {
        return this.firstSecond + (x - this.getNotesBox().getX()) / this.secondWidth;
    }

    /**
    The upper side of the row of a key, and the key of a place
    */
    public getYOf(key: number): number {
        return this.getNotesBox().getY() + (PianoRoll.KEY_COUNT - 1 - key) * this.keyHeight - this.keyScroll;
    }

    public getKeyAt(y: number): number {
        return (
            PianoRoll.KEY_COUNT -
            1 -
            Math.trunc(Math.floor((y - this.getNotesBox().getY() + this.keyScroll) / this.keyHeight))
        );
    }

    //= Where the parts are ====================================================
    private getTrackButtonWidth(): number {
        return Math.max(
            16.0,
            Math.min(28.0, (this.width - 2.0 * 44.0 - 4.0 * PianoRoll.GAP) / Math.max(1, this.tracks.size()) - 3.0),
        );
    }

    /**
    The tracks that the mixer shows: the ones that the music uses
    */
    public getStripCount(): number {
        let count = 0;
        for (let i = 0; i < this.tracks.size(); i++) {
            count += this.tracks.get(i).isEmpty() ? 0 : 1;
        }
        return count;
    }

    private getStripWidth(): number {
        return Math.max(
            PianoRoll.STRIP_MINIMUM_WIDTH,
            Math.min(PianoRoll.STRIP_MAXIMUM_WIDTH, this.width / Math.max(1, this.getStripCount())),
        );
    }

    private getMixerWidth(): number {
        return this.getStripWidth() * this.getStripCount();
    }

    private isMixerScrolled(): boolean {
        return this.getMixerWidth() > this.width + 0.5;
    }

    /**
    The panel of the tracks, the one of the mixer and the one of the roll
    */
    public getTrackPanelBox(): PianoRollBox {
        return new PianoRollBox(0.0, 0.0, this.width, PianoRoll.TRACK_BAR_HEIGHT);
    }

    public getMixerPanelBox(): PianoRollBox {
        return new PianoRollBox(
            0.0,
            PianoRoll.TRACK_BAR_HEIGHT,
            this.width,
            PianoRoll.STRIP_HEIGHT + (this.isMixerScrolled() ? PianoRoll.SCROLL_SIZE : 0.0),
        );
    }

    /**
    The bar of the roll has a second row, with the output and the description, when they do not fit in the first one
    */
    public getRollBarBox(): PianoRollBox {
        return new PianoRollBox(
            0.0,
            this.getMixerPanelBox().getBottom(),
            this.width,
            this.isRollBarFolded() ? 2.0 * PianoRoll.ROLL_BAR_HEIGHT : PianoRoll.ROLL_BAR_HEIGHT,
        );
    }

    private isRollBarFolded(): boolean {
        return this.width < PianoRoll.OUTPUT_LEFT + PianoRoll.OUTPUT_WIDTH + PianoRoll.DESCRIPTION_WIDTH;
    }

    /**
    The strip of the mixer of a track, which may be out of the surface; it has no
    width for a track that the music does not use
    */
    public getStripBox(track: number): PianoRollBox {
        let place = 0;
        for (let i = 0; i < track; i++) {
            place += this.tracks.get(i).isEmpty() ? 0 : 1;
        }
        return new PianoRollBox(
            place * this.getStripWidth() - this.mixerScroll,
            PianoRoll.TRACK_BAR_HEIGHT,
            this.tracks.get(track).isEmpty() ? 0.0 : this.getStripWidth(),
            PianoRoll.STRIP_HEIGHT,
        );
    }

    /**
    Whether the visible tracks have keys with names of their own
    */
    public hasNamedKeys(): boolean {
        for (let i = 0; i < this.tracks.size(); i++) {
            if (this.tracks.get(i).isVisible() && this.tracks.get(i).hasKeyNames()) {
                return true;
            }
        }
        return false;
    }

    private getKeysWidth(): number {
        return this.hasNamedKeys() && this.width > 5.0 * PianoRoll.NAMED_KEYS_WIDTH
            ? PianoRoll.NAMED_KEYS_WIDTH
            : PianoRoll.PIANO_WIDTH;
    }

    public getNotesBox(): PianoRollBox {
        const left = this.getKeysWidth();
        const top = this.getRollBarBox().getBottom() + PianoRoll.RULER_HEIGHT;
        return new PianoRollBox(
            left,
            top,
            Math.max(1.0, this.width - left - PianoRoll.SCROLL_SIZE),
            Math.max(1.0, this.height - top - PianoRoll.MARKERS_HEIGHT - PianoRoll.SCROLL_SIZE),
        );
    }

    /**
    The box of a part that is always in the same place, or of a part of a track
    @param track the index of the track for the parts of one, or -1
    */
    public getBox(kind: PianoRollPartKind, track: number): PianoRollBox {
        const notes = this.getNotesBox();
        switch (kind) {
            case PianoRollPartKind.SHOW_ALL:
                return PianoRoll.barButton(0.0, PianoRoll.GAP, 44.0);
            case PianoRollPartKind.SHOW_NONE:
                return PianoRoll.barButton(0.0, PianoRoll.GAP + 48.0, 44.0);
            case PianoRollPartKind.TRACK:
                return PianoRoll.barButton(
                    0.0,
                    2.0 * PianoRoll.GAP + 96.0 + track * (this.getTrackButtonWidth() + 3.0),
                    this.getTrackButtonWidth(),
                );
            case PianoRollPartKind.MIXER:
                return this.getMixerPanelBox();
            case PianoRollPartKind.MIXER_SCROLL:
                return new PianoRollBox(
                    0.0,
                    PianoRoll.TRACK_BAR_HEIGHT + PianoRoll.STRIP_HEIGHT,
                    this.width,
                    this.isMixerScrolled() ? PianoRoll.SCROLL_SIZE : 0.0,
                );
            case PianoRollPartKind.RULER:
                return new PianoRollBox(
                    notes.getX(),
                    notes.getY() - PianoRoll.RULER_HEIGHT,
                    notes.getWidth(),
                    PianoRoll.RULER_HEIGHT,
                );
            case PianoRollPartKind.KEYS:
                return new PianoRollBox(0.0, notes.getY(), notes.getX(), notes.getHeight());
            case PianoRollPartKind.NOTES:
                return notes;
            case PianoRollPartKind.MARKERS:
                return new PianoRollBox(notes.getX(), notes.getBottom(), notes.getWidth(), PianoRoll.MARKERS_HEIGHT);
            case PianoRollPartKind.TIME_SCROLL:
                return new PianoRollBox(
                    notes.getX(),
                    notes.getBottom() + PianoRoll.MARKERS_HEIGHT,
                    notes.getWidth(),
                    PianoRoll.SCROLL_SIZE,
                );
            case PianoRollPartKind.KEY_SCROLL:
                return new PianoRollBox(notes.getRight(), notes.getY(), PianoRoll.SCROLL_SIZE, notes.getHeight());
            case PianoRollPartKind.VOLUME:
            case PianoRollPartKind.PAN:
            case PianoRollPartKind.VOLUME_VALUE:
            case PianoRollPartKind.PAN_VALUE:
            case PianoRollPartKind.MUTE:
            case PianoRollPartKind.SOLO:
                return PianoRoll.getStripPartBox(kind, this.getStripBox(track));
            default:
                return this.getRollButtonBox(kind, this.getRollBarBox().getY());
        }
    }

    private static barButton(top: number, x: number, buttonWidth: number): PianoRollBox {
        return new PianoRollBox(
            x,
            top + 0.5 * (PianoRoll.TRACK_BAR_HEIGHT - PianoRoll.BUTTON_HEIGHT),
            buttonWidth,
            PianoRoll.BUTTON_HEIGHT,
        );
    }

    private getRollButtonBox(kind: PianoRollPartKind, top: number): PianoRollBox {
        switch (kind) {
            case PianoRollPartKind.PLAY:
                return PianoRoll.barButton(top, PianoRoll.GAP, 34.0);
            case PianoRollPartKind.STOP:
                return PianoRoll.barButton(top, PianoRoll.GAP + 38.0, 34.0);
            case PianoRollPartKind.TIME_ZOOM_OUT:
                return PianoRoll.barButton(top, 250.0, 24.0);
            case PianoRollPartKind.TIME_ZOOM_IN:
                return PianoRoll.barButton(top, 277.0, 24.0);
            case PianoRollPartKind.KEY_ZOOM_OUT:
                return PianoRoll.barButton(top, 346.0, 24.0);
            case PianoRollPartKind.KEY_ZOOM_IN:
                return PianoRoll.barButton(top, 373.0, 24.0);
            case PianoRollPartKind.FIT:
                return PianoRoll.barButton(top, 407.0, 34.0);
            case PianoRollPartKind.FOLLOW:
                return PianoRoll.barButton(top, 445.0, 54.0);
            case PianoRollPartKind.OUTPUT:
                return PianoRoll.barButton(
                    this.isRollBarFolded() ? top + PianoRoll.ROLL_BAR_HEIGHT : top,
                    this.isRollBarFolded() ? PianoRoll.GAP : PianoRoll.OUTPUT_LEFT,
                    this.outputName.length === 0 ? 0.0 : PianoRoll.OUTPUT_WIDTH,
                );
            default:
                return new PianoRollBox(0.0, 0.0, 0.0, 0.0);
        }
    }

    private static getStripPartBox(kind: PianoRollPartKind, strip: PianoRollBox): PianoRollBox {
        const left = strip.getX() + PianoRoll.GAP;
        const right = strip.getRight() - PianoRoll.GAP;
        const first = strip.getY() + 30.0;
        const second = first + 22.0;
        const slider = Math.max(0.0, right - PianoRoll.VALUE_WIDTH - left - PianoRoll.SLIDER_LABEL_WIDTH);
        switch (kind) {
            case PianoRollPartKind.VOLUME:
                return new PianoRollBox(left + PianoRoll.SLIDER_LABEL_WIDTH, first, slider, PianoRoll.SLIDER_HEIGHT);
            case PianoRollPartKind.PAN:
                return new PianoRollBox(left + PianoRoll.SLIDER_LABEL_WIDTH, second, slider, PianoRoll.SLIDER_HEIGHT);
            case PianoRollPartKind.VOLUME_VALUE:
                return new PianoRollBox(
                    right - PianoRoll.VALUE_WIDTH,
                    first,
                    PianoRoll.VALUE_WIDTH,
                    PianoRoll.SLIDER_HEIGHT,
                );
            case PianoRollPartKind.PAN_VALUE:
                return new PianoRollBox(
                    right - PianoRoll.VALUE_WIDTH,
                    second,
                    PianoRoll.VALUE_WIDTH,
                    PianoRoll.SLIDER_HEIGHT,
                );
            case PianoRollPartKind.MUTE:
                return new PianoRollBox(
                    right - 2.0 * PianoRoll.SMALL_BUTTON - 3.0,
                    strip.getY() + 6.0,
                    PianoRoll.SMALL_BUTTON,
                    PianoRoll.SMALL_BUTTON,
                );
            default:
                return new PianoRollBox(
                    right - PianoRoll.SMALL_BUTTON,
                    strip.getY() + 6.0,
                    PianoRoll.SMALL_BUTTON,
                    PianoRoll.SMALL_BUTTON,
                );
        }
    }

    /**
    The part of a scroll bar (MIXER_SCROLL, TIME_SCROLL or KEY_SCROLL) that is
    dragged, as large as the part of the whole that is seen
    */
    public getThumbBox(kind: PianoRollPartKind): PianoRollBox {
        const bar = this.getBox(kind, -1);
        switch (kind) {
            case PianoRollPartKind.MIXER_SCROLL:
                return PianoRoll.thumbAcross(bar, this.mixerScroll, this.width, this.getMixerWidth());
            case PianoRollPartKind.TIME_SCROLL:
                return PianoRoll.thumbAcross(
                    bar,
                    this.firstSecond * this.secondWidth,
                    bar.getWidth(),
                    this.duration * this.secondWidth,
                );
            default: {
                const whole = PianoRoll.KEY_COUNT * this.keyHeight;
                const size = Math.min(
                    bar.getHeight(),
                    Math.max(PianoRoll.MINIMUM_THUMB, (bar.getHeight() * bar.getHeight()) / whole),
                );
                const free = whole - bar.getHeight();
                const top = free <= 0.0 ? 0.0 : (this.keyScroll / free) * (bar.getHeight() - size);
                return new PianoRollBox(bar.getX(), bar.getY() + top, bar.getWidth(), size);
            }
        }
    }

    private static thumbAcross(bar: PianoRollBox, first: number, seen: number, whole: number): PianoRollBox {
        const size = Math.min(
            bar.getWidth(),
            Math.max(PianoRoll.MINIMUM_THUMB, (bar.getWidth() * seen) / Math.max(0.001, whole)),
        );
        const free = whole - seen;
        const left = free <= 0.0 ? 0.0 : (first / free) * (bar.getWidth() - size);
        return new PianoRollBox(bar.getX() + left, bar.getY(), size, bar.getHeight());
    }

    /**
    Puts the first side of the thumb of a scroll bar in a place of the surface
    */
    public moveThumb(kind: PianoRollPartKind, place: number): void {
        const bar = this.getBox(kind, -1);
        const thumb = this.getThumbBox(kind);
        switch (kind) {
            case PianoRollPartKind.MIXER_SCROLL:
                this.setMixerScroll(
                    PianoRoll.partOf(place - bar.getX(), bar.getWidth() - thumb.getWidth()) *
                        (this.getMixerWidth() - this.width),
                );
                break;
            case PianoRollPartKind.TIME_SCROLL:
                this.setFirstSecond(
                    PianoRoll.partOf(place - bar.getX(), bar.getWidth() - thumb.getWidth()) *
                        (this.duration - bar.getWidth() / this.secondWidth),
                );
                break;
            default:
                this.setKeyScroll(
                    PianoRoll.partOf(place - bar.getY(), bar.getHeight() - thumb.getHeight()) *
                        (PianoRoll.KEY_COUNT * this.keyHeight - bar.getHeight()),
                );
                break;
        }
    }

    private static partOf(place: number, whole: number): number {
        return whole <= 0.0 ? 0.0 : Math.max(0.0, Math.min(1.0, place / whole));
    }

    /**
    The value of a slider (VOLUME or PAN), from 0 to 127, for a place of the
    surface
    */
    public getSliderValueAt(kind: PianoRollPartKind, track: number, x: number): number {
        const box = this.getBox(kind, track);
        return Math.trunc(Math.round(127.0 * PianoRoll.partOf(x - box.getX(), box.getWidth())));
    }

    /**
    Where a note is drawn, which may be out of the box of the notes
    */
    public getNoteBox(note: PianoRollNote): PianoRollBox {
        return new PianoRollBox(
            this.getXOf(note.getStart()),
            this.getYOf(note.getKey()),
            Math.max(2.0, (note.getEnd() - note.getStart()) * this.secondWidth),
            this.keyHeight,
        );
    }

    //= What is under a point ==================================================

    /**
    The part under a point of the surface
    */
    public findPart(x: number, y: number): PianoRollPart {
        if (this.getTrackPanelBox().contains(x, y)) {
            return this.findTrackButton(x, y);
        }
        if (this.getMixerPanelBox().contains(x, y)) {
            return this.findMixerPart(x, y);
        }
        for (let i = 0; i < PianoRoll.ROLL_PARTS.length; i++) {
            const kind = PianoRoll.ROLL_PARTS[i]!;
            if (this.getBox(kind, -1).contains(x, y)) {
                if (kind === PianoRollPartKind.NOTES) {
                    return this.findNote(x, y);
                }
                return kind === PianoRollPartKind.MARKERS ? this.findMarker(x) : new PianoRollPart(kind, -1, -1);
            }
        }
        return new PianoRollPart(PianoRollPartKind.NONE, -1, -1);
    }

    private findTrackButton(x: number, y: number): PianoRollPart {
        if (this.getBox(PianoRollPartKind.SHOW_ALL, -1).contains(x, y)) {
            return new PianoRollPart(PianoRollPartKind.SHOW_ALL, -1, -1);
        }
        if (this.getBox(PianoRollPartKind.SHOW_NONE, -1).contains(x, y)) {
            return new PianoRollPart(PianoRollPartKind.SHOW_NONE, -1, -1);
        }
        for (let i = 0; i < this.tracks.size(); i++) {
            if (this.getBox(PianoRollPartKind.TRACK, i).contains(x, y) && !this.tracks.get(i).isEmpty()) {
                return new PianoRollPart(PianoRollPartKind.TRACK, i, -1);
            }
        }
        return new PianoRollPart(PianoRollPartKind.NONE, -1, -1);
    }

    private findMixerPart(x: number, y: number): PianoRollPart {
        if (this.getBox(PianoRollPartKind.MIXER_SCROLL, -1).contains(x, y)) {
            return new PianoRollPart(PianoRollPartKind.MIXER_SCROLL, -1, -1);
        }
        for (let i = 0; i < this.tracks.size(); i++) {
            if (!this.getStripBox(i).contains(x, y)) {
                continue;
            }
            for (let k = 0; k < PianoRoll.STRIP_PARTS.length; k++) {
                if (this.getBox(PianoRoll.STRIP_PARTS[k]!, i).contains(x, y)) {
                    return new PianoRollPart(PianoRoll.STRIP_PARTS[k]!, i, -1);
                }
            }
            return new PianoRollPart(PianoRollPartKind.MIXER, i, -1);
        }
        return new PianoRollPart(PianoRollPartKind.MIXER, -1, -1);
    }

    /**
    The note under a point, the one drawn last when there are several; the notes
    thinner than 4 pixels are found from 2 pixels away
    */
    private findNote(x: number, y: number): PianoRollPart {
        const near = 2.0 / this.secondWidth;
        const second = this.getSecondAt(x);
        const key = this.getKeyAt(y);
        for (let i = this.tracks.size() - 1; i >= 0; i--) {
            const track = this.tracks.get(i);
            if (!track.isVisible()) {
                continue;
            }
            for (let k = track.getNoteCount() - 1; k >= 0; k--) {
                const note = track.getNote(k);
                if (
                    note.getKey() === key &&
                    second >= note.getStart() - near &&
                    second <= Math.max(note.getEnd(), note.getStart() + near) + near
                ) {
                    return new PianoRollPart(PianoRollPartKind.NOTE, i, k);
                }
            }
        }
        return new PianoRollPart(PianoRollPartKind.NOTES, -1, -1);
    }

    private findMarker(x: number): PianoRollPart {
        let found = new PianoRollPart(PianoRollPartKind.MARKERS, -1, -1);
        let best = PianoRoll.MARKER_REACH;
        for (let i = 0; i < this.tracks.size(); i++) {
            const track = this.tracks.get(i);
            if (!track.isVisible()) {
                continue;
            }
            for (let k = 0; k < track.getMarkerCount(); k++) {
                const distance = Math.abs(this.getXOf(track.getMarker(k).getTime()) - x);
                if (distance < best) {
                    best = distance;
                    found = new PianoRollPart(PianoRollPartKind.MARKER, i, k);
                }
            }
        }
        return found;
    }

    /**
    What to say about the part under the pointer, or an empty text
    */
    public describe(part: PianoRollPart): string {
        if (part.getTrack() < 0) {
            return this.describeButton(part.getKind());
        }
        const track = this.tracks.get(part.getTrack());
        const label = "channel " + track.getNumber();
        switch (part.getKind()) {
            case PianoRollPartKind.NOTE: {
                const note = track.getNote(part.getElement());
                return (
                    label +
                    ": " +
                    PianoRoll.getKeyName(track, note.getKey()) +
                    ", velocity " +
                    note.getVelocity() +
                    ", at " +
                    MediaPlayerBar.formatTime(note.getStart()) +
                    ", for " +
                    MediaPlayerBar.formatTime(note.getEnd() - note.getStart())
                );
            }
            case PianoRollPartKind.MARKER:
                return (
                    track.getMarker(part.getElement()).getText() +
                    ", at " +
                    MediaPlayerBar.formatTime(track.getMarker(part.getElement()).getTime())
                );
            case PianoRollPartKind.TRACK:
                return (track.isVisible() ? "hide " : "show ") + label + ": " + track.getName();
            case PianoRollPartKind.MUTE:
                return "mute " + label;
            case PianoRollPartKind.SOLO:
                return "hear only " + label;
            case PianoRollPartKind.VOLUME_VALUE:
                return "follow the volume of the music in " + label;
            case PianoRollPartKind.PAN_VALUE:
                return "follow the pan of the music in " + label;
            default:
                return label + ": " + track.getName();
        }
    }

    private describeButton(kind: PianoRollPartKind): string {
        switch (kind) {
            case PianoRollPartKind.SHOW_ALL:
                return "show every channel of the music";
            case PianoRollPartKind.SHOW_NONE:
                return "show no channel";
            case PianoRollPartKind.FIT:
                return "show the whole music";
            case PianoRollPartKind.FOLLOW:
                return "move the roll with the music while it plays";
            case PianoRollPartKind.RULER:
                return "go to a moment of the music";
            case PianoRollPartKind.OUTPUT:
                return this.outputNotice.length > 0
                    ? this.outputNotice
                    : "heard in " + this.outputName + ": click for another output";
            default:
                return "";
        }
    }

    /**
    The name of a key in a track: the one that the track gives it, or its note
    */
    public static getKeyName(track: PianoRollTrack, key: number): string {
        const own = track.getKeyName(key);
        return own.length === 0 ? GeneralMidi.getNoteName(key) : own;
    }
}
