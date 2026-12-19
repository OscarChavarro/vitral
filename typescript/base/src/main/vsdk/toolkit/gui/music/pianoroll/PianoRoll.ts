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
  time, the keys of the piano, the notes, the other events beside them, and the
  scroll bars.

The roll has two layouts. In the horizontal one the piano is at the left, the
time goes to the right, and what is heard is under a line that moves over the
notes. In the vertical one the piano is at the bottom and the notes fall to it:
what is heard is always what touches the piano, so the second at that side is
the position of the music, and moving the notes moves the music.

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
    /// The width of the ruler in the vertical layout
    public static readonly RULER_WIDTH = 44.0;
    public static readonly MARKERS_HEIGHT = 22.0;
    public static readonly SCROLL_SIZE = 12.0;
    public static readonly PIANO_WIDTH = 48.0;

    /// The width of the keys when they have names of their own
    public static readonly NAMED_KEYS_WIDTH = 128.0;
    public static readonly GAP = 6.0;
    public static readonly KEY_COUNT = 128;

    /// How far the pointer finds a marker, in pixels
    public static readonly MARKER_REACH = 4.0;

    private static readonly KEYS_OF_OCTAVE = 12;
    /// Where the front of each white key of an octave starts, in keys, and where the octave ends: its back is between
    /// the ones of the black keys, and all the backs have the same width, as in a piano
    private static readonly WHITE_KEY_STARTS: readonly number[] = [
        0.0,
        5.0 / 3.0,
        10.0 / 3.0,
        5.0,
        6.75,
        8.5,
        10.25,
        12.0,
    ];
    /// The white keys before each key of an octave
    private static readonly WHITE_KEYS_BEFORE: readonly number[] = [0, 1, 1, 2, 2, 3, 4, 4, 5, 5, 6, 6];
    /// The part of a white key that a black one has along it
    private static readonly BLACK_KEY_LENGTH = 0.62;
    private static readonly LONGEST_PIANO = 110.0;
    private static readonly SHORTEST_PIANO = 40.0;
    /// The part of the roll that the piano takes in the vertical layout, between the two lengths
    private static readonly PIANO_PART = 0.28;
    private static readonly BUTTON_HEIGHT = 24.0;
    private static readonly LAYOUT_BUTTON_WIDTH = 114.0;
    /// The width from which the button of the layout has its name
    private static readonly NAMED_LAYOUT_WIDTH = 660.0;
    private static readonly SMALL_BUTTON = 18.0;
    private static readonly OUTPUT_LEFT = 505.0;
    private static readonly OUTPUT_WIDTH = 260.0;

    /// The least width of the text that describes what is under the pointer, beside the output
    private static readonly DESCRIPTION_WIDTH = 240.0;
    private static readonly SLIDER_LABEL_WIDTH = 30.0;
    private static readonly VALUE_WIDTH = 34.0;
    private static readonly SLIDER_HEIGHT = 16.0;
    private static readonly MINIMUM_THUMB = 24.0;
    private static readonly MINIMUM_KEY_SIZE = 3.0;
    private static readonly MAXIMUM_KEY_SIZE = 28.0;
    /// The largest key that shows all the ones of the music in the horizontal layout
    private static readonly FITTED_KEY_SIZE = 16.0;
    private static readonly INITIAL_SECOND_SIZE = 60.0;
    private static readonly MAXIMUM_SECOND_SIZE = 3000.0;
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
    /// Whether the notes fall to the piano
    private vertical: boolean;
    /// The pixels of a second along the time, and of a key along the piano
    private secondSize: number;
    private keySize: number;
    /// The second at the first side of the notes (the left one, or the one of the piano when they fall to it), and the
    /// pixels of the keys before their first side (over them the highest keys, or at their left the lowest ones)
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
    private pointerX: number;
    private pointerY: number;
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
        this.vertical = false;
        this.secondSize = PianoRoll.INITIAL_SECOND_SIZE;
        this.keySize = PianoRoll.MINIMUM_KEY_SIZE;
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
        this.pointerX = 0.0;
        this.pointerY = 0.0;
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
        if (this.vertical) {
            this.setFirstSecond(this.position);
        } else if (this.playing && this.following) {
            this.setFirstSecond(this.position - PianoRoll.FOLLOWED_PLACE * this.getTimeSpan());
        }
    }

    /**
    Whether the roll moves with what is heard while it plays: in the vertical
    layout it always does
    */
    public isFollowing(): boolean {
        return this.vertical || this.following;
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
    Why the music is not heard in another output, said at its button and where nothing else is said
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
                    this.revealTime(track.getNote(k).getStart(), track.getNote(k).getEnd());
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
        this.revealTime(time, time);
    }

    /**
    A note that is seen in part stays where it is
    */
    private revealTime(start: number, end: number): void {
        const span = this.getTimeSpan();
        if (end < this.firstSecond || start > this.firstSecond + 0.95 * span) {
            this.setFirstSecond(start - 0.5 * span);
        }
    }

    private revealKey(key: number): void {
        const first = this.getKeysBefore(key) * this.keySize;
        if (first < this.keyScroll || first + this.keySize > this.keyScroll + this.getKeysLength()) {
            this.setKeyScroll(first - 0.5 * this.getKeysLength());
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

    /**
    Where the pointer is, for the text beside it
    */
    public setPointer(x: number, y: number): void {
        this.pointerX = x;
        this.pointerY = y;
    }

    public getPointerX(): number {
        return this.pointerX;
    }

    public getPointerY(): number {
        return this.pointerY;
    }

    //= The view ===============================================================

    /**
    Whether the notes fall to the piano, at the bottom of the roll
    */
    public isVertical(): boolean {
        return this.vertical;
    }

    /**
    The other layout shows the moment that is heard, and all the keys of the
    music
    */
    public setVertical(inVertical: boolean): void {
        if (this.vertical === inVertical) {
            return;
        }
        this.vertical = inVertical;
        this.setSecondSize(this.secondSize);
        this.setFirstSecond(
            this.vertical ? this.position : this.position - PianoRoll.FOLLOWED_PLACE * this.getTimeSpan(),
        );
        if (this.framed) {
            this.fitKeys();
        }
    }

    /**
    The pixels of the notes along the time and along the keys
    */
    private getTimeLength(): number {
        return this.vertical ? this.getNotesBox().getHeight() : this.getNotesBox().getWidth();
    }

    private getKeysLength(): number {
        return this.vertical ? this.getNotesBox().getWidth() : this.getNotesBox().getHeight();
    }

    /**
    The seconds that are seen
    */
    public getTimeSpan(): number {
        return this.getTimeLength() / this.secondSize;
    }

    /**
    The keys before one from the first side of the notes: the higher ones over
    it, or the lower ones at its left
    */
    private getKeysBefore(key: number): number {
        return this.vertical ? key : PianoRoll.KEY_COUNT - 1 - key;
    }

    /**
    The size of the surface. The first time, the keys take the size that shows
    every one of the music.
    */
    public reshape(inWidth: number, inHeight: number): void {
        this.width = inWidth;
        this.height = inHeight;
        if (!this.framed && this.width > 0.0 && this.height > 0.0) {
            this.framed = true;
            this.fitKeys();
        }
        this.setSecondSize(this.secondSize);
        this.setFirstSecond(this.firstSecond);
        this.setKeySize(this.keySize);
        this.setKeyScroll(this.keyScroll);
        this.setMixerScroll(this.mixerScroll);
    }

    public getWidth(): number {
        return this.width;
    }

    public getHeight(): number {
        return this.height;
    }

    public getSecondSize(): number {
        return this.secondSize;
    }

    public getKeySize(): number {
        return this.keySize;
    }

    public getFirstSecond(): number {
        return this.firstSecond;
    }

    /**
    Shows the whole music: all of its time and all of its keys
    */
    public fit(): void {
        this.setSecondSize(0.0);
        this.setFirstSecond(this.vertical ? this.position : 0.0);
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
        this.setKeySize(
            Math.min(
                this.vertical ? PianoRoll.MAXIMUM_KEY_SIZE : PianoRoll.FITTED_KEY_SIZE,
                this.getKeysLength() / (highest - lowest + 3),
            ),
        );
        const middle = 0.5 * (this.getKeysBefore(lowest) + this.getKeysBefore(highest) + 1) * this.keySize;
        this.setKeyScroll(middle - 0.5 * this.getKeysLength());
    }

    /**
    Zooms the time around a second that stays where it is: in the vertical layout,
    the one that is heard
    */
    public zoomTime(factor: number, around: number): void {
        if (this.vertical) {
            this.setSecondSize(this.secondSize * factor);
            return;
        }
        const place = (around - this.firstSecond) * this.secondSize;
        this.setSecondSize(this.secondSize * factor);
        this.setFirstSecond(around - place / this.secondSize);
    }

    /**
    Zooms the keys around a point of the surface that stays where it is
    */
    public zoomKeys(factor: number, x: number, y: number): void {
        const place = this.vertical ? x - this.getNotesBox().getX() : y - this.getNotesBox().getY();
        const key = (this.keyScroll + place) / this.keySize;
        this.setKeySize(this.keySize * factor);
        this.setKeyScroll(key * this.keySize - place);
    }

    /**
    Moves the notes some pixels, to the right and down
    */
    public moveNotes(dx: number, dy: number): void {
        this.setFirstSecond(this.firstSecond + (this.vertical ? dy : -dx) / this.secondSize);
        this.setKeyScroll(this.keyScroll - (this.vertical ? dx : dy));
    }

    public setFirstSecond(second: number): void {
        this.firstSecond = Math.max(0.0, Math.min(this.getLastFirstSecond(), second));
    }

    /**
    The last second that the first side of the notes shows: the notes that fall
    go on until the last one is in the piano
    */
    private getLastFirstSecond(): number {
        return this.vertical ? this.duration : this.duration - this.getTimeSpan();
    }

    public setMixerScroll(pixels: number): void {
        this.mixerScroll = Math.max(0.0, Math.min(this.getMixerWidth() - this.width, pixels));
    }

    public moveMixer(pixels: number): void {
        this.setMixerScroll(this.mixerScroll + pixels);
    }

    private setSecondSize(pixels: number): void {
        const whole = this.getTimeLength() / Math.max(0.001, this.duration);
        this.secondSize = Math.max(Math.max(0.001, whole), Math.min(PianoRoll.MAXIMUM_SECOND_SIZE, pixels));
    }

    private setKeySize(pixels: number): void {
        this.keySize = Math.max(
            Math.max(PianoRoll.MINIMUM_KEY_SIZE, this.getKeysLength() / PianoRoll.KEY_COUNT),
            Math.min(PianoRoll.MAXIMUM_KEY_SIZE, pixels),
        );
    }

    private setKeyScroll(pixels: number): void {
        this.keyScroll = Math.max(0.0, Math.min(PianoRoll.KEY_COUNT * this.keySize - this.getKeysLength(), pixels));
    }

    /**
    The place of a second along the time, which is an x, or a y when the notes
    fall, and the second of a point
    */
    public getPlaceOf(second: number): number {
        return this.vertical
            ? this.getNotesBox().getBottom() - (second - this.firstSecond) * this.secondSize
            : this.getNotesBox().getX() + (second - this.firstSecond) * this.secondSize;
    }

    public getSecondAt(x: number, y: number): number {
        return (
            this.firstSecond +
            (this.vertical ? this.getNotesBox().getBottom() - y : x - this.getNotesBox().getX()) / this.secondSize
        );
    }

    /**
    The rectangle of a time in an area beside the notes or over them, which may be
    out of it
    */
    public getTimeBox(start: number, size: number, area: PianoRollBox): PianoRollBox {
        return this.vertical
            ? new PianoRollBox(area.getX(), this.getPlaceOf(start) - size, area.getWidth(), size)
            : new PianoRollBox(this.getPlaceOf(start), area.getY(), size, area.getHeight());
    }

    /**
    The rectangle of a key in an area beside the notes or over them, which may be
    out of it, and the key of a point
    */
    public getKeyBox(key: number, area: PianoRollBox): PianoRollBox {
        const before = this.getKeysBefore(key) * this.keySize - this.keyScroll;
        return this.vertical
            ? new PianoRollBox(this.getNotesBox().getX() + before, area.getY(), this.keySize, area.getHeight())
            : new PianoRollBox(area.getX(), this.getNotesBox().getY() + before, area.getWidth(), this.keySize);
    }

    public getKeyAt(x: number, y: number): number {
        const place = this.vertical ? x - this.getNotesBox().getX() : y - this.getNotesBox().getY();
        const before = Math.floor((place + this.keyScroll) / this.keySize);
        return this.vertical ? before : PianoRoll.KEY_COUNT - 1 - before;
    }

    /**
    The lowest key and the highest one that are seen
    */
    public getLowestKey(): number {
        const notes = this.getNotesBox();
        return Math.max(0, this.getKeyAt(notes.getX(), notes.getBottom() - 0.5));
    }

    public getHighestKey(): number {
        const notes = this.getNotesBox();
        return Math.min(PianoRoll.KEY_COUNT - 1, this.getKeyAt(notes.getRight() - 0.5, notes.getY()));
    }

    /**
    A key of the piano of the vertical layout, which may be out of it. The black
    ones are as wide as the notes that fall to them, and are drawn over the
    white ones; the notes of these fall to their part between the black ones.
    */
    public getPianoKeyBox(key: number): PianoRollBox {
        const piano = this.getBox(PianoRollPartKind.KEYS, -1);
        if (GeneralMidi.isBlackKey(key)) {
            const back = this.getKeyBox(key, piano);
            return new PianoRollBox(
                back.getX(),
                back.getY(),
                back.getWidth(),
                PianoRoll.BLACK_KEY_LENGTH * back.getHeight(),
            );
        }
        const white = PianoRoll.WHITE_KEYS_BEFORE[key % PianoRoll.KEYS_OF_OCTAVE]!;
        const left = this.getKeyBox(key - (key % PianoRoll.KEYS_OF_OCTAVE), piano).getX();
        return new PianoRollBox(
            left + PianoRoll.WHITE_KEY_STARTS[white]! * this.keySize,
            piano.getY(),
            (PianoRoll.WHITE_KEY_STARTS[white + 1]! - PianoRoll.WHITE_KEY_STARTS[white]!) * this.keySize,
            piano.getHeight(),
        );
    }

    /**
    The key of the piano of the vertical layout at a point, or -1
    */
    private findPianoKey(x: number, y: number): number {
        const back = this.getKeyAt(x, y);
        let found = -1;
        for (let key = Math.max(0, back - 1); key <= Math.min(PianoRoll.KEY_COUNT - 1, back + 1); key++) {
            if ((found < 0 || GeneralMidi.isBlackKey(key)) && this.getPianoKeyBox(key).contains(x, y)) {
                found = key;
            }
        }
        return found;
    }

    //= Where the parts are ====================================================
    private getTrackButtonWidth(): number {
        const bar = this.width - 2.0 * 44.0 - 5.0 * PianoRoll.GAP - this.getLayoutButtonWidth();
        return Math.max(16.0, Math.min(28.0, bar / Math.max(1, this.tracks.size()) - 3.0));
    }

    /**
    The button of the layout is only its check box in a narrow roll
    */
    private getLayoutButtonWidth(): number {
        return this.width < PianoRoll.NAMED_LAYOUT_WIDTH ? PianoRoll.BUTTON_HEIGHT : PianoRoll.LAYOUT_BUTTON_WIDTH;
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
        const bar = this.getRollBarBox().getBottom();
        if (this.vertical) {
            const bottom = this.height - PianoRoll.SCROLL_SIZE - this.getPianoLength();
            return new PianoRollBox(
                PianoRoll.RULER_WIDTH,
                bar,
                Math.max(1.0, this.width - PianoRoll.RULER_WIDTH - PianoRoll.MARKERS_HEIGHT - PianoRoll.SCROLL_SIZE),
                Math.max(1.0, bottom - bar),
            );
        }
        const left = this.getKeysWidth();
        const top = bar + PianoRoll.RULER_HEIGHT;
        return new PianoRollBox(
            left,
            top,
            Math.max(1.0, this.width - left - PianoRoll.SCROLL_SIZE),
            Math.max(1.0, this.height - top - PianoRoll.MARKERS_HEIGHT - PianoRoll.SCROLL_SIZE),
        );
    }

    /**
    The length of the white keys of the piano of the vertical layout
    */
    private getPianoLength(): number {
        return Math.max(
            PianoRoll.SHORTEST_PIANO,
            Math.min(PianoRoll.LONGEST_PIANO, PianoRoll.PIANO_PART * (this.height - this.getRollBarBox().getBottom())),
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
            case PianoRollPartKind.VERTICAL_LAYOUT:
                return PianoRoll.barButton(
                    0.0,
                    this.width - PianoRoll.GAP - this.getLayoutButtonWidth(),
                    this.getLayoutButtonWidth(),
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
            case PianoRollPartKind.NOTES:
                return notes;
            case PianoRollPartKind.RULER:
            case PianoRollPartKind.KEYS:
            case PianoRollPartKind.MARKERS:
            case PianoRollPartKind.TIME_SCROLL:
            case PianoRollPartKind.KEY_SCROLL:
                return this.vertical
                    ? this.getPartBesideFallingNotes(kind, notes)
                    : PianoRoll.getPartBesideNotes(kind, notes);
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

    private static getPartBesideNotes(kind: PianoRollPartKind, notes: PianoRollBox): PianoRollBox {
        switch (kind) {
            case PianoRollPartKind.RULER:
                return new PianoRollBox(
                    notes.getX(),
                    notes.getY() - PianoRoll.RULER_HEIGHT,
                    notes.getWidth(),
                    PianoRoll.RULER_HEIGHT,
                );
            case PianoRollPartKind.KEYS:
                return new PianoRollBox(0.0, notes.getY(), notes.getX(), notes.getHeight());
            case PianoRollPartKind.MARKERS:
                return new PianoRollBox(notes.getX(), notes.getBottom(), notes.getWidth(), PianoRoll.MARKERS_HEIGHT);
            case PianoRollPartKind.TIME_SCROLL:
                return new PianoRollBox(
                    notes.getX(),
                    notes.getBottom() + PianoRoll.MARKERS_HEIGHT,
                    notes.getWidth(),
                    PianoRoll.SCROLL_SIZE,
                );
            default:
                return new PianoRollBox(notes.getRight(), notes.getY(), PianoRoll.SCROLL_SIZE, notes.getHeight());
        }
    }

    private getPartBesideFallingNotes(kind: PianoRollPartKind, notes: PianoRollBox): PianoRollBox {
        switch (kind) {
            case PianoRollPartKind.RULER:
                return new PianoRollBox(0.0, notes.getY(), notes.getX(), notes.getHeight());
            case PianoRollPartKind.KEYS:
                return new PianoRollBox(notes.getX(), notes.getBottom(), notes.getWidth(), this.getPianoLength());
            case PianoRollPartKind.MARKERS:
                return new PianoRollBox(notes.getRight(), notes.getY(), PianoRoll.MARKERS_HEIGHT, notes.getHeight());
            case PianoRollPartKind.TIME_SCROLL:
                return new PianoRollBox(
                    notes.getRight() + PianoRoll.MARKERS_HEIGHT,
                    notes.getY(),
                    PianoRoll.SCROLL_SIZE,
                    notes.getHeight(),
                );
            default:
                return new PianoRollBox(
                    notes.getX(),
                    notes.getBottom() + this.getPianoLength(),
                    notes.getWidth(),
                    PianoRoll.SCROLL_SIZE,
                );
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
    Whether a scroll bar (MIXER_SCROLL, TIME_SCROLL or KEY_SCROLL) is moved up and
    down
    */
    public isUpright(kind: PianoRollPartKind): boolean {
        return this.vertical ? kind === PianoRollPartKind.TIME_SCROLL : kind === PianoRollPartKind.KEY_SCROLL;
    }

    /**
    The part of a scroll bar that is dragged, as large as the part of the whole
    that is seen. The one of the time goes up with the music when the notes fall.
    */
    public getThumbBox(kind: PianoRollPartKind): PianoRollBox {
        const bar = this.getBox(kind, -1);
        switch (kind) {
            case PianoRollPartKind.MIXER_SCROLL:
                return PianoRoll.thumbOf(
                    bar,
                    false,
                    PianoRoll.partOf(this.mixerScroll, this.getMixerWidth() - this.width),
                    this.width / Math.max(0.001, this.getMixerWidth()),
                );
            case PianoRollPartKind.TIME_SCROLL: {
                const part = PianoRoll.partOf(this.firstSecond, this.getLastFirstSecond());
                return PianoRoll.thumbOf(
                    bar,
                    this.vertical,
                    this.vertical ? 1.0 - part : part,
                    this.getTimeSpan() / Math.max(0.001, this.getLastFirstSecond() + this.getTimeSpan()),
                );
            }
            default: {
                const whole = PianoRoll.KEY_COUNT * this.keySize;
                return PianoRoll.thumbOf(
                    bar,
                    !this.vertical,
                    PianoRoll.partOf(this.keyScroll, whole - this.getKeysLength()),
                    this.getKeysLength() / whole,
                );
            }
        }
    }

    private static thumbOf(bar: PianoRollBox, upright: boolean, part: number, seen: number): PianoRollBox {
        const length = upright ? bar.getHeight() : bar.getWidth();
        const size = Math.min(length, Math.max(PianoRoll.MINIMUM_THUMB, length * seen));
        const before = part * (length - size);
        return upright
            ? new PianoRollBox(bar.getX(), bar.getY() + before, bar.getWidth(), size)
            : new PianoRollBox(bar.getX() + before, bar.getY(), size, bar.getHeight());
    }

    /**
    Puts the first side of the thumb of a scroll bar in a place of the surface,
    an x, or a y in the ones that are upright
    */
    public moveThumb(kind: PianoRollPartKind, place: number): void {
        const bar = this.getBox(kind, -1);
        const thumb = this.getThumbBox(kind);
        const part = this.isUpright(kind)
            ? PianoRoll.partOf(place - bar.getY(), bar.getHeight() - thumb.getHeight())
            : PianoRoll.partOf(place - bar.getX(), bar.getWidth() - thumb.getWidth());
        switch (kind) {
            case PianoRollPartKind.MIXER_SCROLL:
                this.setMixerScroll(part * (this.getMixerWidth() - this.width));
                break;
            case PianoRollPartKind.TIME_SCROLL:
                this.setFirstSecond((this.vertical ? 1.0 - part : part) * this.getLastFirstSecond());
                break;
            default:
                this.setKeyScroll(part * (PianoRoll.KEY_COUNT * this.keySize - this.getKeysLength()));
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
        return Math.round(127.0 * PianoRoll.partOf(x - box.getX(), box.getWidth()));
    }

    /**
    Where a note is drawn, which may be out of the box of the notes
    */
    public getNoteBox(note: PianoRollNote): PianoRollBox {
        return this.getTimeBox(
            note.getStart(),
            Math.max(2.0, (note.getEnd() - note.getStart()) * this.secondSize),
            this.getKeyBox(note.getKey(), this.getNotesBox()),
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
                if (kind === PianoRollPartKind.MARKERS) {
                    return this.findMarker(this.vertical ? y : x);
                }
                return new PianoRollPart(
                    kind,
                    -1,
                    this.vertical && kind === PianoRollPartKind.KEYS ? this.findPianoKey(x, y) : -1,
                );
            }
        }
        return new PianoRollPart(PianoRollPartKind.NONE, -1, -1);
    }

    private findTrackButton(x: number, y: number): PianoRollPart {
        if (this.getBox(PianoRollPartKind.VERTICAL_LAYOUT, -1).contains(x, y)) {
            return new PianoRollPart(PianoRollPartKind.VERTICAL_LAYOUT, -1, -1);
        }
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
        const near = 2.0 / this.secondSize;
        const second = this.getSecondAt(x, y);
        const key = this.getKeyAt(x, y);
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

    /**
    @param place along the time, as the one of `getPlaceOf`
    */
    private findMarker(place: number): PianoRollPart {
        let found = new PianoRollPart(PianoRollPartKind.MARKERS, -1, -1);
        let best = PianoRoll.MARKER_REACH;
        for (let i = 0; i < this.tracks.size(); i++) {
            const track = this.tracks.get(i);
            if (!track.isVisible()) {
                continue;
            }
            for (let k = 0; k < track.getMarkerCount(); k++) {
                const distance = Math.abs(this.getPlaceOf(track.getMarker(k).getTime()) - place);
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
                return this.vertical
                    ? "the notes that fall always follow the music"
                    : "move the roll with the music while it plays";
            case PianoRollPartKind.VERTICAL_LAYOUT:
                return this.vertical ? "show the piano at the left" : "show the notes falling to the piano";
            case PianoRollPartKind.RULER:
                return "go to a moment of the music";
            case PianoRollPartKind.OUTPUT:
                return this.outputNotice.length > 0
                    ? this.outputNotice
                    : "heard in " + this.outputName + ": click for another output";
            default:
                return this.outputNotice;
        }
    }

    /**
    The text beside the pointer: in the vertical layout, where the keys have no
    names, the name of the key of the note or of the piano under it, or else an
    empty text
    */
    public getPointerText(): string {
        if (this.vertical && this.hovered.getKind() === PianoRollPartKind.NOTE) {
            const track = this.tracks.get(this.hovered.getTrack());
            return PianoRoll.getKeyName(track, track.getNote(this.hovered.getElement()).getKey());
        }
        if (!this.vertical || this.hovered.getKind() !== PianoRollPartKind.KEYS || this.hovered.getElement() < 0) {
            return "";
        }
        const note = GeneralMidi.getNoteName(this.hovered.getElement());
        const own = this.getOwnKeyName(this.hovered.getElement());
        return own.length === 0 ? note : note + ": " + own;
    }

    /**
    The name that the first visible track with names of its own gives to a key, or
    an empty text
    */
    public getOwnKeyName(key: number): string {
        for (let i = 0; i < this.tracks.size(); i++) {
            if (this.tracks.get(i).isVisible() && this.tracks.get(i).hasKeyNames()) {
                return this.tracks.get(i).getKeyName(key);
            }
        }
        return "";
    }

    /**
    The name of a key in a track: the one that the track gives it, or its note
    */
    public static getKeyName(track: PianoRollTrack, key: number): string {
        const own = track.getKeyName(key);
        return own.length === 0 ? GeneralMidi.getNoteName(key) : own;
    }
}
