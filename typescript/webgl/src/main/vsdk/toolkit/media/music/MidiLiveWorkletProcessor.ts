import { MidiEvent } from "@vitral/base/vsdk/toolkit/media/music/MidiEvent";
import { MidiEventCommand } from "@vitral/base/vsdk/toolkit/media/music/MidiEventCommand";
import { MidiLiveSynthesizer } from "@vitral/base/vsdk/toolkit/media/music/MidiLiveSynthesizer";
import { FmSynthesizer } from "@vitral/base/vsdk/toolkit/media/music/synthesis/FmSynthesizer";
import {
    MIDI_LIVE_WORKLET_PROCESSOR,
    MidiWorkletBanks,
    type MidiLiveWorkletOptions,
    type MidiLiveWorkletOrder,
    type MidiLiveWorkletWave,
} from "./MidiWorkletMessages.js";
import { MidiWorkletSoundDevice } from "./MidiWorkletSoundDevice.js";

// What the thread of the sound gives, which the types of the pages do not have
declare function registerProcessor(name: string, processor: unknown): void;
declare class AudioWorkletProcessor {
    readonly port: MessagePort;
}

/**
Plays the notes of the moment with a `MidiLiveSynthesizer` of `FmSynthesizer` in the thread of the sound of the Web
Audio API, and sends the wave that it makes to the page. `MidiLiveWorkletEngine` is its side in the page.
*/
class MidiLiveWorkletProcessor extends AudioWorkletProcessor {
    /** The frames of the wave sent at once */
    private static readonly WAVE_FRAMES = 1024;

    private readonly device = new MidiWorkletSoundDevice();
    private readonly synthesizer: MidiLiveSynthesizer;
    private readonly wave = new Array<number>(MidiLiveWorkletProcessor.WAVE_FRAMES).fill(0);
    private framesToSend = 0;
    private ended = false;

    public constructor(options: { readonly processorOptions: MidiLiveWorkletOptions }) {
        super();
        this.synthesizer = new MidiLiveSynthesizer(
            new FmSynthesizer(MidiWorkletBanks.ofMessage(options.processorOptions.bank)),
            this.device,
        );
        this.port.onmessage = (event: MessageEvent) => this.take(event.data as MidiLiveWorkletOrder);
    }

    private take(order: MidiLiveWorkletOrder): void {
        if (order.kind === "stop") {
            this.synthesizer.stop();
            this.ended = true;
            return;
        }
        const command = MidiEventCommand.ofStatus(order.status);
        this.synthesizer.processEvent(MidiEvent.ofChannel(0, command, order.channel, order.first, order.second));
    }

    /** Called by the browser for each block of frames, until it gives false. */
    public process(_inputs: Float32Array[][], outputs: Float32Array[][]): boolean {
        const left = outputs[0]?.[0];
        const right = outputs[0]?.[1];
        if (left === undefined || right === undefined) {
            return !this.ended;
        }
        this.device.fill(left, right);
        this.framesToSend += left.length;
        if (this.framesToSend >= MidiLiveWorkletProcessor.WAVE_FRAMES) {
            this.framesToSend = 0;
            this.synthesizer.readWave(this.wave);
            const wave: MidiLiveWorkletWave = {
                sampleRate: this.synthesizer.getSampleRate(),
                samples: Float32Array.from(this.wave),
            };
            this.port.postMessage(wave);
        }
        return !this.ended;
    }
}

registerProcessor(MIDI_LIVE_WORKLET_PROCESSOR, MidiLiveWorkletProcessor);
