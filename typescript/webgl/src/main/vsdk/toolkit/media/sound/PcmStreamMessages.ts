/** The name of the processor of `PcmStreamWorkletProcessor`. */
export const PCM_STREAM_WORKLET_PROCESSOR = "vitral-pcm-stream";

/** Samples of 16 bits of both sides, one after the other, on their way to the processor. */
export interface PcmStreamBlock {
    /** The number of the stream: the blocks of the ones before are not heard any more */
    readonly stream: number;
    readonly samples: Int16Array;
}

/** The processor does not need some blocks any more: they were heard, or are of a stream before. */
export interface PcmStreamCredit {
    readonly blocks: number;
}

/** What the page says to the processor: where the blocks come from, or the end. */
export type PcmStreamOrder = { readonly kind: "source"; readonly port: MessagePort } | { readonly kind: "stop" };

/** The first frame of a stream is heard at a time of the `AudioContext`, or it goes on after it was late. */
export interface PcmStreamStart {
    readonly stream: number;
    readonly time: number;
}
