import type { PcmSound, PcmSoundOutput } from "@vitral/base";

/**
The `PcmSoundOutput` of the browsers, with the Web Audio API: the samples of the sound go once to an `AudioBuffer`,
and each start plays it from a position with an `AudioBufferSourceNode` connected to the speakers of the page. The
`AudioContext` is made at the first start, inside the gesture of the user that the browsers ask for before a page
sounds.
*/
export class WebAudioPcmSoundOutput implements PcmSoundOutput {
    private context: AudioContext | null = null;
    private buffer: AudioBuffer | null = null;
    private source: AudioBufferSourceNode | null = null;
    /** Where the node started, in seconds of the sound */
    private startPosition = 0.0;
    /** The time of the context when the node started */
    private startTime = 0.0;

    public constructor(private readonly sound: PcmSound) {}

    public start(seconds: number): boolean {
        this.stop();
        this.context ??= new AudioContext();
        this.buffer ??= this.createBuffer(this.context);
        if (this.context.state === "suspended") {
            void this.context.resume();
        }
        const source = this.context.createBufferSource();
        source.buffer = this.buffer;
        source.connect(this.context.destination);
        source.onended = () => this.stop();
        this.source = source;
        this.startPosition = seconds;
        this.startTime = this.context.currentTime;
        source.start(0, seconds);
        return true;
    }

    public stop(): void {
        const source = this.source;
        this.source = null;
        if (source !== null) {
            source.onended = null;
            source.stop();
            source.disconnect();
        }
    }

    public isPlaying(): boolean {
        return this.source !== null;
    }

    public getPosition(): number {
        return this.startPosition + (this.context === null ? 0.0 : this.context.currentTime - this.startTime);
    }

    public dispose(): void {
        this.stop();
        void this.context?.close();
        this.context = null;
        this.buffer = null;
    }

    private createBuffer(context: AudioContext): AudioBuffer {
        const channels = this.sound.getChannels();
        const buffer = context.createBuffer(channels, this.sound.getFrameCount(), this.sound.getSampleRate());
        for (let channel = 0; channel < channels; channel++) {
            buffer.copyToChannel(this.sound.getChannelSamples(channel), channel);
        }
        return buffer;
    }
}
