import { FilePersistenceElement } from "@vitral/base/vsdk/toolkit/io/FilePersistenceElement";
import { MidiPersistence } from "@vitral/base/vsdk/toolkit/io/music/MidiPersistence";
import { MidiSequencer } from "@vitral/base/vsdk/toolkit/media/music/MidiSequencer";
import type { MidiSynthesizer } from "@vitral/base/vsdk/toolkit/media/music/MidiSynthesizer";
import { PcmStreamSoundDevice } from "../sound/PcmStreamSoundDevice.js";
import type { MidiWorkerSound } from "./MidiWorkerEngine.js";
import type { MidiWorkletOrder } from "./MidiWorkletMessages.js";

/** Plays a MIDI sequence with a synthesizer in a worker, which sends its samples to the thread of the sound. */
export class MidiWorkerPlayer {
    /** The music is made 80 milliseconds before it is heard, with the periods of 20 of `MidiSequencer` */
    private static readonly PERIODS_AHEAD = 4;

    private readonly device: PcmStreamSoundDevice;
    private readonly sequencer: MidiSequencer;

    /**
    @param sequence a standard MIDI file
    */
    public constructor(sequence: Uint8Array, synthesizer: MidiSynthesizer, sound: MidiWorkerSound) {
        this.device = new PcmStreamSoundDevice(sound.port, sound.sampleRate, MidiWorkerPlayer.PERIODS_AHEAD);
        this.sequencer = new MidiSequencer(
            MidiPersistence.importMidi(FilePersistenceElement.ofBytes(sequence), sequence.length),
            synthesizer,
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
