import type { ArrayList } from "../../../../../java/util/ArrayList.js";
import { ColorRgb } from "../../../common/color/ColorRgb.js";
import type { PianoRollMarker } from "./PianoRollMarker.js";
import type { PianoRollNote } from "./PianoRollNote.js";
import type { PianoRollValues } from "./PianoRollValues.js";

/**
Port of `vsdk.toolkit.gui.music.pianoroll.PianoRollTrack`.

A track of a `PianoRoll`: its notes and its other events, with the number and
the name that tell it apart, and the state that the user gives it: whether it
is shown, and its mixer. It knows nothing about the format of the music: a
track of it is a channel of MIDI (`MidiPianoRollTracks`), but it may be
anything with notes.
*/
export class PianoRollTrack {
    /// The volume and the pan of a track that follows the ones of the music
    public static readonly OF_THE_MUSIC = -1;
    private readonly number: number;
    private readonly name: string;
    private readonly keyNames: ArrayList<string>;
    private readonly notes: ArrayList<PianoRollNote>;
    private readonly markers: ArrayList<PianoRollMarker>;
    private readonly volumes: PianoRollValues;
    private readonly pans: PianoRollValues;
    private color: ColorRgb;
    private visible: boolean;
    private muted: boolean;
    private soloed: boolean;
    private volume: number;
    private pan: number;

    /**
    @param inNumber the number that the user sees
    @param inKeyNames the name of each key, from 0, when they are not the
    notes of a piano (the instruments of a percussion); empty when they are
    @param inNotes in the order in which they start
    @param inMarkers in the order in which they happen
    */
    public constructor(
        inNumber: number,
        inName: string,
        inKeyNames: ArrayList<string>,
        inNotes: ArrayList<PianoRollNote>,
        inMarkers: ArrayList<PianoRollMarker>,
        inVolumes: PianoRollValues,
        inPans: PianoRollValues,
    ) {
        this.number = inNumber;
        this.name = inName;
        this.keyNames = inKeyNames;
        this.notes = inNotes;
        this.markers = inMarkers;
        this.volumes = inVolumes;
        this.pans = inPans;
        this.color = new ColorRgb(1.0, 1.0, 1.0);
        this.visible = true;
        this.muted = false;
        this.soloed = false;
        this.volume = PianoRollTrack.OF_THE_MUSIC;
        this.pan = PianoRollTrack.OF_THE_MUSIC;
    }

    public getNumber(): number {
        return this.number;
    }

    public getName(): string {
        return this.name;
    }

    /**
    Whether its keys have names of their own, and are not the notes of a piano
    */
    public hasKeyNames(): boolean {
        return this.keyNames.size() > 0;
    }

    /**
    The name of a key, or an empty one when the track has none for it
    */
    public getKeyName(key: number): string {
        return key >= 0 && key < this.keyNames.size() ? this.keyNames.get(key) : "";
    }

    public getNoteCount(): number {
        return this.notes.size();
    }

    public getNote(index: number): PianoRollNote {
        return this.notes.get(index);
    }

    public getMarkerCount(): number {
        return this.markers.size();
    }

    public getMarker(index: number): PianoRollMarker {
        return this.markers.get(index);
    }

    /**
    Whether the music has nothing in this track
    */
    public isEmpty(): boolean {
        return this.notes.isEmpty() && this.markers.isEmpty();
    }

    public getColor(): ColorRgb {
        return this.color;
    }

    public setColor(inColor: ColorRgb): void {
        this.color = inColor;
    }

    /**
    Whether its notes are drawn; it is heard in any case
    */
    public isVisible(): boolean {
        return this.visible;
    }

    public setVisible(inVisible: boolean): void {
        this.visible = inVisible;
    }

    public isMuted(): boolean {
        return this.muted;
    }

    public setMuted(inMuted: boolean): void {
        this.muted = inMuted;
    }

    /**
    Whether it is one of the only tracks heard
    */
    public isSoloed(): boolean {
        return this.soloed;
    }

    public setSoloed(inSoloed: boolean): void {
        this.soloed = inSoloed;
    }

    /**
    The volume that the user set, from 0 to 127, or OF_THE_MUSIC
    */
    public getVolume(): number {
        return this.volume;
    }

    public setVolume(inVolume: number): void {
        this.volume = inVolume;
    }

    /**
    The pan that the user set, from 0 (left) to 127 (right), or OF_THE_MUSIC
    */
    public getPan(): number {
        return this.pan;
    }

    public setPan(inPan: number): void {
        this.pan = inPan;
    }

    /**
    The volume that is heard at a second
    */
    public getVolumeAt(time: number): number {
        return this.volume === PianoRollTrack.OF_THE_MUSIC ? this.volumes.getValueAt(time) : this.volume;
    }

    public getPanAt(time: number): number {
        return this.pan === PianoRollTrack.OF_THE_MUSIC ? this.pans.getValueAt(time) : this.pan;
    }
}
