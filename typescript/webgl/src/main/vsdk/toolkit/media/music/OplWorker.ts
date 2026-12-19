import { FilePersistenceElement } from "@vitral/base/vsdk/toolkit/io/FilePersistenceElement";
import { MidiPersistence } from "@vitral/base/vsdk/toolkit/io/music/MidiPersistence";
import { MidiSequencer } from "@vitral/base/vsdk/toolkit/media/music/MidiSequencer";
import { OplSynthesizer } from "@vitral/base/vsdk/toolkit/media/music/synthesis/OplSynthesizer";
import { PcmStreamSoundDevice } from "../sound/PcmStreamSoundDevice.js";
import { MidiWorkletBanks, type MidiWorkletOrder } from "./MidiWorkletMessages.js";
import type { OplWorkerMusic } from "./OplWorkerEngine.js";

/**
Plays a MIDI sequence with the `OplSynthesizer` in a worker, a thread of its own that only makes samples, and sends them
to the thread of the sound. `OplWorkerEngine` is its side in the page, which ends it.

This file is not imported by the page: `scripts/bundleWorklet.mjs` puts it, with all it needs, in `OplWorkerCode`.
*/
class OplWorker {
    /** The music is made 80 milliseconds before it is heard, with the periods of 20 of `MidiSequencer` */
    private static readonly PERIODS_AHEAD = 4;

    private readonly device: PcmStreamSoundDevice;
    private readonly sequencer: MidiSequencer;

    public constructor(music: OplWorkerMusic) {
        this.device = new PcmStreamSoundDevice(music.port, music.sampleRate, OplWorker.PERIODS_AHEAD);
        this.sequencer = new MidiSequencer(
            MidiPersistence.importMidi(FilePersistenceElement.ofBytes(music.sequence), music.sequence.length),
            new OplSynthesizer(MidiWorkletBanks.ofMessage(music.bank)),
            this.device,
        );
    }

    public take(order: MidiWorkletOrder): void {
        switch (order.kind) {
            case "play":
                this.sequencer.play(order.second);
                this.device.startStream(order.play);
                break;
            case "volume":
                this.sequencer.setVolume(order.channel, order.value);
                break;
            case "pan":
                this.sequencer.setPan(order.channel, order.value);
                break;
            case "audible":
                this.sequencer.setAudible(order.channel, order.audible);
                break;
            case "stop":
                this.sequencer.stop();
                break;
        }
    }
}

// The first message is the music, and the next ones the orders
self.onmessage = (first: MessageEvent) => {
    const worker = new OplWorker(first.data as OplWorkerMusic);
    self.onmessage = (event: MessageEvent) => worker.take(event.data as MidiWorkletOrder);
};
