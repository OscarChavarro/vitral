import type { SoundDevice } from "@vitral/base/vsdk/toolkit/media/sound/SoundDevice";
import type { SoundSource } from "@vitral/base/vsdk/toolkit/media/sound/SoundSource";
import type { PcmStreamBlock, PcmStreamCredit } from "./PcmStreamMessages.js";

/**
The `SoundDevice` of a worker: it asks the source for its samples in the thread of the worker, and sends them through a
port to a `PcmStreamWorkletProcessor`, which plays them in the thread of the sound. It keeps some periods ahead of what
is heard, and makes another one each time that the processor needs no more of one.
*/
export class PcmStreamSoundDevice implements SoundDevice {
    private static readonly STEREO = 2;

    private source: SoundSource | null = null;
    private framesPerPeriod = 0;
    private stream = 0;
    private periodsNeeded: number;

    /**
    @param port the one whose other side has the processor
    @param sampleRate the one of the `AudioContext` of the processor
    @param periodsAhead the periods that the processor holds: with more of them, the threads may be later, and the source
    is asked before
    */
    public constructor(
        private readonly port: MessagePort,
        private readonly sampleRate: number,
        periodsAhead: number,
    ) {
        this.periodsNeeded = periodsAhead;
        this.port.onmessage = (event: MessageEvent) => {
            this.periodsNeeded += (event.data as PcmStreamCredit).blocks;
            this.givePeriods();
        };
    }

    public open(_sampleRate: number, _channels: number, framesPerPeriod: number, source: SoundSource): boolean {
        this.source = source;
        this.framesPerPeriod = framesPerPeriod;
        return true;
    }

    /** What the source gives from now on is another stream, heard instead of what was not heard yet. */
    public startStream(stream: number): void {
        this.stream = stream;
        this.givePeriods();
    }

    private givePeriods(): void {
        while (this.source !== null && this.periodsNeeded > 0) {
            const samples = new Int16Array(PcmStreamSoundDevice.STEREO * this.framesPerPeriod);
            this.source.fill(samples, this.framesPerPeriod);
            const block: PcmStreamBlock = { stream: this.stream, samples };
            this.port.postMessage(block, [samples.buffer]);
            this.periodsNeeded--;
        }
    }

    public close(): void {
        this.source = null;
    }

    public isOpen(): boolean {
        return this.source !== null;
    }

    public getSampleRate(): number {
        return this.sampleRate;
    }

    public getChannels(): number {
        return PcmStreamSoundDevice.STEREO;
    }

    public getFramesPerPeriod(): number {
        return this.framesPerPeriod;
    }
}
