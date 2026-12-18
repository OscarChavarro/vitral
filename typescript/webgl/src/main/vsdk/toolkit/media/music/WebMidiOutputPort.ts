import type { MidiOutputPort } from "@vitral/base";

/** A `MidiOutputPort` of the browsers: an output of the Web MIDI API, with the clock of the page. */
export class WebMidiOutputPort implements MidiOutputPort {
    private static readonly MILLISECONDS = 1000.0;

    public constructor(private readonly output: MIDIOutput) {}

    public getName(): string {
        return this.output.name ?? this.output.id;
    }

    public isConnected(): boolean {
        return this.output.state === "connected";
    }

    public getTime(): number {
        return performance.now() / WebMidiOutputPort.MILLISECONDS;
    }

    public send(message: Uint8Array, time: number): void {
        // A port that was disconnected while it plays refuses the messages
        if (this.isConnected()) {
            this.output.send(Array.from(message), time * WebMidiOutputPort.MILLISECONDS);
        }
    }
}
