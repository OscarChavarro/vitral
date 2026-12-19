import { MidiEvent } from "@vitral/base/vsdk/toolkit/media/music/MidiEvent";
import { MidiEventCommand } from "@vitral/base/vsdk/toolkit/media/music/MidiEventCommand";
import { MidiLiveSynthesizer } from "@vitral/base/vsdk/toolkit/media/music/MidiLiveSynthesizer";
import { PcmStreamSoundDevice } from "../sound/PcmStreamSoundDevice.js";
import type { FluidSynthSynthesizer } from "./FluidSynthSynthesizer.js";
import type { MidiWorkerSound } from "./MidiWorkerEngine.js";
import type { MidiLiveWorkletWave } from "./MidiWorkletMessages.js";
import type { WaveTableLiveOrder } from "./WaveTableMessages.js";

/** A `MidiLiveSynthesizer` that gives the wave that it makes, some frames each time. */
class WaveTableLiveSynthesizer extends MidiLiveSynthesizer {
    /** The frames of the wave given at once, or some more, so that none is missing */
    private static readonly FRAMES = 1024;

    private framesToGive = 0;

    public constructor(
        synthesizer: FluidSynthSynthesizer,
        device: PcmStreamSoundDevice,
        private readonly send: (wave: MidiLiveWorkletWave) => void,
    ) {
        super(synthesizer, device);
    }

    public override fill(samples: Int16Array, frames: number): void {
        super.fill(samples, frames);
        this.framesToGive += frames;
        if (this.framesToGive >= WaveTableLiveSynthesizer.FRAMES) {
            const last = new Array<number>(this.framesToGive).fill(0);
            this.framesToGive = 0;
            this.readWave(last);
            this.send({ sampleRate: this.getSampleRate(), samples: Float32Array.from(last) });
        }
    }
}

/**
Plays the notes of the moment with FluidSynth in a worker, which sends its samples to the thread of the sound and the
wave that it makes to the page.
*/
export class WaveTableLivePlayer {
    /** The periods of 10 milliseconds between a note and its sound */
    private static readonly PERIODS_AHEAD = 3;

    private readonly device: PcmStreamSoundDevice;
    private readonly live: MidiLiveSynthesizer;
    private started = false;

    public constructor(
        private readonly synthesizer: FluidSynthSynthesizer,
        sound: MidiWorkerSound,
        give: (wave: MidiLiveWorkletWave) => void,
    ) {
        this.device = new PcmStreamSoundDevice(sound.port, sound.sampleRate, WaveTableLivePlayer.PERIODS_AHEAD);
        this.live = new WaveTableLiveSynthesizer(synthesizer, this.device, give);
    }

    public take(order: WaveTableLiveOrder): void {
        if (order.kind === "instrument") {
            this.synthesizer.addInstrument(order);
            return;
        }
        if (order.kind === "stop") {
            this.live.stop();
            return;
        }
        const command = MidiEventCommand.ofStatus(order.status);
        this.live.processEvent(MidiEvent.ofChannel(0, command, order.channel, order.first, order.second));
        if (!this.started) {
            this.started = true;
            this.device.startStream(1);
        }
    }
}
