/**
Port of `vsdk.toolkit.gui.music.pianoroll.PianoRollNote`.

A note of a `PianoRollTrack`: a key of the piano pressed from a second to
another one
*/
export class PianoRollNote {
    private readonly key: number;
    private readonly velocity: number;
    private readonly start: number;
    private readonly end: number;
    private readonly event: number;

    /**
    @param inVelocity how hard the key is pressed, from 0 to 127
    @param inEvent the index, in the music, of the event that presses the key
    */
    public constructor(inKey: number, inVelocity: number, inStart: number, inEnd: number, inEvent: number) {
        this.key = inKey;
        this.velocity = inVelocity;
        this.start = inStart;
        this.end = inEnd;
        this.event = inEvent;
    }

    public getKey(): number {
        return this.key;
    }

    public getVelocity(): number {
        return this.velocity;
    }

    public getStart(): number {
        return this.start;
    }

    public getEnd(): number {
        return this.end;
    }

    public getEvent(): number {
        return this.event;
    }
}
