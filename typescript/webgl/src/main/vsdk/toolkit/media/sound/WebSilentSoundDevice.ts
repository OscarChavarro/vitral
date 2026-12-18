import type { SoundDevice, SoundSource } from "@vitral/base";

/**
A `SoundDevice` that is not heard: it asks the source for its samples at their pace and forgets them. It gives the time
to the sources that sound elsewhere, as a `MidiPortSynthesizer`.

The timer is in a worker: the ones of a page that is hidden and gives no sound of its own are called once in a second.
*/
export class WebSilentSoundDevice implements SoundDevice {
    private static readonly PERIODS_AHEAD = 2;
    private static readonly SHORTEST_PERIOD = 0.05;
    private static readonly TIMER = "setInterval(() => postMessage(0), 10);";

    private worker: Worker | null = null;
    private source: SoundSource | null = null;
    private sampleRate = 0;
    private channels = 0;
    private framesPerPeriod = 0;
    private samples = new Int16Array(0);
    /** The second of the page when the next period starts */
    private nextTime = 0.0;

    public open(sampleRate: number, channels: number, framesPerPeriod: number, source: SoundSource): boolean {
        this.close();
        this.source = source;
        this.sampleRate = sampleRate;
        this.channels = channels;
        this.framesPerPeriod = Math.max(framesPerPeriod, Math.ceil(sampleRate * WebSilentSoundDevice.SHORTEST_PERIOD));
        this.samples = new Int16Array(this.framesPerPeriod * channels);
        this.nextTime = 0.0;
        const url = URL.createObjectURL(new Blob([WebSilentSoundDevice.TIMER], { type: "text/javascript" }));
        this.worker = new Worker(url);
        URL.revokeObjectURL(url);
        this.worker.onmessage = () => this.askForThePeriodsThatAreMissing();
        this.askForThePeriodsThatAreMissing();
        return true;
    }

    public close(): void {
        this.worker?.terminate();
        this.worker = null;
        this.source = null;
    }

    public isOpen(): boolean {
        return this.worker !== null;
    }

    public getSampleRate(): number {
        return this.sampleRate;
    }

    public getChannels(): number {
        return this.channels;
    }

    public getFramesPerPeriod(): number {
        return this.framesPerPeriod;
    }

    private askForThePeriodsThatAreMissing(): void {
        if (this.source === null) {
            return;
        }
        const now = performance.now() * 0.001;
        const period = this.framesPerPeriod / this.sampleRate;
        // After a pause of the page, the periods start again now
        this.nextTime = Math.max(this.nextTime, now);
        while (this.nextTime < now + WebSilentSoundDevice.PERIODS_AHEAD * period) {
            this.source.fill(this.samples, this.framesPerPeriod);
            this.nextTime += period;
        }
    }
}
