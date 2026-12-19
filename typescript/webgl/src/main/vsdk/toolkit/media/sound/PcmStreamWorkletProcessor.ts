import {
    PCM_STREAM_WORKLET_PROCESSOR,
    type PcmStreamBlock,
    type PcmStreamCredit,
    type PcmStreamOrder,
    type PcmStreamStart,
} from "./PcmStreamMessages.js";

// What the thread of the sound gives, which the types of the pages do not have
declare const currentTime: number;
declare const sampleRate: number;
declare function registerProcessor(name: string, processor: unknown): void;
declare class AudioWorkletProcessor {
    readonly port: MessagePort;
}

/**
Plays the samples that another thread makes, as a `PcmStreamSoundDevice` in a worker, which sends them through a port of
their own: the thread of the page has no part in it. The Web Audio API mixes it with the other sounds of the page.

When the blocks are late it gives silence, and says where the stream goes on.

This file goes in `MidiWorkletCode` with the other processors.
*/
class PcmStreamWorkletProcessor extends AudioWorkletProcessor {
    private source: MessagePort | null = null;
    private blocks: PcmStreamBlock[] = [];
    private stream = -1;
    /** The next frame of the first block, and the ones of the stream that were heard */
    private frame = 0;
    private framesHeard = 0;
    /** The page does not know yet when the stream started, or that it was late */
    private starting = false;
    private ended = false;

    public constructor() {
        super();
        this.port.onmessage = (event: MessageEvent) => {
            const order = event.data as PcmStreamOrder;
            if (order.kind === "stop") {
                this.ended = true;
                return;
            }
            this.source = order.port;
            this.source.onmessage = (message: MessageEvent) => this.take(message.data as PcmStreamBlock);
        };
    }

    private take(block: PcmStreamBlock): void {
        if (block.stream !== this.stream) {
            this.giveBack(this.blocks.length);
            this.blocks = [];
            this.stream = block.stream;
            this.frame = 0;
            this.framesHeard = 0;
            this.starting = true;
        }
        this.blocks.push(block);
    }

    private giveBack(blocks: number): void {
        if (blocks > 0) {
            const credit: PcmStreamCredit = { blocks };
            this.source?.postMessage(credit);
        }
    }

    /** Called by the browser for each block of frames, until it gives false. */
    public process(_inputs: Float32Array[][], outputs: Float32Array[][]): boolean {
        const left = outputs[0]?.[0];
        const right = outputs[0]?.[1];
        if (left === undefined || right === undefined) {
            return !this.ended;
        }
        for (let i = 0; i < left.length; i++) {
            const block = this.blocks[0];
            if (block === undefined) {
                // The rest is silence
                this.starting = true;
                break;
            }
            if (this.starting) {
                const time = currentTime + (i - this.framesHeard) / sampleRate;
                const start: PcmStreamStart = { stream: this.stream, time };
                this.port.postMessage(start);
                this.starting = false;
            }
            left[i] = block.samples[2 * this.frame]! / 32768.0;
            right[i] = block.samples[2 * this.frame + 1]! / 32768.0;
            this.frame++;
            this.framesHeard++;
            if (2 * this.frame >= block.samples.length) {
                this.blocks.shift();
                this.frame = 0;
                this.giveBack(1);
            }
        }
        return !this.ended;
    }
}

registerProcessor(PCM_STREAM_WORKLET_PROCESSOR, PcmStreamWorkletProcessor);
