import type { SoundDevice, SoundSource } from "@vitral/base";

/**
The `SoundDevice` of the browsers, with the Web Audio API: a timer of the page asks the source for each period two
periods before it is heard, and an `AudioBufferSourceNode` plays it just after the one before. The `AudioContext` is
open while the device is, so it has to be opened inside a gesture of the user, as the browsers ask for before a page
sounds.

The source is asked in the main thread. Its periods are never shorter than `SHORTEST_PERIOD`, so that a frame that takes
long to draw is not heard.
*/
export class WebAudioSoundDevice implements SoundDevice {
    public static readonly SHORTEST_PERIOD = 0.05;
    private static readonly PERIODS_AHEAD = 2;
    private static readonly TIMER_MILLISECONDS = 10;

    private context: AudioContext | null = null;
    private timer: number | null = null;
    private source: SoundSource | null = null;
    private channels = 0;
    private framesPerPeriod = 0;
    private samples = new Int16Array(0);
    /** The time of the context when the next period starts */
    private nextTime = 0.0;

    public open(sampleRate: number, channels: number, framesPerPeriod: number, source: SoundSource): boolean {
        this.close();
        try {
            this.context = new AudioContext({ sampleRate });
        } catch {
            return false;
        }
        void this.context.resume();
        this.source = source;
        this.channels = channels;
        this.framesPerPeriod = Math.max(
            framesPerPeriod,
            Math.ceil(this.context.sampleRate * WebAudioSoundDevice.SHORTEST_PERIOD),
        );
        this.samples = new Int16Array(this.framesPerPeriod * channels);
        this.nextTime = 0.0;
        this.timer = window.setInterval(
            () => this.giveThePeriodsThatAreMissing(),
            WebAudioSoundDevice.TIMER_MILLISECONDS,
        );
        this.giveThePeriodsThatAreMissing();
        return true;
    }

    public close(): void {
        if (this.timer !== null) {
            window.clearInterval(this.timer);
            this.timer = null;
        }
        void this.context?.close();
        this.context = null;
        this.source = null;
    }

    public isOpen(): boolean {
        return this.context !== null && this.context.state !== "closed";
    }

    public getSampleRate(): number {
        return this.context?.sampleRate ?? 0;
    }

    public getChannels(): number {
        return this.channels;
    }

    public getFramesPerPeriod(): number {
        return this.framesPerPeriod;
    }

    private giveThePeriodsThatAreMissing(): void {
        const context = this.context;
        if (context === null || this.source === null) {
            return;
        }
        const period = this.framesPerPeriod / context.sampleRate;
        // After a pause of the page, the periods start again now
        this.nextTime = Math.max(this.nextTime, context.currentTime);
        while (this.nextTime < context.currentTime + WebAudioSoundDevice.PERIODS_AHEAD * period) {
            this.source.fill(this.samples, this.framesPerPeriod);
            const node = context.createBufferSource();
            node.buffer = this.bufferOfTheSamples(context);
            node.connect(context.destination);
            node.start(this.nextTime);
            this.nextTime += period;
        }
    }

    private bufferOfTheSamples(context: AudioContext): AudioBuffer {
        const buffer = context.createBuffer(this.channels, this.framesPerPeriod, context.sampleRate);
        for (let channel = 0; channel < this.channels; channel++) {
            const data = buffer.getChannelData(channel);
            for (let frame = 0; frame < this.framesPerPeriod; frame++) {
                data[frame] = this.samples[frame * this.channels + channel]! / 32768.0;
            }
        }
        return buffer;
    }
}
