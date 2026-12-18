/**
Port of `vsdk.toolkit.gui.music.pianoroll.PianoRollMarker`.

An event of a `PianoRollTrack` that is not a note: a change of program, of a
controller, of the pitch bend... at a second, with what it says
*/
export class PianoRollMarker {
    private readonly time: number;
    private readonly text: string;
    private readonly event: number;

    /**
    @param inEvent the index of the event in the music
    */
    public constructor(inTime: number, inText: string, inEvent: number) {
        this.time = inTime;
        this.text = inText;
        this.event = inEvent;
    }

    public getTime(): number {
        return this.time;
    }

    public getText(): string {
        return this.text;
    }

    public getEvent(): number {
        return this.event;
    }
}
