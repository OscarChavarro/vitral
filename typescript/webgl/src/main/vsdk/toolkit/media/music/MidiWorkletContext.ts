import { MIDI_WORKLET_CODE } from "./MidiWorkletCode.js";

/**
The `AudioContext` of the page where the processors of `MidiWorkletProcessor` play, one for all of them. It is suspended
while nothing plays.

The browsers let a page sound only after a gesture of the user, and Safari only when the context is resumed inside the
gesture: `prepare` waits for the next one, wherever it is in the page, so that a music can start later by itself.
*/
export class MidiWorkletContext {
    private static readonly GESTURES = ["pointerup", "click", "keydown"] as const;
    private static readonly SAMPLE_RATE = 44100;
    private static context: AudioContext | null = null;
    private static module: Promise<void> | null = null;
    private static refused = false;
    private static waiting = false;
    private static users = 0;

    private constructor() {}

    /** Whether the browser has audio worklets, which it gives only to the pages of HTTPS or of the same computer. */
    public static isAvailable(): boolean {
        return (
            !MidiWorkletContext.refused &&
            MIDI_WORKLET_CODE !== "" &&
            typeof AudioWorkletNode !== "undefined" &&
            typeof AudioContext !== "undefined"
        );
    }

    /** Opens the sound in the next gesture of the user. */
    public static prepare(): void {
        if (MidiWorkletContext.waiting || !MidiWorkletContext.isAvailable()) {
            return;
        }
        MidiWorkletContext.waiting = true;
        MidiWorkletContext.GESTURES.forEach((type) =>
            window.addEventListener(type, MidiWorkletContext.openInAGesture, { capture: true }),
        );
    }

    private static readonly openInAGesture = (): void => {
        const context = MidiWorkletContext.getContext();
        void context.resume().then(
            () => {
                if (context.state !== "running") {
                    return;
                }
                MidiWorkletContext.GESTURES.forEach((type) =>
                    window.removeEventListener(type, MidiWorkletContext.openInAGesture, { capture: true }),
                );
                MidiWorkletContext.suspendWhenUnused();
                // The first note is heard sooner when the processors are there before it
                MidiWorkletContext.prepareModule(context).catch(() => undefined);
            },
            () => undefined,
        );
    };

    public static getContext(): AudioContext {
        MidiWorkletContext.context ??= new AudioContext({ sampleRate: MidiWorkletContext.SAMPLE_RATE });
        return MidiWorkletContext.context;
    }

    /** Resumes the context for one more user, and gives it when it has the processor. */
    public static async acquire(): Promise<AudioContext> {
        MidiWorkletContext.users++;
        const context = MidiWorkletContext.getContext();
        // It waits for a gesture when there was none, and the context goes on then
        context.resume().catch(() => undefined);
        await MidiWorkletContext.prepareModule(context);
        return context;
    }

    private static prepareModule(context: AudioContext): Promise<void> {
        MidiWorkletContext.module ??= MidiWorkletContext.loadModule(context);
        return MidiWorkletContext.module;
    }

    public static release(): void {
        MidiWorkletContext.users--;
        MidiWorkletContext.suspendWhenUnused();
    }

    private static suspendWhenUnused(): void {
        if (MidiWorkletContext.users === 0) {
            MidiWorkletContext.context?.suspend().catch(() => undefined);
        }
    }

    private static async loadModule(context: AudioContext): Promise<void> {
        const url = URL.createObjectURL(new Blob([MIDI_WORKLET_CODE], { type: "text/javascript" }));
        try {
            await context.audioWorklet.addModule(url);
        } catch (error) {
            MidiWorkletContext.refused = true;
            throw error;
        } finally {
            URL.revokeObjectURL(url);
        }
    }
}
