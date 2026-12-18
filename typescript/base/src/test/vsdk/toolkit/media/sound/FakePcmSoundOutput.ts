// Port of java/base/src/test/vsdk/toolkit/media/sound/FakePcmSoundOutput.ts
import type { PcmSoundOutput } from "vsdk/toolkit/media/sound/PcmSoundOutput.js";

/**
A `PcmSoundOutput` of the tests, silent, with a clock that the test moves.
*/
export class FakePcmSoundOutput implements PcmSoundOutput {
    private position = 0.0;
    private started = false;
    private broken = false;
    private disposed = false;
    private stopCount = 0;

    public constructor(private readonly duration: number) {}

    public advance(seconds: number): void {
        this.position += seconds;
    }

    public setBroken(inBroken: boolean): void {
        this.broken = inBroken;
    }

    public isDisposed(): boolean {
        return this.disposed;
    }

    /** The times it was stopped while it was started */
    public getStopCount(): number {
        return this.stopCount;
    }

    public start(seconds: number): boolean {
        this.position = seconds;
        this.started = !this.broken;
        return this.started;
    }

    public stop(): void {
        if (this.started) {
            this.stopCount++;
        }
        this.started = false;
    }

    public isPlaying(): boolean {
        return this.started && this.position < this.duration;
    }

    public getPosition(): number {
        return this.position;
    }

    public dispose(): void {
        this.disposed = true;
    }
}
